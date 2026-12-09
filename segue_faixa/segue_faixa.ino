#include <WiFi.h>
#include <PubSubClient.h>
#include <AccelStepper.h>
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

// Comando recebido pelo MQTT
volatile int comandoRecebido = -1;

// 1 = ENTRADA
// 0 = SAIDA
// 2 = Chegou


// ========================================
// MOTOR DC
// ========================================
//motor da direita
#define M1 18
#define dir1 19
//motor da esquerda 
#define M2 25
#define dir2 26

int velocidade = 255;


// ========================================
// SENSORES
// ========================================
//0 é branco 1 é preto
#define pin_S1 33 //sensor da Esquerda
#define pin_S2 32 //sensor da direita

bool Sensor1 = 0;
bool Sensor2 = 0;


// ========================================
// MOTOR DE PASSO
// ========================================

const int STEPS_PER_REVOLUTION = 2048;

// 4-wire stepper using ULN2003 (4-wire interface)
#define IN1 4
#define IN2 16
#define IN3 17
#define IN4 21

// AccelStepper constructor: Interface type 4 = 4-wire (full step/half step)
AccelStepper stepper(AccelStepper::FULL4WIRE, IN1, IN3, IN2, IN4);

// ========================================
// WIFI
// ========================================

void setup_wifi() {

  delay(10);

  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado");

  Serial.print("Endereco IP: ");
  Serial.println(WiFi.localIP());
}


// ========================================
// CALLBACK MQTT
// ========================================

void callback(char* topic, byte* payload, unsigned int length) {

  Serial.print("Comando recebido: [");
  Serial.print(topic);
  Serial.print("] ");

  String command = "";

  for (int i = 0; i < length; i++) {
    command += (char)payload[i];
  }

  Serial.println(command);


  // ----------------------------
  // ENTRADA
  // ----------------------------

  if (command == "ENTRADA") {

    Serial.println("Comando ENTRADA");

    comandoRecebido = 1;
  }


  // ----------------------------
  // SAIDA
  // ----------------------------

  else if (command == "SAIDA") {

    Serial.println("Comando SAIDA");

    comandoRecebido = 0;
  }


  // ----------------------------
  // CHEGOU
  // ----------------------------

  else if (command == "Chegou") {

    Serial.println("Comando CHEGOU");

    comandoRecebido = 2;
  }
}


// ========================================
// MQTT RECONNECT
// ========================================

void reconnect() {

  while (!client.connected()) {

    Serial.print("Tentando se conectar ao MQTT...");

    if (client.connect("ESP32Client")) {

      Serial.println("Conectado");

      client.subscribe(mqtt_command_topic);

      Serial.print("Inscrito no topico: ");
      Serial.println(mqtt_command_topic);

    } 
    
    else {

      Serial.print("Falha, rc=");
      Serial.print(client.state());

      Serial.println(" tentando novamente em 5 segundos");

      delay(5000);
    }
  }
}


// ========================================
// SEGUIR FAIXA
// ========================================

void andar_segue_faixa() {

  Sensor1 = digitalRead(pin_S1);
  Sensor2 = digitalRead(pin_S2);


  // Ambos brancos
  if ((Sensor1 == 0) && (Sensor2 == 0)) {
    Serial.println("Ambos brancos");
    digitalWrite(dir1, HIGH);
    digitalWrite(dir2, HIGH);
    analogWrite(M1, 0);
    analogWrite(M2, 0);
  }


  // Sensor 1 preto / Sensor 2 branco
  else if ((Sensor1 == 0) && (Sensor2 == 1)) {
    Serial.println("Direita com preto");
    digitalWrite(dir1, LOW);
    digitalWrite(dir2, HIGH);
    analogWrite(M1, velocidade);
    analogWrite(M2, 0);
    //delay(100);
  }


  // Sensor 1 branco / Sensor 2 preto
  else if ((Sensor1 == 1) && (Sensor2 == 0)) {
    Serial.println("Esquerda com preto");
    digitalWrite(dir1, HIGH);
    digitalWrite(dir2, LOW);
    analogWrite(M1, 0);
    analogWrite(M2, velocidade);
    //delay(100);
  }


  // Ambos pretos
  else if ((Sensor1 == 1) && (Sensor2 == 1)) {
    Serial.println("Ambos preto");
    digitalWrite(dir1, LOW);
    digitalWrite(dir2, LOW);
    analogWrite(M1, 0);
    analogWrite(M2, 0);
  }
}


