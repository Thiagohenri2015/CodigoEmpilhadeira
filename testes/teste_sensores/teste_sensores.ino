#define SENSOR_1 33 //E
#define SENSOR_2 32 //D

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_1, INPUT);
  pinMode(SENSOR_2, INPUT);
}

void loop() {
  Serial.print("S1: ");
  Serial.print(digitalRead(SENSOR_1));

  Serial.print(" | S2: ");
  Serial.println(digitalRead(SENSOR_2));

  delay(300);
}
