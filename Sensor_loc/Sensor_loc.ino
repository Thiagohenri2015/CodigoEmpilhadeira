#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>

// Configurações do Wi-Fi e MQTT
const char* ssid = "NOME_DA_SUA_REDE";
const char* password = "SENHA_DA_SUA_REDE";
const char* mqtt_server = "192.168.15.15";
const char* mqtt_publish_topic = "tcc/operacoes";
const char* mqtt_command_topic = "tcc/operacoes";
const int porta = 1885;

WiFiClient espClient;
PubSubClient client(espClient);

// ========================================
// Sensores ultrassônicos
// ========================================

// Sensor de entrada
const int TRIG_ENTRADA = 19;
const int ECHO_ENTRADA = 18;

// Sensor de saída
const int TRIG_SAIDA = 26;
const int ECHO_SAIDA = 27;

// Distância máxima para detecção
const float DISTANCIA_DETECCAO_CM = 26.0;

// Tempo mínimo de confirmação da detecção
const unsigned long TEMPO_CONFIRMACAO_MS = 300;

// ========================================
// Estados do monitoramento
// ========================================

enum EstadoMonitoramento {
  AGUARDANDO_COMANDO,
  MONITORANDO_ENTRADA,
  MONITORANDO_SAIDA
};

EstadoMonitoramento estado = AGUARDANDO_COMANDO;

unsigned long inicioDeteccao = 0;
bool confirmandoDeteccao = false;

// ========================================
// Medição de distância
// ========================================

float medirDistancia(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  unsigned long duracao = pulseIn(echoPin, HIGH, 30000);

  if (duracao == 0) {
    return -1;
  }

  return duracao * 0.0343 / 2.0;
}

bool veiculoDetectado(float distancia) {
  return distancia > 0 &&
         distancia <= DISTANCIA_DETECCAO_CM;
}

// ========================================
// Wi-Fi
// ========================================

void setup_wifi() {
  Serial.println();
  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// ========================================
// Callback MQTT
// ========================================

void callback(char* topic, byte* payload, unsigned int length) {
  String comando = "";

  for (unsigned int i = 0; i < length; i++) {
    comando += (char)payload[i];
  }

  comando.trim();

  Serial.print("Mensagem recebida em ");
  Serial.print(topic);
  Serial.print(": ");
  Serial.println(comando);

  // Ignora mensagens de outros tópicos
  if (String(topic) != mqtt_command_topic) {
    return;
  }

  // Seleciona o sensor de entrada
  if (comando == "ENTRADA") {
    estado = MONITORANDO_ENTRADA;

    confirmandoDeteccao = false;
    inicioDeteccao = 0;

    Serial.println("Comando ENTRADA recebido.");
    Serial.println("Monitorando sensor de entrada.");
  }

  // Seleciona o sensor de saída
  else if (comando == "SAIDA") {
    estado = MONITORANDO_SAIDA;

    confirmandoDeteccao = false;
    inicioDeteccao = 0;

    Serial.println("Comando SAIDA recebido.");
    Serial.println("Monitorando sensor de saída.");
  }

  // A mensagem Chegou não altera o estado
  else if (comando == "Chegou") {
    Serial.println("Mensagem de confirmação MQTT ignorada.");
  }
}

// ========================================
// Monitoramento do sensor selecionado
// ========================================

void monitorarSensor(int trigPin, int echoPin,
                     const char* nomeSensor) {

  float distancia = medirDistancia(trigPin, echoPin);

  if (veiculoDetectado(distancia)) {

    if (!confirmandoDeteccao) {
      confirmandoDeteccao = true;
      inicioDeteccao = millis();

      Serial.print(nomeSensor);
      Serial.print(": objeto detectado a ");
      Serial.print(distancia);
      Serial.println(" cm. Confirmando...");
    }

    // Confirma que a detecção permaneceu estável
    if (millis() - inicioDeteccao >= TEMPO_CONFIRMACAO_MS) {

      // Envia a mensagem somente uma vez
      if (client.connected()) {
        bool enviado = client.publish(
          mqtt_publish_topic,
          "Chegou"
        );

        if (enviado) {
          Serial.print(nomeSensor);
          Serial.println(": Chegou enviado ao MQTT!");
        } else {
          Serial.println("Erro ao publicar Chegou.");
        }
      }

      // Para o monitoramento deste comando
      estado = AGUARDANDO_COMANDO;
      confirmandoDeteccao = false;
      inicioDeteccao = 0;

      Serial.println("Aguardando novo comando MQTT.");
    }

  } else {
    // Se o objeto se afastar antes da confirmação,
    // reinicia a contagem.
    confirmandoDeteccao = false;
    inicioDeteccao = 0;
  }
}

// ========================================
// Reconexão MQTT
// ========================================

void reconnect() {
  while (!client.connected()) {

    Serial.print("Tentando conectar ao MQTT...");

    if (client.connect("ESP32_SensorLoc")) {

      Serial.println("Conectado ao MQTT!");

      if (client.subscribe(mqtt_command_topic)) {
        Serial.print("Inscrito no tópico: ");
        Serial.println(mqtt_command_topic);
      } else {
        Serial.println("Falha ao assinar o tópico MQTT.");
      }

      // Após reconectar, aguarda um novo comando.
      // Não assume que o comando anterior continua válido.
      estado = AGUARDANDO_COMANDO;
      confirmandoDeteccao = false;
      inicioDeteccao = 0;

    } else {

      Serial.print("Falha MQTT, estado: ");
      Serial.println(client.state());
      Serial.println("Nova tentativa em 5 segundos.");

      delay(5000);
    }
  }
}

// ========================================
// Setup
// ========================================

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_ENTRADA, OUTPUT);
  pinMode(ECHO_ENTRADA, INPUT);

  pinMode(TRIG_SAIDA, OUTPUT);
  pinMode(ECHO_SAIDA, INPUT);

  digitalWrite(TRIG_ENTRADA, LOW);
  digitalWrite(TRIG_SAIDA, LOW);

  setup_wifi();

  client.setServer(mqtt_server, porta);
  client.setCallback(callback);

  // Limita o tempo de espera das operações MQTT
  client.setSocketTimeout(2);

  Serial.println("Sistema iniciado!");
  Serial.println("Aguardando comandos ENTRADA ou SAIDA.");
}

// ========================================
// Loop principal
// ========================================

void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    setup_wifi();
  }

  if (!client.connected()) {
    reconnect();
  }

  // Essencial: processa mensagens MQTT continuamente
  client.loop();

  // Monitora apenas o sensor selecionado pelo comando
  switch (estado) {

    case MONITORANDO_ENTRADA:
      monitorarSensor(
        TRIG_ENTRADA,
        ECHO_ENTRADA,
        "ENTRADA"
      );
      break;

    case MONITORANDO_SAIDA:
      monitorarSensor(
        TRIG_SAIDA,
        ECHO_SAIDA,
        "SAIDA"
      );
      break;

    case AGUARDANDO_COMANDO:
      // Nenhum sensor é monitorado neste estado
      break;
  }

  delay(20);
}