// ========================================
// GIRO DE 180 GRAUS
// ========================================
// Driver L9110S: com dir HIGH o PWM é invertido.
//   FRENTE (físico) = dir HIGH + PWM (255 - v)
//   RÉ     (físico) = dir LOW  + PWM v
//   FREIO           = dir HIGH + PWM 255 (as duas entradas em HIGH)
//   SOLTO           = dir LOW  + PWM 0
//
// A linha fica ENTRE os dois sensores quando o robô está alinhado
// (ambos brancos = seguir reto). O giro termina nessa posição.

#define GIRO_ANTI_HORARIO  1   // usado em ENTRADA (retirar)
#define GIRO_HORARIO      -1   // usado em SAIDA  (retirar2)

// ---- Calibração do giro (bateria cheia) ----
const int VEL_SAIR_LINHA  = 150;           // velocidade para sair da faixa atual (fase 1)
const int VEL_ARRANQUE    = 170;           // "empurrão" curto para o robô sair do lugar
const int VEL_GIRO_LENTO  = 115;           // velocidade BEM devagar procurando a próxima faixa (fase 2)
const int VEL_CORRECAO    = 115;           // velocidade da micro-correção
const unsigned long TEMPO_MAX_PRIMEIRA = 2000; // ms máximos esperando um sensor cruzar a 1ª faixa (a atual)
const unsigned long TIMEOUT_PROCURA = 15000; // ms máximos procurando a 2ª faixa
const unsigned long TIMEOUT_CENTRAR = 1500; // ms máximos centralizando
const unsigned long TIMEOUT_ATRAVESSAR = 3000; // ms máximos para a faixa ir de um sensor ao outro
const float FATOR_CENTRO = 0.5;             // fração do vão que ele volta (0.5 = meio exato)
const int TEMPO_FREIO = 80;                 // ms de freio ativo
const int PAUSA_ENTRE_FASES = 150;          // ms parado entre o giro rápido e a procura (mata a inércia)
const unsigned long TEMPO_ARRANQUE = 80;    // ms de "empurrão" ao voltar a girar, para vencer o atrito parado

// v de -255 (ré máxima) a +255 (frente máxima)
void aplicarMotor(int pinPWM, int pinDir, int v) {
  v = constrain(v, -255, 255);
  if (v > 0) {
    digitalWrite(pinDir, HIGH);
    analogWrite(pinPWM, 255 - v);
  } else if (v < 0) {
    digitalWrite(pinDir, LOW);
    analogWrite(pinPWM, -v);
  } else {
    digitalWrite(pinDir, LOW);
    analogWrite(pinPWM, 0);
  }
}

void motorDireito(int v)  { aplicarMotor(M1, dir1, v); }
void motorEsquerdo(int v) { aplicarMotor(M2, dir2, v); }

// Gira no próprio eixo: uma roda para frente, a outra para trás
void girarNoEixo(int sentido, int v) {
  motorDireito(sentido * v);
  motorEsquerdo(-sentido * v);
}

// Freio ativo do L9110S: evita que a inércia leve o robô além da linha
void freioAtivo() {
  digitalWrite(dir1, HIGH);
  digitalWrite(dir2, HIGH);
  analogWrite(M1, 255);
  analogWrite(M2, 255);
  delay(TEMPO_FREIO);
  pararRodas();
}

// Leitura com filtro (maioria de 3) para ignorar reflexos/ruído
bool sensorPreto(int pin) {
  int soma = 0;
  for (int i = 0; i < 3; i++) {
    soma += digitalRead(pin);
    delayMicroseconds(300);
  }
  return soma >= 2;
}

