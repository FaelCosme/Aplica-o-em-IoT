#include "config.h"
#include "hardware/motor.h"
#include "hardware/botoes.h"
#include "hardware/sensores.h"
#include "hardware/distancia.h"
#include "logica/posicoes.h"
#include "logica/aprendizado.h"
#include "rede/comunicacao.h"

#include <Arduino.h>
#include <string.h>

// -------- Estado do botão 1 (toque curto x longo) --------
static bool          btn1Aguardando = false;
static unsigned long btn1TempoPressionado  = 0;

static unsigned long ultimoSalvamento    = 0; // último salvamento no modo aprendizado
static unsigned long ultimaPublicacaoHA   = 0; // última publicação de posição no Home Assistant
static bool motorEstavaMovendo = false;
static bool aprendizadoEstavaAtivo = false;

static const char* const modosLuz[] = {"Desligado", "Ao amanhecer", "Ao escurecer"};
static unsigned int modoLuz = 1; // Ao amanhecer
static bool movimentoAnterior = false;
static bool maoProxima = false;
static int tamanhoSimulado = 1;
static unsigned long ultimaPublicacaoAmbiente = 0;

static bool movimentoAutomaticoDisponivel() {
  if (posicoesValidas()) return true;
  Serial.println("Calibre os limites antes de usar o movimento automatico.");
  return false;
}

// -------- Conversão passos <-> porcentagem --------
static int posicaoParaPorcento(long pos) {
  long aberta = posicoesAberta();
  long fechada = posicoesFechada();
  if (aberta == fechada) return 0;
  if (pos <= fechada) return 0;
  if (pos >= aberta) return 100;
  return (pos - fechada) * 100L / (aberta - fechada);
}

static void moverParaLimite(long alvo, const char* emMovimento, const char* noLimite) {
  motorIrPara(alvo);
  comunicacaoPublicarEstado(motorEmMovimento() ? emMovimento : noLimite);
}

static long porcentoParaPosicao(int pct) {
  long aberta = posicoesAberta();
  long fechada = posicoesFechada();
  return fechada + (aberta - fechada) * pct / 100;
}

static void selecionarTamanho(int metros) {
  if (aprendizadoAtivo() || motorEmMovimento()) {
    Serial.println("Para selecionar o tamanho, pare o motor e saia do aprendizado.");
    return;
  }
  if (!posicoesSelecionarTamanho(metros)) return;

  tamanhoSimulado = metros;
  Serial.printf("Tamanho simulado: %d m (%ld passos)\r\n",
                tamanhoSimulado, posicoesAberta() - posicoesFechada());
  const long atual = motorPosicaoAtual();
  comunicacaoPublicarEstado(atual == posicoesAberta() ? "aberto" :
                            atual == posicoesFechada() ? "fechado" : "parado");
}

