#include "hardware/sensores.h"
#include "config.h"
#include <Arduino.h>

enum class EstadoLuz { Indefinido, Escuro, Claro };

static EstadoLuz estado = EstadoLuz::Indefinido;
static EstadoLuz candidato = EstadoLuz::Indefinido;
static unsigned long inicioCandidato = 0;
static unsigned long ultimaAmostra = 0;
static int luminosidade = 0;
static int ultimoAdcExibido = -1;

static int lerLuminosidade() {
  // O divisor usado no Wokwi fornece tensão maior no escuro.
  const int adc = analogRead(PINO_LDR);
  luminosidade = (4095L - adc) * 100 / 4095;
  return adc;
}

void inicializarSensores() {
  pinMode(PINO_PIR, INPUT);
  analogReadResolution(12);
  Serial.printf("[LDR] Inicializado: AO no GPIO %d.\r\n", PINO_LDR);
}

EventoLuz atualizarLuminosidade(unsigned long agora) {
  if (agora - ultimaAmostra < LUZ_AMOSTRA_MS) return EventoLuz::Nenhum;
  ultimaAmostra = agora;
  const int adc = lerLuminosidade();
  if (ultimoAdcExibido < 0 || abs(adc - ultimoAdcExibido) >= 256) {
    Serial.printf("[LDR] Leitura: AO=%d (%d%%).\r\n", adc, luminosidade);
    ultimoAdcExibido = adc;
  }

  EstadoLuz leitura = EstadoLuz::Indefinido;
  if (luminosidade <= LUZ_LIMIAR_ESCURO) leitura = EstadoLuz::Escuro;
  if (luminosidade >= LUZ_LIMIAR_CLARO) leitura = EstadoLuz::Claro;

  if (leitura != candidato) {
    candidato = leitura;
    inicioCandidato = agora;
    return EventoLuz::Nenhum;
  }

  if (leitura == EstadoLuz::Indefinido || leitura == estado || agora - inicioCandidato < LUZ_CONFIRMACAO_MS) {
    return EventoLuz::Nenhum;
  }

  const bool primeiraLeitura = estado == EstadoLuz::Indefinido;
  estado = leitura;
  if (primeiraLeitura) {
    Serial.printf("[LDR] Estado inicial: %s (%d%%)\r\n",
                  estado == EstadoLuz::Claro ? "Claro" : "Escuro", luminosidade);
    return EventoLuz::Nenhum;
  }
  return estado == EstadoLuz::Claro ? EventoLuz::Amanheceu : EventoLuz::Escureceu;
}

int luminosidadePercentual() { return luminosidade; }
bool movimentoDetectado() { return digitalRead(PINO_PIR) == HIGH; }