bool girar180(int sentido) {

  unsigned long t0;

  // Como funciona:
  // - 1ª faixa: logo no começo do giro, UM dos sensores passa por cima da
  //   faixa em que o robô estava. Esse é o "sPrimeira".
  // - 2ª faixa: perto dos 180°, quem chega primeiro na faixa é o OUTRO
  //   sensor ("sSegunda"). Então, depois da 1ª faixa, só ele é observado.
  //   O sPrimeira é ignorado na procura (ele não pode encerrar o giro).

  // FASE 1: gira até um sensor cruzar a 1ª faixa (a atual)
  Serial.println("Giro 180 - fase 1: esperando cruzar a 1a faixa");
  girarNoEixo(sentido, VEL_SAIR_LINHA);
  t0 = millis();
  int sPrimeira = -1;
  while (sPrimeira < 0 && millis() - t0 < TEMPO_MAX_PRIMEIRA) {
    bool p1 = sensorPreto(pin_S1);
    bool p2 = sensorPreto(pin_S2);
    if (p1 && !p2)      sPrimeira = pin_S1;
    else if (p2 && !p1) sPrimeira = pin_S2;
  }

  if (sPrimeira < 0) {
    // Nenhum sensor viu a 1ª faixa sozinho: usa a geometria do giro.
    // Girando anti-horário, o sensor da direita (S2) passa pela faixa atual;
    // girando horário, o da esquerda (S1).
    sPrimeira = (sentido == GIRO_ANTI_HORARIO) ? pin_S2 : pin_S1;
    Serial.println("  AVISO: 1a faixa nao detectada, usando o sentido do giro");
  } else {
    Serial.print("  1a faixa vista pelo sensor ");
    Serial.print(sPrimeira == pin_S1 ? "S1 (esquerda)" : "S2 (direita)");
    Serial.print(" apos (ms): ");
    Serial.println(millis() - t0);

    // Continua girando até esse sensor sair da 1ª faixa
    t0 = millis();
    while (sensorPreto(sPrimeira)) {
      if (millis() - t0 > TIMEOUT_CENTRAR) break;
    }
  }

  int sSegunda = (sPrimeira == pin_S1) ? pin_S2 : pin_S1;
  Serial.print("  2a faixa sera procurada pelo sensor ");
  Serial.println(sSegunda == pin_S1 ? "S1 (esquerda)" : "S2 (direita)");

  // TRANSIÇÃO: freia e para um instante, para a fase 2 começar devagar
  freioAtivo();
  delay(PAUSA_ENTRE_FASES);

  // FASE 2: gira BEM DEVAGAR olhando SÓ o sSegunda até ele achar a 2ª faixa
  Serial.println("Giro 180 - fase 2: procurando a 2a faixa (devagar)");
  girarNoEixo(sentido, VEL_ARRANQUE);      // empurrão curto para sair do lugar
  t0 = millis();
  bool emVelocidadeLenta = false;
  unsigned long ultimoLog = 0;
  while (!sensorPreto(sSegunda)) {
    if (!emVelocidadeLenta && millis() - t0 >= TEMPO_ARRANQUE) {
      girarNoEixo(sentido, VEL_GIRO_LENTO);
      emVelocidadeLenta = true;
    }

    // Diagnóstico: mostra os sensores a cada 100 ms no Serial Monitor
    if (millis() - ultimoLog >= 100) {
      ultimoLog = millis();
      Serial.print("  procurando... S1(esq)=");
      Serial.print(digitalRead(pin_S1));
      Serial.print(" S2(dir)=");
      Serial.println(digitalRead(pin_S2));
    }

    if (millis() - t0 > TIMEOUT_PROCURA) {
      freioAtivo();
      Serial.println("ERRO: 2a faixa nao encontrada no giro");
      return false;
    }
  }
  Serial.print("  2a faixa encontrada apos (ms): ");
  Serial.println(millis() - t0);

  // FASE 3: MEDIR o vão entre os sensores.
  // Continua devagar até o sSegunda sair do preto (faixa encostada nele) e
  // depois até o sPrimeira chegar no preto (faixa encostada no outro lado).
  // O tempo entre esses dois momentos é o "vão" entre os sensores.
  Serial.println("Giro 180 - fase 3: medindo o vao entre os sensores");
  t0 = millis();
  while (sensorPreto(sSegunda)) {
    if (millis() - t0 > TIMEOUT_CENTRAR) break;
  }
  unsigned long tSaiuSegunda = millis();
  bool atravessou = true;
  while (!sensorPreto(sPrimeira)) {
    if (millis() - tSaiuSegunda > TIMEOUT_ATRAVESSAR) { atravessou = false; break; }
  }
  unsigned long vao = millis() - tSaiuSegunda;
  freioAtivo();

  if (!atravessou) {
    // O sPrimeira não chegou na faixa: algo saiu do esperado. Para aqui.
    Serial.println("  AVISO: faixa nao chegou no outro sensor, sem centralizar");
  } else {
    Serial.print("  vao entre sensores (ms): ");
    Serial.println(vao);
    delay(PAUSA_ENTRE_FASES);

    // FASE 4: CENTRALIZAR. Volta devagar até o sPrimeira sair do preto
    // (faixa encostada nele, robô já em movimento) e depois volta mais
    // metade do vão -> a faixa fica no meio dos dois sensores.
    Serial.println("Giro 180 - fase 4: centralizando na faixa");
    girarNoEixo(-sentido, VEL_ARRANQUE);   // empurrão curto para sair do lugar
    t0 = millis();
    bool lento = false;
    while (sensorPreto(sPrimeira)) {
      if (!lento && millis() - t0 >= TEMPO_ARRANQUE) {
        girarNoEixo(-sentido, VEL_GIRO_LENTO);
        lento = true;
      }
      if (millis() - t0 > TIMEOUT_CENTRAR) break;
    }
    girarNoEixo(-sentido, VEL_GIRO_LENTO);
    delay((unsigned long)(vao * FATOR_CENTRO));
    freioAtivo();
  }

  Serial.println("Giro 180 concluido");
  return true;
}


