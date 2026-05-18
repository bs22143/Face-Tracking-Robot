#include <AFMotor.h>
#include <NewPing.h>
#include <Servo.h>

const int servoNeckPin = A0;
const int trigPin = A1;
const int echoPin = A2;
const int laserPin = A3;

const int servoXPin = 9;
const int servoYPin = 10;

NewPing sonar(trigPin, echoPin, 200);

AF_DCMotor motor1(1, MOTOR12_1KHZ);
AF_DCMotor motor2(2, MOTOR12_1KHZ);
AF_DCMotor motor3(3, MOTOR34_1KHZ);
AF_DCMotor motor4(4, MOTOR34_1KHZ);

Servo servoNeck;
Servo servoX;
Servo servoY;

const int Uturn = 1000;
int posX = 90;
int posY = 90;
bool isFace = false;

unsigned long Time = -1;
int timeCalculation = 1000;
const int resetSystem = 3;

void setup() {
  Serial.begin(115200);
  Serial.println("Start.");
  
  servoNeck.attach(servoNeckPin);
  servoX.attach(servoXPin);
  servoY.attach(servoYPin);
  servoNeck.write(80);
  servoX.write(posX);
  servoY.write(posY);

  pinMode(laserPin, OUTPUT);
  digitalWrite(laserPin, LOW);
  
  setSpeedCar(150); // set car speed
}

void loop() {
  faceTracker();
  if(isFace){
    checker();
  }
  else{
   autoDrive();
  }
}

void faceTracker() {
  if(Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    Serial.println(data);
    
    if (data.startsWith("FACE:")) {
      if(!isFace){
        isFace = true;
        moveStop();
        digitalWrite(laserPin, HIGH);
      }
      Time = -1;
      
      // "FACE:120,85"
      int commaIndex = data.indexOf(',');
      if (commaIndex > 0) {
        int targetX = data.substring(5, commaIndex).toInt();
        int targetY = data.substring(commaIndex + 1).toInt();
        
        posX = map(targetX, 0, 320, 0, 180);
        posY = map(targetY, 0, 240, 0, 180);
        
        servoX.write(posX);
        servoY.write(posY);
      }
    }
  }
}

void checker(){
  static unsigned long timer = millis();
  if (millis() - timer > timeCalculation) {
    timer = millis();
    Time++;
    if(Time >= resetSystem){
      isFace = false;
      posX = 90;
      posY = 90;
      servoX.write(posX);
      servoY.write(posY);
      digitalWrite(laserPin, LOW);
    }
//    Serial.print("Time: ");
//    Serial.println(Time);
  }
}

void autoDrive(){
  int distance = readPing();
  delay(100);
  if (distance <= 20) {
    moveStop();
    delay(100);
    moveBackward();
    delay(700);
    moveStop();
    delay(100);
    int  distanceR = lookRight();
    delay(100);
    int distanceL = lookLeft();
    delay(100);
    if (distanceR >= distanceL) {
      turnRight();
      delay(Uturn);
      moveStop();
      delay(100);
    }
    else {
      turnLeft();
      delay(Uturn);
      moveStop();
      delay(100);
    }
  }
  else {
    moveForward();
  }
}

int lookRight() {
  servoNeck.write(10);
  delay(500);
  int distance = readPing();
  delay(100);
  servoNeck.write(80);
  return distance;
}

int lookLeft() {
  servoNeck.write(150);
  delay(500);
  int distance = readPing();
  delay(100);
  servoNeck.write(80);
  return distance;
}

int readPing() {
  int cm = sonar.ping_cm();
  if (cm < 0) cm = 0;
  return cm;
}

void moveStop() {
  motor1.run(RELEASE);
  motor2.run(RELEASE);
  motor3.run(RELEASE);
  motor4.run(RELEASE);
}

void moveForward() {
  motor1.run(FORWARD);
  motor2.run(FORWARD);
  motor3.run(FORWARD);
  motor4.run(FORWARD);
}

void moveBackward() {
  motor1.run(BACKWARD);
  motor2.run(BACKWARD);
  motor3.run(BACKWARD);
  motor4.run(BACKWARD);
}

void turnLeft() {
  motor1.run(FORWARD);
  motor2.run(FORWARD);
  motor3.run(BACKWARD);
  motor4.run(BACKWARD);
}

void turnRight() {
  motor1.run(BACKWARD);
  motor2.run(BACKWARD);
  motor3.run(FORWARD);
  motor4.run(FORWARD);
}

void setSpeedCar(int _speed) {
  motor1.setSpeed(_speed);
  motor2.setSpeed(_speed);
  motor3.setSpeed(_speed);
  motor4.setSpeed(_speed);
}
