#include "hardware/distancia.h"
#include "config.h"
#include <Arduino.h>

static portMUX_TYPE travaEco = portMUX_INITIALIZER_UNLOCKED;
static volatile bool aguardandoEco = false;
static volatile bool ecoSubiu = false;
static volatile unsigned long inicioEco = 0;
static volatile unsigned long duracaoEco = 0;
static unsigned long ultimoDisparo = 0;
static int distancia = -1;

static void IRAM_ATTR registrarEco() {
  const unsigned long instante = micros();
  const bool nivelAlto = digitalRead(PINO_ULTRASSOM_ECHO) == HIGH;
  portENTER_CRITICAL_ISR(&travaEco);
  if (aguardandoEco) {
    if (nivelAlto) {
      inicioEco = instante;
      ecoSubiu = true;
    } else if (ecoSubiu) {
      duracaoEco = instante - inicioEco;
      aguardandoEco = false;
    }
  }
  portEXIT_CRITICAL_ISR(&travaEco);
}

void inicializarDistancia() {
  pinMode(PINO_ULTRASSOM_TRIG, OUTPUT);
  digitalWrite(PINO_ULTRASSOM_TRIG, LOW);
  pinMode(PINO_ULTRASSOM_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PINO_ULTRASSOM_ECHO), registrarEco, CHANGE);
}

void atualizarDistancia(unsigned long agora) {
  const unsigned long decorrido = agora - ultimoDisparo;
  portENTER_CRITICAL(&travaEco);
  const unsigned long pulso = duracaoEco;
  duracaoEco = 0;
  const bool expirou = aguardandoEco && decorrido >= 30;
  if (expirou) aguardandoEco = false;
  portEXIT_CRITICAL(&travaEco);

  if (pulso > 0) {
    distancia = pulso >= 116 && pulso <= 23200 ? static_cast<int>(pulso / 58) : -1;
  } else if (expirou) {
    distancia = -1;
  }

  if (decorrido < 100) return;
  ultimoDisparo = agora;
  portENTER_CRITICAL(&travaEco);
  ecoSubiu = false;
  aguardandoEco = true;
  portEXIT_CRITICAL(&travaEco);

  digitalWrite(PINO_ULTRASSOM_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PINO_ULTRASSOM_TRIG, LOW);
}

int distanciaCentimetros() { return distancia; }

bool obstaculoDetectado() {
  return distancia >= 0 && distancia <= DISTANCIA_OBSTACULO_CM;
}