// ========================================
// RETIRAR
// ========================================

void retirar2() {

  pararRodas();


  delay(200);


  digitalWrite(dir1, HIGH);
  digitalWrite(dir2, HIGH);

  analogWrite(M1, 0);
  analogWrite(M2, 0);

  delay(600);

  pararRodas();

  Serial.println("Subindo...");


  stepper.moveTo(3000);           

  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  delay(1500);

  pararRodas();
  
  delay(100);

  digitalWrite(dir1, LOW);
  digitalWrite(dir2, LOW);

  analogWrite(M1, velocidade);
  analogWrite(M2, velocidade);

  delay(600);

  pararRodas();

  Serial.println("Descendo...");

  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  stepper.moveTo(0);

  delay(3000);
  
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  // Virar 180 graus (sentido horário, igual ao original desta função)
  girar180(GIRO_HORARIO);
}

void retirar() {

  pararRodas();


  delay(200);


  digitalWrite(dir1, HIGH);
  digitalWrite(dir2, HIGH);

  analogWrite(M1, 0);
  analogWrite(M2, 0);

  delay(600);

  pararRodas();

  Serial.println("Subindo...");


  stepper.moveTo(3000);           

  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  delay(1500);

  pararRodas();
  
  delay(100);

  digitalWrite(dir1, LOW);
  digitalWrite(dir2, LOW);

  analogWrite(M1, velocidade);
  analogWrite(M2, velocidade);

  delay(600);

  pararRodas();

  Serial.println("Descendo...");

  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  stepper.moveTo(0);

  delay(3000);
  
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  // Virar 180 graus (sentido anti-horário, igual ao original desta função)
  girar180(GIRO_ANTI_HORARIO);
}

// ========================================
// GUARDAR
// ========================================

void guardar() {

  pararRodas();

  Serial.println("Subindo...");

  // Aproximadamente 1 volta
  stepper.moveTo(3000);           // example: one full (geared) revolution ~4096 half-steps typical
  

  delay(2000);


  digitalWrite(dir1, HIGH);
  digitalWrite(dir2, HIGH);

  analogWrite(M1, 0);
  analogWrite(M2, 0);

  delay(200);

  digitalWrite(dir1, LOW);
  digitalWrite(dir2, LOW);
  analogWrite(M1, 0);
  analogWrite(M2, 0);

  Serial.println("Descendo...");

  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }

  delay(3000);


  digitalWrite(dir1, LOW);
  digitalWrite(dir2, LOW);

  analogWrite(M1, velocidade);
  analogWrite(M2, velocidade);

  delay(200);

  pararRodas();

  // delay(100);
  // // Virar 180 graus

  // digitalWrite(dir1, HIGH);
  // digitalWrite(dir2, LOW);

  // analogWrite(M1, 0);
  // analogWrite(M2, velocidade);

  // delay(200);

  // digitalWrite(dir1, LOW);
  // digitalWrite(dir2, LOW);
  // analogWrite(M1, 0);
  // analogWrite(M2, 0);
}


