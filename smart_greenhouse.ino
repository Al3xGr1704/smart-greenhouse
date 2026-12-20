#include <LiquidCrystal.h>
#include <DHT.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>
#include <IRremote.hpp>
#include <Stepper.h>

// 1. LCD 16x2: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// 2. DHT11 temperature & humidity sensor
#define DHTPIN 7
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// 3. RTC DS1302: DAT (IO), CLK (SCLK), RST (CE)
ThreeWire myWire(9, 6, 10);
RtcDS1302<ThreeWire> Rtc(myWire);

// 4. LDR, Relay (LED load on COM-NO), IR Receiver & Buzzer
const int ldrPin = A0;
const int relayPin = 8;
const int irPin = A5;
const int buzzerPin = 13;

// 5. 28BYJ-48 Stepper Motor + ULN2003 driver
// Middle pins (A3, A2) are swapped to match Stepper library coil sequence
const int stepsPerRev = 2048;
Stepper ventMotor(stepsPerRev, A1, A3, A2, A4);

// Thresholds for AUTO mode
const int darkThreshold = 400;     // Below 400 -> turn relay ON
const float maxTempThreshold = 26.0; // >= 26.0°C -> open vent (closes below 25.0°C)

// System state
bool autoMode = true;
bool relayOn = false;
bool ventOpen = false;
int lcdPage = 0; // 0 = Time + Temp/Humidity, 1 = Mode + Light + Relay + Vent

unsigned long lastUpdate = 0;

// Manual square wave (~1 kHz for 300 ms) instead of tone()
// Avoids Timer2 conflict with IRremote on Arduino UNO
void beepBuzzer() {
  for (int i = 0; i < 300; i++) {
    digitalWrite(buzzerPin, HIGH);
    delayMicroseconds(500);
    digitalWrite(buzzerPin, LOW);
    delayMicroseconds(500);
  }
}

void setup(){
  Serial.begin(9600);
  lcd.begin(16,2);
  dht.begin();
  Rtc.Begin();

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);

  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  ventMotor.setSpeed(10);

  // Disable onboard LED feedback (pin 13 is shared with the buzzer)
  IrReceiver.begin(irPin, DISABLE_LED_FEEDBACK);

  // Set RTC time automatically at upload if invalid
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
  if (!Rtc.IsDateTimeValid()) {
    Rtc.SetDateTime(compiled);
  }

  lcd.setCursor(0, 0);
  lcd.print("Smart Greenhouse");
  lcd.setCursor(0, 1);
  lcd.print("System ready...");
  delay(1500);
  lcd.clear();
}

void loop(){
  // Handle IR remote commands 
  if (IrReceiver.decode()){
    uint16_t cmd = IrReceiver.decodedIRData.command;
    Serial.print("IR Command: 0x");
    Serial.println(cmd, HEX);

    if (cmd == 0x45){         // CH- -> Toggle AUTO/MAN
      autoMode = !autoMode;
      lcd.clear();
    }
      else if (cmd == 0x47){          // CH+ -> Switch LCD page
        lcdPage = (lcdPage == 0) ? 1 : 0;  
        lcd.clear();
      }
        else if (!autoMode && cmd == 0x0C) {          // Button 1 -> Toggle Relay (MAN mode)
          relayOn = !relayOn;
          digitalWrite(relayPin, relayOn ? HIGH : LOW);
        }
          else if (!autoMode && cmd == 0x18) {          // Button 2 -> Toggle Vent (MAN mode)
            if (!ventOpen) {
              ventMotor.step(512);          // ~90° open
              beepBuzzer();
              ventOpen = true;
            
          }
            else {
              ventMotor.step(-512);         // ~90° close
              ventOpen = false;
            }
   }

   IrReceiver.resume();
  }

  // Read sensors, run AUTO logic & refresh LCD every 1 second
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();

    RtcDateTime now = Rtc.GetDateTime();
    float temp = dht.readTemperature();
    float humidity = dht.readHumidity();
    int lightLevel = analogRead(ldrPin);

    if (autoMode) {
      // Lighting control (LDR -> Relay)
      if (lightLevel < darkThreshold) {
        digitalWrite(relayPin, HIGH);
        relayOn = true;
      }
        else {
          digitalWrite(relayPin, LOW);
          relayOn = false;
        }

      // Ventilation control with 1°C hysteresis (DHT11 -> Stepper)
      if (!isnan(temp)) {
        if (temp >= maxTempThreshold && !ventOpen) {
          ventMotor.step(512);
          beepBuzzer();
          ventOpen = true;
        } 
          else if (temp < maxTempThreshold - 1.0 && ventOpen) {
            ventMotor.step(-512);
            ventOpen = false;
          }
      }
    }

    // Display on 16x2 LCD
    if (lcdPage == 0) {
      lcd.setCursor(0, 0);

      if (now.Hour() < 10) lcd.print("0");
      lcd.print(now.Hour()); 
      lcd.print(":");

      if (now.Minute() < 10) lcd.print("0");
      lcd.print(now.Minute()); 
      lcd.print(":");

      if (now.Second() < 10) lcd.print("0");
      lcd.print(now.Second()); 
      lcd.print(" ");

      if (isnan(temp)) {
        lcd.print("Err C ");
      } 
        else {
          lcd.print(temp, 1);
          lcd.print((char)223);
          lcd.print("C ");
        }

      lcd.setCursor(0, 1);
      if (isnan(humidity)) {
        lcd.print("H:Err  ");
      } 
        else {
          lcd.print("H:");
          lcd.print(humidity, 0);
          lcd.print("%  ");
        } 

      lcd.print(autoMode ? "AUTO " : "MAN  ");
      lcd.print(relayOn ? "R:1" : "R:0");
    } 
      else {
        lcd.setCursor(0, 0);
        lcd.print(autoMode ? "Mode:AUTO " : "Mode:MAN  ");
        lcd.print("L:");
        lcd.print(lightLevel);
        lcd.print("   ");

        lcd.setCursor(0, 1);
        lcd.print("Rel:");
        lcd.print(relayOn ? "ON " : "OFF");
        lcd.print(" Vnt:");
        lcd.print(ventOpen ? "OPEN" : "CLSD");
    }
  }
}

