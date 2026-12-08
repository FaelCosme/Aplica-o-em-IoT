#pragma once

// ===== Motor =====
#define PINO_STEP        4
#define PINO_DIR         5

// ===== Botões =====
#define PINO_BTN1        21
#define PINO_BTN2        22
#define PINO_BTNSAVE     23

// ===== Parâmetros do motor =====
#define VEL_JOG          600.0
#define VEL_AUTO         1000.0
#define ACCEL_AUTO       800.0
#define ACCEL_JOG        1500.0
#define CURSO_MAX_PASSOS 10000L
#define PASSOS_DEMO_POR_METRO 200L // escala ilustrativa no Wokwi

// ===== Tempos =====
#define TEMPO_LONGO      2000      // ms de pressão no btn1 para virar "longo"
#define DEBOUNCE_MS      50        // ms de estabilização dos botões
#define INTERVALO_SALVAMENTO   800       // ms mínimo entre dois salvamentos
#define INTERVALO_PUB_HA 500       // ms entre publicações no Home Assistant

// ===== NVS =====
#define NVS_NAMESPACE    "cortina"

// ===== Wi-Fi =====
#define WIFI_SSID        "Wokwi-GUEST"
#define WIFI_PASSWORD    ""

// ===== MQTT / Home Assistant =====
#define MQTT_BROKER_ADDR IPAddress(0,0,0,0) //IP do broker MQTT
#if __has_include("mqtt_local.h")
#include "mqtt_local.h"
#else
#define MQTT_USERNAME nullptr
#define MQTT_PASSWORD nullptr
#endif

#define HA_DEVICE_ID     "esp32_cortina_01"
#define HA_DEVICE_NAME   "ESP32 Cortina"

// ===== Sensores e seletores =====
#define PINO_PIR          27
#define PINO_LDR          34
#define PINO_BTN_LUZ      25
#define PINO_BTN_TAMANHO  26
#define LUZ_LIMIAR_ESCURO 35
#define LUZ_LIMIAR_CLARO  65
#define LUZ_AMOSTRA_MS    100UL
#define LUZ_CONFIRMACAO_MS 400UL
#define PINO_ULTRASSOM_TRIG 32
#define PINO_ULTRASSOM_ECHO 33
#define DISTANCIA_ACIONAMENTO_CM 20
#define DISTANCIA_REARME_CM 25
