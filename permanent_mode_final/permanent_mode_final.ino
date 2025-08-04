// Date and time functions using a DS3231 RTC connected via I2C and Wire lib
#define BLYNK_TEMPLATE_ID "TMPL3H58UJUUJ"
#define BLYNK_TEMPLATE_NAME "real time without rtc"
#define EEPROM_SIZE 15
#define RNOMINAL 100.0
#define RREF 430

#include <Adafruit_MAX31865.h>    //For PT100 Sensor and MAX31865 Module
#include <EEPROM.h>               //To enable comunication with EEPROM
#include <Wire.h>                 //For communication with I2C Devices
#include <RTClib.h>               //To enable comunication with RTC
#include <LiquidCrystal_I2C.h>    //To control LCD(I2C) screen
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <TimeLib.h>
#include <WidgetRTC.h>

void displayTime(void); 
void displayTemp(void);
void SetTemp2(void);
void TempControl(void);

//DateTime now;
RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
Adafruit_MAX31865 thermo = Adafruit_MAX31865(14,32,35,19);  //CS,SDI,SDO,CLK Pins

char auth[] = "ZhfCEg-3aNfNUfNjVSWvCZGRoXTUlg36";
char ssid[] = "Tilk-2GHz";//Enter your WIFI name
char pass[] = "snet12345";//Enter your WIFI password

volatile bool buttonPressed6 = false;  // Flag to indicate if Set Temp button was pressed
volatile bool buttonPressed7 = false;  // Flag to indicate if Enter button (Permanent Hot Mode button) was pressed
int extra1 = 0;
int extra2 = 0;
int limit = 0;
 