// -------- Comandos vindos do Home Assistant --------
static void onComandoHA(const char* cmd, int valor) {
  if (strcmp(cmd, "TAMANHO") == 0) {
    selecionarTamanho(valor);
  } else if (strcmp(cmd, "ABERTO") == 0) {
    if (!movimentoAutomaticoDisponivel()) return;
    if (aprendizadoAtivo()) aprendizadoSair();
    moverParaLimite(posicoesAberta(), "abrindo", "aberto");
  } else if (strcmp(cmd, "FECHADO") == 0) {
    if (!movimentoAutomaticoDisponivel()) return;
    if (aprendizadoAtivo()) aprendizadoSair();
    moverParaLimite(posicoesFechada(), "fechando", "fechado");
  } else if (strcmp(cmd, "PARADO") == 0) {
    if (aprendizadoAtivo()) aprendizadoSair();
    motorParar();
    comunicacaoPublicarEstado("parado");
  } else if (strcmp(cmd, "POSIÇÃO") == 0) {
    if (!movimentoAutomaticoDisponivel()) return;
    if (aprendizadoAtivo()) aprendizadoSair();

    if (valor < 0) valor = 0;
    if (valor > 100) valor = 100;

    long alvo = porcentoParaPosicao(valor);
    moverParaLimite(alvo, alvo > motorPosicaoAtual() ? "abrindo" : "fechando", "parado");
  } else if (strcmp(cmd, "APRENDIZADO_LIGADO") == 0) {
    aprendizadoEntrar();
  } else if (strcmp(cmd, "APRENDIZADO_DESLIGADO") == 0) {
    aprendizadoSair();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\r\n--- Trabalho-IoT: Cortina ---");

  inicializarMotor();
  inicializarBotoes();
  inicializarSensores();
  inicializarDistancia();
  Serial.printf("Abertura por luz: %s\r\n", modosLuz[modoLuz]);
  inicializarPosicoes();
  motorDefinirPosicao(posicoesFechada());
  inicializarAprendizado();

  comunicacaoDefinirCallback(onComandoHA);
  inicializarComunicacao();

  Serial.printf("Boot: ABERTA=%ld FECHADA=%ld\r\n",
                posicoesAberta(), posicoesFechada());
  comunicacaoPublicarEstado("fechado");
  Serial.println("Posicao inicial assumida: fechada.");
}

void loop() {
  const unsigned long agora = millis();
  atualizarDistancia(agora);
  const int distancia = distanciaCentimetros();
  const bool gestoProximidade = !maoProxima && distancia >= 0 &&
                                distancia <= DISTANCIA_ACIONAMENTO_CM;
  if (gestoProximidade) maoProxima = true;
  if (distancia >= DISTANCIA_REARME_CM) maoProxima = false;
  atualizarMotor();
  atualizarBotoes();
  if (btnLuzApertou()) {
    modoLuz = (modoLuz + 1) % (sizeof(modosLuz) / sizeof(modosLuz[0]));
    Serial.printf("Abertura por luz: %s\r\n", modosLuz[modoLuz]);
  }
  if (btnTamanhoApertou()) selecionarTamanho(tamanhoSimulado % 3 + 1);
  const EventoLuz eventoLuz = atualizarLuminosidade(agora);
  if (eventoLuz != EventoLuz::Nenhum) {
    Serial.printf("[LDR] %s (%d%%). Modo: %s. Aprendizado: %s. "
                  "Motor: %s. Posicao: %ld, abertura: %ld.\r\n",
                  eventoLuz == EventoLuz::Amanheceu ? "Claro" : "Escuro",
                  luminosidadePercentual(), modosLuz[modoLuz],
                  aprendizadoAtivo() ? "ativo" : "inativo",
                  motorEmMovimento() ? "em movimento" : "parado",
                  motorPosicaoAtual(), posicoesAberta());
  }

  const bool movimento = movimentoDetectado();
  const bool novoMovimento = movimento && !movimentoAnterior;
  movimentoAnterior = movimento;
  if (novoMovimento) Serial.println("[PIR] Movimento detectado.");
  const bool toqueBtn1 = btn1Apertou();
  const bool toqueBtn2 = btn2Apertou();
  const bool toqueSalvar = btnSaveApertou();
  const bool aprendizadoAntesDaComunicacao = aprendizadoAtivo();
  atualizarComunicacao();

  if (agora - ultimaPublicacaoAmbiente >= INTERVALO_PUB_HA) {
    ultimaPublicacaoAmbiente = agora;
    comunicacaoPublicarAmbiente(movimento, luminosidadePercentual(),
                               modosLuz[modoLuz], tamanhoSimulado, distancia, maoProxima);
  }

  const bool acionarPorLuz = modoLuz != 0 && eventoLuz != EventoLuz::Nenhum;
  if (gestoProximidade || novoMovimento || acionarPorLuz) {
    const bool abrir = gestoProximidade ? motorPosicaoAtual() < posicoesAberta() :
                       !acionarPorLuz ||
                       (modoLuz == 1 && eventoLuz == EventoLuz::Amanheceu) ||
                       (modoLuz == 2 && eventoLuz == EventoLuz::Escureceu);
    const long alvo = abrir ? posicoesAberta() : posicoesFechada();
    if (!aprendizadoAtivo() &&
        !aprendizadoAntesDaComunicacao && !btn1Aguardando && !toqueBtn1 && !toqueBtn2 &&
        !motorEmMovimento() && posicoesValidas() && motorPosicaoAtual() != alvo) {
      moverParaLimite(alvo, abrir ? "abrindo" : "fechando", abrir ? "aberto" : "fechado");
      Serial.printf("[%s] %s. Alvo: %ld passos.\r\n", abrir ? "ABRIR" : "FECHAR",
                    gestoProximidade ? "Gesto de proximidade" :
                    acionarPorLuz ? "Transicao de luz" : "Movimento detectado", alvo);
    } else {
      Serial.printf("[AUTO] Comando ignorado. Aprendizado=%d, "
                    "motor em movimento=%d, posicao=%ld, alvo=%ld.\r\n",
                    aprendizadoAtivo(), motorEmMovimento(),
                    motorPosicaoAtual(), alvo);
    }
  }

  if (aprendizadoAntesDaComunicacao != aprendizadoAtivo()) {
    btn1Aguardando = false;
    return;
  }

  bool aprendizadoAtivoAgora = aprendizadoAtivo();
  if (aprendizadoAtivoAgora != aprendizadoEstavaAtivo) {
    comunicacaoPublicarAprendizado(aprendizadoAtivoAgora);
    aprendizadoEstavaAtivo = aprendizadoAtivoAgora;
  }

  bool motorMovendo = motorEmMovimento();
  if (motorEstavaMovendo && !motorMovendo) {
    int posicao = posicaoParaPorcento(motorPosicaoAtual());

    if (posicao <= 1) {
      comunicacaoPublicarEstado("fechado");
    } else if (posicao >= 99) {
      comunicacaoPublicarEstado("aberto");
    } else {
      comunicacaoPublicarEstado("parado");
    }
  }
  motorEstavaMovendo = motorMovendo;

  if (aprendizadoAtivo()) {
    // ================= MODO APRENDIZADO =================
    if (btn1Pressionado() && !btn2Pressionado()) {
      motorJog(+1);
    } else if (btn2Pressionado() && !btn1Pressionado()) {
      motorJog(-1);
    } else {
      motorPararImediatamente();
    }

    if (toqueSalvar && (agora - ultimoSalvamento >= INTERVALO_SALVAMENTO)) {
      ultimoSalvamento = agora;
      motorPararImediatamente();
      aprendizadoSalvar(motorPosicaoAtual());
    }

  } else {
    // ================== MODO NORMAL =====================

    // btn1 — detecta curto vs longo
    if (toqueBtn1) {
      btn1Aguardando = true;
      btn1TempoPressionado  = agora;
    }

    if (btn1Aguardando && !btn1Pressionado()) {
      // Soltou: se não virou "longo", foi toque curto = ABRIR
      if (movimentoAutomaticoDisponivel()) {
        moverParaLimite(posicoesAberta(), "abrindo", "aberto");
        Serial.printf("[ABRIR] atual=%ld alvo=%ld\r\n",
                      motorPosicaoAtual(), posicoesAberta());
      }
      btn1Aguardando = false;
    }

    if (btn1Aguardando && btn1Pressionado() &&
        (agora - btn1TempoPressionado >= TEMPO_LONGO)) {
      btn1Aguardando = false;
      aprendizadoEntrar();
      return;
    }

    // btn2 — fechar
    if (toqueBtn2 && movimentoAutomaticoDisponivel()) {
      moverParaLimite(posicoesFechada(), "fechando", "fechado");
      Serial.printf("[FECHAR] atual=%ld alvo=%ld\r\n",
                    motorPosicaoAtual(), posicoesFechada());
    }
  }

  // Publica posição periódica no HA
  if (agora - ultimaPublicacaoHA >= INTERVALO_PUB_HA) {
    ultimaPublicacaoHA = agora;
    comunicacaoPublicarPosicao(posicaoParaPorcento(motorPosicaoAtual()));
  }
}
