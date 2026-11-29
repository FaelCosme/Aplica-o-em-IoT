#include "logica/aprendizado.h"
#include "logica/posicoes.h"
#include "hardware/motor.h"
#include <Arduino.h>

static bool ativo = false;
static int etapa = 0;
static long abertaPendente = 0;

void inicializarAprendizado() {
  ativo = false;
  etapa = 0;
}

void aprendizadoEntrar() {
  if (ativo) return;
  motorPararImediatamente();
  ativo = true;
  etapa = 0;
  Serial.println(">> APRENDIZADO ativo");
  Serial.println("   SEGURE btn1 ou btn2 para mover");
  Serial.println("   Aperte btnSave para gravar");
}

void aprendizadoSair() {
  if (!ativo) return;
  motorPararImediatamente();
  ativo = false;
  etapa = 0;
  Serial.println(">> MODO NORMAL");
}

bool aprendizadoAtivo() { return ativo; }

void aprendizadoSalvar(long posicaoAtual) {
  if (etapa == 0) {
    abertaPendente = posicaoAtual;
    etapa = 1;
    Serial.println("Posicao aberta registrada. Mova ate a posicao fechada e salve.");
    return;
  }

  if (!posicoesSalvar(abertaPendente, posicaoAtual)) {
    Serial.println("Falha ao salvar limites. Verifique o curso e refaca o aprendizado.");
    etapa = 0;
    return;
  }

  Serial.printf("Limites salvos: ABERTA=%ld FECHADA=%ld\r\n", abertaPendente, posicaoAtual);
  aprendizadoSair();
}