// ========================================
// PARAR AS RODAS
// ========================================

void pararRodas() {
  analogWrite(M1, 0);
  analogWrite(M2, 0);

  digitalWrite(dir1, LOW);
  digitalWrite(dir2, LOW);
}


// ========================================
// SEGUIR FAIXA VERIFICANDO MQTT
// ========================================

bool seguirFaixaComMQTT() {
  Serial.println("Seguindo faixa e verificando MQTT...");

  while (true) {

    // Reconecta se perder a conexão
    if (!client.connected()) {
      pararRodas();
      reconnect();
    }

    // Processa mensagens MQTT e executa o callback
    client.loop();

    // Verifica se chegou algum comando
    int comando = comandoRecebido;

    if (comando == 2) {
      Serial.println(">>> Comando CHEGOU recebido");
      pararRodas();
      return true;
    }

    if (comando == 1 || comando == 0) {
      Serial.println(">>> Novo comando recebido durante o trajeto");
      pararRodas();
      return false;
    }

    // Nenhum comando novo: continua seguindo a faixa
    andar_segue_faixa();

    delay(10);
  }
}


// ========================================
// SETUP
// ========================================

void setup() {

  Serial.begin(115200);

  // WiFi
  setup_wifi();


  // MQTT
  client.setServer(mqtt_server, porta);
  client.setCallback(callback);


  // Sensores
  pinMode(pin_S1, INPUT);
  Serial.println("S1 OK");
  pinMode(pin_S2, INPUT);
  Serial.println("S2 OK");

  // Motores DC
  pinMode(M1, OUTPUT);
  Serial.println("M1 OK");
  pinMode(M2, OUTPUT);
  Serial.println("M2 OK");

  pinMode(dir1, OUTPUT);
  Serial.println("dir1 OK");
  pinMode(dir2, OUTPUT);
  Serial.println("dir2 OK");


  // Direção inicial
  digitalWrite(dir1, LOW );
  digitalWrite(dir2, LOW);
  analogWrite(M1, 0);
  analogWrite(M2, 0);

  // Motor de passo
  stepper.setMaxSpeed(800.0);     // try lower/higher to tune
  stepper.setAcceleration(200.0);


  Serial.println();
  Serial.println("================================");
  Serial.println("Sistema iniciado!");
  Serial.println("Versao: giro 180 com centralizacao (v6)");
  Serial.println("================================");
}


// ========================================
// LOOP PRINCIPAL
// ========================================

void loop() {

  // Mantém a conexão MQTT ativa
  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  // Guarda o comando atual
  int comando = comandoRecebido;

  // ========================================
  // ENTRADA OU SAIDA
  // ========================================

  if (comando == 1 || comando == 0) {

    // Limpa o comando que será processado
    comandoRecebido = -1;
    // Executa o procedimento inicial
    
    if (comando == 1) {
      Serial.println(">>> ENTRADA");
      retirar();
    } else {
      Serial.println(">>> SAIDA");
      retirar2();
    }

    
    

    // Segue a faixa e monitora continuamente o MQTT
    bool chegou = seguirFaixaComMQTT();

    if (chegou) {

      Serial.println(">>> CHEGOU AO DESTINO");

      // Limpa o comando CHEGOU
      comandoRecebido = -1;

      // Executa o procedimento de guardar
      guardar();

      Serial.println(">>> Procedimento concluido");

    } else {

      // Um novo comando ENTRADA ou SAIDA chegou durante
      // o trajeto. Ele permanece registrado para o próximo loop.
      Serial.println(">>> Interrompendo trajeto para novo comando");

      pararRodas();
    }
  }

  delay(10);
}
