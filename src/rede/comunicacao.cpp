#include "rede/comunicacao.h"
#include "config.h"
#include <WiFi.h>
#include <ArduinoHA.h>

static WiFiClient client;
static HADevice device(HA_DEVICE_ID);
static HAMqtt mqtt(client, device, 11);

static HACover cover("esp32_cortina_01_cover", HACover::PositionFeature);
static HASwitch switchAprendizado("esp32_cortina_01_learning");
static HABinarySensor sensorMovimento("esp32_cortina_01_motion");
static HASensorNumber sensorLuminosidade("esp32_cortina_01_light");
static HASensor sensorModoLuz("esp32_cortina_01_light_mode");
static HASensorNumber sensorTamanho("esp32_cortina_01_simulated_size");
static HASensorNumber sensorDistancia("esp32_cortina_01_distance");
static HABinarySensor sensorObstaculo("esp32_cortina_01_obstacle");
static HAButton botoesTamanho[] = {
  HAButton("esp32_cortina_01_size_1m"),
  HAButton("esp32_cortina_01_size_2m"),
  HAButton("esp32_cortina_01_size_3m")
};
static const char* ultimoModoLuz = nullptr;

static CallbackComandoHA callbackExterno = nullptr;
static unsigned long ultimaTentativaWiFi = 0;
static bool wifiEstavaConectado = false;
static bool aprendizadoPublicado = false;
static HACover::CoverState estadoCortina = HACover::StateUnknown;

// ---------- Callbacks do HA ----------

static void onCoverCommand(HACover::CoverCommand cmd, HACover* sender) {
  if (!callbackExterno) return;
  switch (cmd) {
    case HACover::CommandOpen:  callbackExterno("ABERTO",  -1); break;
    case HACover::CommandClose: callbackExterno("FECHADO", -1); break;
    case HACover::CommandStop:  callbackExterno("PARADO",  -1); break;
  }
  (void)sender;
}

// Esta versão da ArduinoHA não oferece callback para o comando de posição.
// A posição atual é publicada periodicamente via comunicacaoPublicarPosicao().

static void onSwitchCommand(bool estado, HASwitch*) {
  if (callbackExterno) {
    callbackExterno(estado ? "APRENDIZADO_LIGADO" : "APRENDIZADO_DESLIGADO", -1);
  }
}

// ---------- API pública ----------

void inicializarComunicacao() {
  // ----- Wi-Fi -----
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Conectando Wi-Fi...");

  // ----- Device -----
  device.setName(HA_DEVICE_NAME);
  device.setManufacturer("DIY");
  device.setModel("ESP32-Cortina");
  device.setSoftwareVersion("1.0.0");
  device.enableSharedAvailability();
  device.setAvailability(true);
  device.enableLastWill();

  // ----- Cover (cortina) -----
  cover.setName("Cortina");
  cover.setDeviceClass("curtain");   // string em vez da constante
  cover.onCommand(onCoverCommand);
  // cover.onPosition(onCoverPosition);  // <-- removido

  // ----- Switch de aprendizado -----
  switchAprendizado.setName("Modo Aprendizado");
  switchAprendizado.setIcon("mdi:cog");
  switchAprendizado.onCommand(onSwitchCommand);

  sensorMovimento.setName("Movimento");
  sensorMovimento.setDeviceClass("motion");
  sensorLuminosidade.setName("Luminosidade relativa");
  sensorLuminosidade.setUnitOfMeasurement("%");
  sensorModoLuz.setName("Modo de abertura por luz");
  sensorTamanho.setName("Tamanho simulado do varao");
  sensorTamanho.setUnitOfMeasurement("m");

  sensorDistancia.setName("Distancia do obstaculo");
  sensorDistancia.setDeviceClass("distance");
  sensorDistancia.setUnitOfMeasurement("cm");
  sensorObstaculo.setName("Obstaculo no caminho");
  sensorObstaculo.setDeviceClass("obstruction");

  const char* nomesTamanho[] = {"Selecionar 1 m", "Selecionar 2 m", "Selecionar 3 m"};
  for (unsigned int i = 0; i < sizeof(botoesTamanho) / sizeof(botoesTamanho[0]); ++i) {
    botoesTamanho[i].setName(nomesTamanho[i]);
    botoesTamanho[i].onCommand([](HAButton* sender) {
      if (callbackExterno) callbackExterno("TAMANHO", sender - botoesTamanho + 1);
    });
  }

  // ----- MQTT -----
  mqtt.onConnected([]() {
    ultimoModoLuz = nullptr;
    Serial.println("Conectado ao broker MQTT!");
  });

  mqtt.onDisconnected([]() {
    Serial.println("Conexao MQTT perdida!");
  });

  mqtt.begin(MQTT_BROKER_ADDR, MQTT_USERNAME, MQTT_PASSWORD);
}

void atualizarComunicacao() {
  const unsigned long agora = millis();
  const bool wifiConectado = (WiFi.status() == WL_CONNECTED);

  if (!wifiConectado) {
    if (wifiEstavaConectado) {
      Serial.println("Conexao Wi-Fi perdida!");
    }

    if (agora - ultimaTentativaWiFi >= 5000) {
      ultimaTentativaWiFi = agora;
      Serial.println("Reconectando Wi-Fi...");
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  } else {
    if (!wifiEstavaConectado) {
      Serial.print("Wi-Fi conectado. IP: ");
      Serial.println(WiFi.localIP());
    }

    mqtt.loop();
    if (estadoCortina != HACover::StateUnknown) cover.setState(estadoCortina);
    switchAprendizado.setState(aprendizadoPublicado);
  }

  wifiEstavaConectado = wifiConectado;
}

void comunicacaoPublicarEstado(const char* estado) {
  if (strcmp(estado, "aberto") == 0)
    estadoCortina = HACover::StateOpen;

  else if (strcmp(estado, "fechado") == 0)
    estadoCortina = HACover::StateClosed;

  else if (strcmp(estado, "abrindo") == 0)
    estadoCortina = HACover::StateOpening;

  else if (strcmp(estado, "fechando") == 0)
    estadoCortina = HACover::StateClosing;

  else
    estadoCortina = HACover::StateStopped;
}

void comunicacaoPublicarPosicao(int posicao) {
  if (posicao < 0)   posicao = 0;
  if (posicao > 100) posicao = 100;
  cover.setPosition(posicao);   // método disponível nesta versão
}

void comunicacaoPublicarAprendizado(bool ativo) {
  aprendizadoPublicado = ativo;
}

void comunicacaoDefinirCallback(CallbackComandoHA cb) {
  callbackExterno = cb;
}
void comunicacaoPublicarAmbiente(bool movimento, int luminosidade, const char* modo, int tamanho,
                                int distancia, bool obstaculo) {
  sensorMovimento.setState(movimento);
  sensorLuminosidade.setValue(static_cast<uint8_t>(luminosidade));
  sensorTamanho.setValue(static_cast<uint8_t>(tamanho));
  if (distancia >= 0) sensorDistancia.setValue(static_cast<uint16_t>(distancia));
  sensorObstaculo.setState(obstaculo);
  if (modo != ultimoModoLuz && sensorModoLuz.setValue(modo)) ultimoModoLuz = modo;
}