void setup () {

  //lcd.begin(16,2);
  lcd.init();
  lcd.backlight();

  Serial.begin(9600);
//rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  EEPROM.begin(EEPROM_SIZE);
  thermo.begin(MAX31865_3WIRE);   //MAX31865 Module with Temperature Sensor

  pinMode(23,INPUT_PULLUP); //Set Temp Button
  attachInterrupt(digitalPinToInterrupt(23), handleButtonPress6, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(27,INPUT_PULLUP); //Enter Button (Permanent Hot Mode button)
  attachInterrupt(digitalPinToInterrupt(27), handleButtonPress7, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(A0,INPUT);   //Potentiometer Input-GPIO36 Pin
  pinMode(4,OUTPUT);   //LED Pin for indicating output 
  pinMode(15,OUTPUT);  //Relay Output to Gas Burner of Water Heater System

  if (! rtc.begin()) {
    Serial.println("Couldn't find RTC");
    Serial.flush();
    while (1) delay(10);
  }

  if (rtc.lostPower()) {
    Serial.println("RTC lost power, let's set the time!");
    
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void loop () {
    DateTime now = rtc.now();
    displayTime(now);

    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    displayTemp(temp);

    Serial.println("Tilak the great");
if(buttonPressed7)    //Button for selecting Permanent Hot Mode  
{
  EEPROM.write(5, 10);    /*This is the tempset initially. When user comes into permanent hot mode, at that time he has to set the temperature. If he sets 70 degree, then at that temp, the gas flame will stop and he can again set the temp until the water temp falls to 65 degree, as after that the flame starts again to reach 70 degree
                          I am writing tempset as 10 degree as If current temperature(of water) is greater than or equal to 6 degree, then every time the user will have to set the temperature.This is an additional functionality of setting temp every time when he comes to permanent hot mode*/
  int keypress3=0;

    Serial.println("Permanent Hot Mode button pulse received! Running inside...");
    delay(1000);
    buttonPressed7=false;
    keypress3++;
        //Serial.print(keypress3);

  while(keypress3==1)
    {
      DateTime now = rtc.now();
    displayTime(now);

    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    displayTemp(temp);

    delay(1000);
      //Serial.println("Viswas");
              //lcd.clear();

if(buttonPressed6){  //Set Temp button Pressed
    Serial.println("Set Temp Button pulse received! Running function...");
    buttonPressed6=false;    
    SetTemp2();
    //int flag=1;
  }

  int tempset = EEPROM.read(5);
  Serial.println(tempset);

  if(temp <= tempset-5){    //Condition for mentioning the bottom range of temp, at which the gas flame starts again to reach the tempset
    limit=1;
    TempControl();
  }
  while(buttonPressed7)
        {
        Serial.println("button pressed for going out of above loop");
        Serial.println("keypressed number");
        Serial.println(keypress3);
        lcd.setCursor(0,0);
        lcd.println("Permanent Hot    ");
        lcd.setCursor(0,1);
        lcd.println("Mode Finished    ");   
        delay(2000);     
        lcd.clear();
        buttonPressed7=false;
        keypress3++;
        break;
        }
    }
    Serial.println("keypressed");
    Serial.println(keypress3);
    Serial.println("Out of the permanent hot mode");
    keypress3=0;
  }

  delay(1000);
}

void handleButtonPress6() {
  buttonPressed6 = true;
}
void handleButtonPress7() {
  buttonPressed7 = true;
}

void TempControl()    //Function for Output of Permanent Hot Mode
{
  float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)

  int tempset = EEPROM.read(5);

  while(temp < tempset && limit==1)    //Limit will be 1 if and only if the temp<=tempset-5. It means that after going to tempset(eg:70), flame will not be fired again until temp reaches 65 degree.
  {
    //break;
    DateTime now = rtc.now();
    float temp = thermo.temperature(RNOMINAL,RREF);   //public: float temperature(float RTDnominal, float refResistor)

        Serial.print("Tilak: ");
        Serial.println(temp);
        Serial.print("Temp set to:");
        Serial.println(tempset);
        delay(1000);

    digitalWrite(4,HIGH);
    digitalWrite(15,HIGH);
    displayTime(now);
    displayTemp(temp);

    if(temp >= tempset){
        digitalWrite(4,LOW);
        digitalWrite(15,LOW);
        Serial.println("Crossed the limit");
        limit = 0;
    }
  }
        
}

void SetTemp2()       //Function for setting the temperature in Permanent Hot Mode
{
  int key_press1;
  int temp1;
  int var5;

  key_press1++;

    while(key_press1==1)
    {
        lcd.clear();
        var5 = analogRead(A0);
        Serial.println("Pot data:");
        Serial.println(var5);
        temp1 = map(var5,0,4095,0,75);
        lcd.setCursor(0,0);
        lcd.print("Set Temp: ");
        lcd.print(temp1,DEC);
        Serial.println(temp1);
        delay(500);
        Serial.println("key pressed number:");
        Serial.println(key_press1);
        while(buttonPressed6)
        {
        Serial.println("button pressed for going out of loop");
        Serial.println("keypressed number");
        Serial.println(key_press1);
        lcd.clear();
        buttonPressed6=false;
        key_press1++;
        break;
        } 
    }

    EEPROM.write(5, temp1);
    EEPROM.commit();
    Serial.println("keypressed");
    Serial.println(key_press1);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Temperature Set");
    lcd.setCursor(5,1);
    lcd.print(temp1, DEC);
    lcd.print(" C");
    delay(2000);
    lcd.clear();
    key_press1=0;
  
}

void displayTime(DateTime now)    // <===== Displays current time in hh:mm:ss format
{
    Serial.print("Time:");
    Serial.print(now.hour(), DEC);
    Serial.print(':');
    Serial.print(now.minute(), DEC);
    Serial.print(':');
    Serial.print(now.second(), DEC);
    Serial.println();

  lcd.setCursor(0,0);
  lcd.print("Time:");
  lcd.print(now.hour());
  lcd.print(':');
  lcd.print(now.minute());
  lcd.print(':');
  lcd.print(now.second());
  lcd.print("    ");
} 

void displayTemp(float temp)      // <===== Displays current temperature (of water) in degree Celsius
{
    Serial.print("Temperature:");
    Serial.println(temp);
    lcd.setCursor(0,1);
    lcd.print("Temp:");
    lcd.print(temp);
    lcd.print(" C");
}