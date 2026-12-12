#include <vehicle.h>
#include <IRremote.hpp> // ⚡ ใช้ .hpp ตามมาตรฐานของ ESP32 รุ่นใหม่
#include <ESP32Servo.h>

vehicle myCar;
ESP32PWM buzzerPWM; //Create a ESP32PWM object to control the buzzer

int Speed = 255;
int IRpin = 4;
int myServo_PIN = 25; //Declare the pin of the motor
unsigned long lastCommandTime = 0; 
const unsigned long commandTimeout = 100; 
// ⚡ ประกาศตัวแปรสำหรับเก็บค่าถอดรหัส (แก้ไขจุดที่เออร์เรอร์)
uint32_t last_decode = 0; 
uint32_t current_decode = 0;

Servo myServo; // create servo object to control a servo

#define C4 262 //Define the frequency of each note
#define D4 294
#define E4 330
#define F4 349
#define G4 392
#define A4 440
#define B4 494
#define Buzzer 33


int bpm=100;// Beats per minute
int tune[]=    // The frequencies are listed according to the short notation
{
  C4,C4,G4,G4,A4,A4,G4,
  F4,F4,E4,E4,D4,D4,C4,
  G4,G4,F4,F4,E4,E4,D4,
  G4,G4,F4,F4,E4,E4,D4,
};
float durt[]=    //List the beats according to the musical notation
{
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
  1,1,1,1,1,1,2,
}; 

/////////////////////////////////////////////////
//  LED Setup
/////////////////////////////////////////////////
#define leftLed 12  //Declare the left LED pin
#define rightLed 2  //Declare the right LED pin
const int fadeDelay = 10; // Latency per brightness change (ms)

/////////////////////////////////////////////////
//  Light Tracking Setup  
/////////////////////////////////////////////////
#define Left_sensor 35 //declare the pin of left tracking sensor
#define Middle_sensor 36 //declare the pin of middle tracking sensor
#define Right_sensor 39 //declare the pin of right tracking sensor
int Left_memory, Middle_memory, Right_memory;

/////////////////////////////////////////////////
//  void setup  
/////////////////////////////////////////////////
void setup() {
  pinMode(leftLed, OUTPUT);
  pinMode(rightLed, OUTPUT);
  Serial.begin(115200); // ⚡ แนะนำใช้ 115200 สำหรับ ESP32 และตั้งที่ Serial Monitor ให้ตรงกัน
  IrReceiver.begin(IRpin, ENABLE_LED_FEEDBACK); // เริ่มต้นระบบ IR
  myCar.Init();
  myServo.attach(myServo_PIN);//initialize servo motor
  //Set the servo motor to move to the initial position
  RunServo();
  delay(10);
  myServo.write(90); 

  pinMode(Left_sensor, INPUT);
  pinMode(Middle_sensor, INPUT);
  pinMode(Right_sensor, INPUT);
}

