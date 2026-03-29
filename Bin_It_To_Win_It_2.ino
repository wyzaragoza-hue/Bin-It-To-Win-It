#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

Servo gateServo;     
Servo diverterServo; 
Servo rewardServos[3]; 

// Pin Definitions
const int trigValidate = 14, echoValidate = 15; 
const int trigFull = 4, echoFull = 5;           
const int irPlastic = 6;
const int beamSensor = 8;                       
const int buzzer = 39; // Buzzer Pin
const int btnStart = 31;
const int btnRewards[] = {32, 33, 34};          

// Variables
float userPoints = 0.0;
bool sessionActive = false;
const int BIN_FULL_THRESHOLD = 10; 

void setup() {
  lcd.init();
  lcd.backlight();
  
  pinMode(buzzer, OUTPUT);
  gateServo.attach(10);     
  diverterServo.attach(11); 
  gateServo.write(0);       
  diverterServo.write(90);  
  
  for(int i=0; i<3; i++) {
    rewardServos[i].attach(46 + i); 
    rewardServos[i].write(0);
  }

  pinMode(trigValidate, OUTPUT); pinMode(echoValidate, INPUT);
  pinMode(trigFull, OUTPUT); pinMode(echoFull, INPUT);
  pinMode(irPlastic, INPUT);
  pinMode(beamSensor, INPUT_PULLUP);
  pinMode(btnStart, INPUT_PULLUP);
  for(int i=0; i<3; i++) pinMode(btnRewards[i], INPUT_PULLUP);

  lcd.print("SYSTEM READY");
  tone(buzzer, 1500, 200); // Startup beep
  delay(1500);
}

void loop() {
  if (getDistance(trigFull, echoFull) < BIN_FULL_THRESHOLD) {
    lcd.setCursor(0, 0);
    lcd.print("   BIN FULL!    ");
    lcd.setCursor(0, 1);
    lcd.print(" PLEASE EMPTY  ");
    return;
  }

  if (!sessionActive) {
    lcd.setCursor(0, 0);
    lcd.print("  WELCOME USER    ");
    lcd.setCursor(0, 1);
    lcd.print("   PRESS START   ");
    if (digitalRead(btnStart) == LOW) {
      sessionActive = true;
      tone(buzzer, 2000, 100);
      lcd.clear();
    }
  } else {
    handleWasteDetection();
  }
}

void handleWasteDetection() {
  lcd.setCursor(0, 0);
  lcd.print("INSERT WASTE... ");
  lcd.setCursor(0, 1);
  lcd.print("POINTS: "); lcd.print(userPoints, 1);

  if (digitalRead(beamSensor) == LOW) { 
    delay(50); // Faster response
    
    bool isPlastic = (digitalRead(irPlastic) == LOW);
    if (isPlastic) {
      diverterServo.write(45); 
    } else {
      diverterServo.write(135); 
    }

    gateServo.write(90); 
    lcd.clear();
    lcd.print("PROCESSING...");
    
    unsigned long startTime = millis();
    bool validated = false;
    while (millis() - startTime < 2000) { 
      if (getDistance(trigValidate, echoValidate) < 22) { // 9 inches
        validated = true;
        break;
      }
    }

    if (validated) {
      userPoints += 0.1; 
      tone(buzzer, 2500, 150); // Validation Beep
      lcd.setCursor(0,1);
      lcd.print("VALIDATED! +0.1");
    } else {
      tone(buzzer, 500, 500); // Error Tone
      lcd.setCursor(0,1);
      lcd.print("NOT DETECTED");
    }

    delay(800);
    gateServo.write(0);      
    diverterServo.write(90); 
    
    checkRewardEligibility();
  }
}

void checkRewardEligibility() {
  if (userPoints >= 5.0) {
    lcd.clear();
    lcd.print("REWARD READY!");
    lcd.setCursor(0,1);
    
    if (userPoints < 6.0) lcd.print("PRESS B3");
    else if (userPoints < 11.0) lcd.print("B3 or B4");
    else lcd.print("B3, B4, or B5");

    unsigned long rewardWait = millis();
    while (millis() - rewardWait < 10000) { 
      for (int i = 0; i < 3; i++) {
        if (digitalRead(btnRewards[i]) == LOW) {
          if (i == 0 && userPoints >= 5.0) { dispense(0, 5.0); return; }
          if (i == 1 && userPoints >= 6.0) { dispense(1, 6.0); return; }
          if (i == 2 && userPoints >= 11.0) { dispense(2, 11.0); return; }
        }
      }
    }
  }
}

void dispense(int index, float cost) {
  lcd.clear();
  lcd.print("DISPENSING...");
  tone(buzzer, 1800, 800); // Longer reward tone
  rewardServos[index].write(180);
  delay(1000); 
  rewardServos[index].write(0);
  userPoints -= cost;
  sessionActive = false; 
}

long getDistance(int trig, int echo) {
  digitalWrite(trig, LOW); delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long duration = pulseIn(echo, HIGH, 20000); 
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}