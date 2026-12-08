#pragma once

void inicializarComunicacao();
void atualizarComunicacao();

// Publica no HA
void comunicacaoPublicarEstado(const char* estado);   // "open" | "closed" | "opening" | "closing" | "stopped"
void comunicacaoPublicarPosicao(int posicao);         // 0..100
void comunicacaoPublicarAprendizado(bool ativo);

// Callback que o main registra para receber comandos:
//   cmd = "ABERTO" | "FECHADO" | "PARADO" | "POSIÇÃO" |
//         "APRENDIZADO_LIGADO" | "APRENDIZADO_DESLIGADO" | "TAMANHO"
//   valor = 0..100 para "POSIÇÃO", 1..3 para "TAMANHO" e -1 nos demais
typedef void (*CallbackComandoHA)(const char* cmd, int valor);
void comunicacaoDefinirCallback(CallbackComandoHA cb);
void comunicacaoPublicarAmbiente(bool movimento, int luminosidade, const char* modo, int tamanho,
                                int distancia, bool maoProxima);