void loop() {
  // ตรวจสอบการรับสัญญาณ IR
  if (IrReceiver.decode()) { 
    lastCommandTime = millis(); 
    
    // ตรวจสอบสถานะการกดปุ่มค้าง (Repeat)
    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) { 
      current_decode = last_decode; 
    } else {
      current_decode = IrReceiver.decodedIRData.decodedRawData;
    }

    if (current_decode != 0) { 
      Serial.print("IR Code: 0x");
      Serial.println(current_decode, HEX);
      
      switch (current_decode) {
        case 0xB946FF00: myCar.Move(Forward, Speed); break;       //Arrow UP
        case 0xEA15FF00: myCar.Move(Backward, Speed); break;      //Arrow DOWN
        case 0xBB44FF00: myCar.Move(Move_Left, Speed); break;     //Arrow LEFT
        case 0xBC43FF00: myCar.Move(Move_Right, Speed); break;    //Arrow RIGHT
        case 0xE916FF00: myCar.Move(Top_Left, Speed); break;      //No.1 NW
        case 0xF20DFF00: myCar.Move(Top_Right, Speed); break;     //No.3 NE
        case 0xF708FF00: myCar.Move(Bottom_Left, Speed); break;   //No.7 SW
        case 0xA55AFF00: myCar.Move(Bottom_Right, Speed); break;  //No.9 SE
        case 0xF30CFF00: myCar.Move(Contrarotate, Speed); break;  //No.4
        case 0xA15EFF00: myCar.Move(Clockwise, Speed); break;     //No.6
        case 0xBF40FF00: PlaySound(); IrReceiver.resume();break ; //OK
        case 0xAD52FF00: myServo.write(90); break;                // 0
        case 0xBD42FF00: myServo.write(180); break;               // *
        case 0xB54AFF00: myServo.write(0); break;                 // # 
        case 0xE718FF00: LEDBreathe(); break;                     // 5
        case 0xE619FF00: RunServo(); break;                       // 2
      }  
      last_decode = current_decode; // บันทึกค่าล่าสุดเก็บไว้
    }
   
    IrReceiver.resume(); // รับสัญญาณถัดไป
  }

  // หากไม่มีสัญญาณใหม่เข้ามาเกิน 100 มิลลิวินาที ให้รถหยุด
  if (millis() - lastCommandTime > commandTimeout) {
    myCar.Move(Stop, 0); 
  }
  
  delay(10); // ⚡ เคลียร์ Watchdog ป้องกันบอร์ดค้าง/รีสตาร์ต
  
  //Read the value of left tracking sensor
  if (analogRead(Left_sensor) != Left_memory) {
    Serial.print("Left_sensor_value:");
    Serial.println(analogRead(Left_sensor));
    Left_memory = analogRead(Left_sensor);
  }
  //Read the value of Middle tracking sensor
  if (analogRead(Middle_sensor) != Middle_memory) {
    Serial.print("Middle_sensor_value:");
    Serial.println(analogRead(Middle_sensor));
    Middle_memory = analogRead(Middle_sensor);
  }

 //Read the value of right tracking sensor
  if (analogRead(Right_sensor) != Right_memory) {
    Serial.print("Right_sensor_value:");
    Serial.println(analogRead(Right_sensor));
    Right_memory = analogRead(Right_sensor);
  }
}

/////////////////////////////////////////////////
//  void Playsound Buzzer Play Sound  
/////////////////////////////////////////////////
void PlaySound(){
  for(int x = 0; x < 28; x++) { 
    // Re-attach pin before driving frequency
    if (!buzzerPWM.attached()) {
      buzzerPWM.attachPin(Buzzer, 1000, 10);
    }
    
    buzzerPWM.writeTone(tune[x]); 
    delay(60000 / bpm * durt[x]);
    
    // Detach pin entirely to cut power cleanly and safely silence it
    buzzerPWM.detachPin(Buzzer); 
    delay(20); // Small rest between notes for music clarity
  }
}  

/////////////////////////////////////////////////
//  void LEDBreathe (Blink slowly)   
/////////////////////////////////////////////////
void LEDBreathe(){
  for (int brightness = 0; brightness <= 255; brightness++)
  {
    analogWrite(leftLed,brightness);
    analogWrite(rightLed,brightness);
    delay(fadeDelay);
  }//gradually Turn on the headlights 
  for (int brightness = 255; brightness >= 0; brightness--)
  {
    analogWrite(leftLed,brightness);
    analogWrite(rightLed,brightness);
    delay(fadeDelay);
  }//Gradually extinguish the headlights
}


//void RunServoAngle(int angle) {
//    //Servo motor to angle required
//    myServo.write(angle);
//    delay(10); 
//}

/////////////////////////////////////////////////
//  void RunServo servo motor movement  
/////////////////////////////////////////////////
void RunServo() {
  for(int angle = 0;angle <= 180;angle++){
    //Servo motor from 0 degrees to 180 degrees
    myServo.write(angle);
    delay(10); 
  }
  for(int angle = 180;angle >= 0;angle--){
    //Servo motor from 180 degrees to 0 degrees
    myServo.write(angle);
    delay(10); 
  }
}
