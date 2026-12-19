#include <Servo.h>

int Byte1, Byte2, servo; // add servo byte
int myint1, myint2, myint3, myint4, myint5, myint6;

Servo myservo1;
Servo myservo2; // You can enable this and attach to another pin if needed
Servo myservo3;
Servo myservo4;
Servo myservo5;
Servo myservo6;

void setup() {
  Serial.begin(115200);

  Serial.print("single servo control over serial SS19\n");

  myservo1.attach(8, 900, 2100); // servo 1 on pin 6
  myservo2.attach(7, 900, 2100); 
  myservo3.attach(6, 900, 2100); 
  myservo4.attach(5, 900, 2100);
  myservo5.attach(4, 900, 2100);
  myservo6.attach(3, 900, 2100);
}

void loop() {
  // Wait for all 3 bytes: servo, Byte1 (MSB), Byte2 (LSB)
  if (Serial.available() >= 3) {
    servo = Serial.read();   // First byte: servo selection
    Byte1 = Serial.read();   // Second byte: MSB
    Byte2 = Serial.read();   // Third byte: LSB

    // Echo back what was received
    Serial.print(servo); Serial.print(",");
    Serial.print(Byte1); Serial.print(",");
    Serial.print(Byte2); Serial.print(",");
    if(servo == 1){
      myint1 = Byte1 * 256 + Byte2;
      Serial.print(myint1); Serial.print("\n");
      myservo1.writeMicroseconds(myint1);
    }
    if(servo == 2){
      myint2 = Byte1 * 256 + Byte2;
      Serial.print(myint2); Serial.print("\n");
      myservo2.writeMicroseconds(myint2);
    }
    if(servo == 3){
      myint3 = Byte1 * 256 + Byte2;
      Serial.print(myint3); Serial.print("\n");
      myservo3.writeMicroseconds(myint3);
    }
    if(servo == 4){
      myint4 = Byte1 * 256 + Byte2;
      Serial.print(myint4); Serial.print("\n");
      myservo4.writeMicroseconds(myint4);
    }
    if(servo == 5){
      myint5 = Byte1 * 256 + Byte2;
      Serial.print(myint5); Serial.print("\n");
      myservo5.writeMicroseconds(myint5);
    }
    if(servo == 6){
      myint6 = Byte1 * 256 + Byte2;
      Serial.print(myint6); Serial.print("\n");
      myservo6.writeMicroseconds(myint6);
    }
    
    
    
  }
}
