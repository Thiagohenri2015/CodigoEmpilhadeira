// ========================================
// TESTE DOS MOTORES DC
// ESP32 + Ponte H
// ========================================

// MOTOR DA DIREITA
#define M1   19 // Pino_Velocidade 1º Motor ( 0 a 255)_ Porta IN2 ponte H;
#define dir1 18 //Pino_Direção do 1º Motor: Para frente / Para trás (HIGH ou LOW)_ porta IN1 ponte H;

// MOTOR DA ESQUERDA
#define M2   25
#define dir2 26

// Velocidade: 0 a 255
int velocidade = 150;


void setup() {

  Serial.begin(115200);

  // ----------------------------
  // Configuração dos motores
  // ----------------------------

  //Setamos os pinos de controle dos motores como saída
  pinMode(M1, OUTPUT);
  pinMode(M2, OUTPUT);
  pinMode(dir1, OUTPUT);
  pinMode(dir2, OUTPUT);
  
  //Setamos a direção inicial do motor como 0, isso fará com que ambos os motores girem para frente
  digitalWrite(dir1, HIGH);
  digitalWrite(dir2, HIGH);


  Serial.print("Velocidade: ");
  Serial.println(velocidade);
}


void loop() {

    analogWrite(M1, velocidade); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, velocidade);
    delay(2000);
    analogWrite(M1, 0); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, 0);
    delay(2000);
    analogWrite(M1, velocidade); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, 0);
    delay(2000);
    analogWrite(M1, 0); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, 0);
    delay(2000);
    analogWrite(M1, 0); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, velocidade);
    delay(2000);
    analogWrite(M1, 0); // Ambos motores ligam na mesma velocidade
    analogWrite(M2, 0);
}
