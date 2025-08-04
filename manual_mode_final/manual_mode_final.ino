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
void SetTime(void);
void SetTemp(void);
void Output(void);

//DateTime now;
RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
Adafruit_MAX31865 thermo = Adafruit_MAX31865(14,32,35,19);  //CS,SDI,SDO,CLK Pins

char auth[] = "ZhfCEg-3aNfNUfNjVSWvCZGRoXTUlg36";
char ssid[] = "Tilk-2GHz";//Enter your WIFI name
char pass[] = "snet12345";//Enter your WIFI password

volatile bool buttonPressed1 = false;  // Flag to indicate if Set Time button is pressed
volatile bool buttonPressed2 = false;  // Flag to indicate if MT On button was pressed
volatile bool buttonPressed3 = false;  // Flag to indicate if MT Off button was pressed
volatile bool buttonPressed4 = false;  // Flag to indicate if ET On button was pressed
volatile bool buttonPressed5 = false;  // Flag to indicate if ET Off button was pressed
volatile bool buttonPressed6 = false;  // Flag to indicate if Set Temp button was pressed
volatile bool buttonPressed7 = false;  // Flag to indicate if Enter button was pressed
int extra1 = 0;
int extra2 = 0;
 
void setup () {

  //lcd.begin(16,2);
  lcd.init();
  lcd.backlight();

  Serial.begin(9600);
//rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  EEPROM.begin(EEPROM_SIZE);
  thermo.begin(MAX31865_3WIRE);

  pinMode(13,INPUT_PULLUP); //Set Time Button
  attachInterrupt(digitalPinToInterrupt(13), handleButtonPress1, RISING); //Don't keep the key pressing. Just press and release,this function will detect interrupt

  pinMode(33,INPUT_PULLUP); //Morning Time On Button
  attachInterrupt(digitalPinToInterrupt(33), handleButtonPress2, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(25,INPUT_PULLUP); //Morning Time Off Button
  attachInterrupt(digitalPinToInterrupt(25), handleButtonPress3, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(26,INPUT_PULLUP); //Evening Time On Button
  attachInterrupt(digitalPinToInterrupt(26), handleButtonPress4, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(34,INPUT_PULLUP); //Evening Time Off Button
  attachInterrupt(digitalPinToInterrupt(34), handleButtonPress5, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(23,INPUT_PULLUP); //Set Temp Button
  attachInterrupt(digitalPinToInterrupt(23), handleButtonPress6, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(27,INPUT_PULLUP); //Enter Button
  attachInterrupt(digitalPinToInterrupt(27), handleButtonPress7, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called

  pinMode(A0,INPUT); //Potentiometer Input-GPIO36 Pin
  pinMode(4,OUTPUT);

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

  if(buttonPressed1){  //Set Time button Pressed
    Serial.println("Set Time Button pulse received! Running function...");
    delay(2000); //After pressing SetTime button, wait 2sec for any On/Off Button to be pressed
    SetTime();
    buttonPressed1=false;
  }

  if(buttonPressed6){  //Set Temp button Pressed
    Serial.println("Set Temp Button pulse received! Running function...");
    buttonPressed6=false;    
    SetTemp();
  }

  int info2 = EEPROM.read(1);
  int info4 = EEPROM.read(3);

    if(now.hour()>=info2){
    extra1=0;
    }
    if(now.hour()>=info4){
    extra2=0;
    }

    if(extra1==0 || extra2==0){
    Output();
    }

  delay(1000);
}

void handleButtonPress1() {
  buttonPressed1 = true;
}
void handleButtonPress2() {
  buttonPressed2 = true;
}
void handleButtonPress3() {
  buttonPressed3 = true;
}
void handleButtonPress4() {
  buttonPressed4 = true;
}
void handleButtonPress5() {
  buttonPressed5 = true;
}
void handleButtonPress6() {
  buttonPressed6 = true;
}
void handleButtonPress7() {
  buttonPressed7 = true;
}

void Output()
{
  DateTime now = rtc.now();
  float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)

  int info1 = EEPROM.read(0);
  int info2 = EEPROM.read(1);
  //info2+=24;                Our System will not be On between 23:00 & 00:00 due to below loop condition
  int info3 = EEPROM.read(2);
  int info4 = EEPROM.read(3);
  int tinfo = EEPROM.read(4);

  int var1=now.hour();
 //int var1=0;
  while(var1==info1 && var1<info2 && extra1==0)    //First 2 coditions for output during time limits, last condition to not run the loop once it is terminated by temp. limit
  {
    //break;
    DateTime now = rtc.now();
    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    Serial.print(var1);
        Serial.print("Tilak: ");
        Serial.println(info1);
        Serial.println(info2);
        Serial.println(now.second());
        Serial.println(temp);
        Serial.print("Temp set to:");
      Serial.println(tinfo);
        delay(1000);

    digitalWrite(4,HIGH);
    displayTime(now);
    displayTemp(temp);
    var1=now.hour();
    if(temp>=tinfo)
    {
      Serial.print("Entered and Gone");
      digitalWrite(4,LOW);
      var1++;
      extra1=1;
      Serial.print(var1);
    }
  }

    while(var1==info3 && var1<info4 && extra2==0)    //First 2 coditions for output during time limits, last condition to not run the loop once it is terminated by temp. limit
  {
    //break;
    DateTime now = rtc.now();
    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    Serial.print(var1);
        Serial.print("Tilak: ");
        Serial.println(info3);
        Serial.println(info4);
        Serial.println(now.second());
        Serial.println(temp);
        Serial.print("Temp set to:");
      Serial.println(tinfo);
        delay(1000);

    digitalWrite(4,HIGH);
    displayTime(now);
    displayTemp(temp);
    var1=now.hour();
    if(temp>=tinfo)
    {
      Serial.print("Entered and Gone");
      digitalWrite(4,LOW);
      var1++;
      extra2=1;
      Serial.print(var1);
    }
  }
  
}

void SetTemp()  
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

    EEPROM.write(4, temp1);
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


void SetTime()  
{
  int keypress1,keypress2,keypress3,keypress4;
  int m_on_hour, m_off_hour, e_on_hour, e_off_hour;
  int var1,var2,var3,var4;

  while(buttonPressed2)  // <====== Morning Time ON button pressed
  {

  Serial.println("Morning Time On pulse received! Running function...");
  buttonPressed2=false;

    keypress1++;

    while(keypress1==1)
    {
        lcd.clear();
        var1 = analogRead(A0);
        Serial.println("Pot data:");
        Serial.println(var1);
        m_on_hour = map(var1,0,4095,0,23);
        lcd.setCursor(0,0);
        lcd.print("Set on Hour: ");
        lcd.print(m_on_hour,DEC);
        Serial.println(m_on_hour);
        delay(500);
        Serial.println("key pressed number:");
        Serial.println(keypress1);
        while(buttonPressed2)
        {
        Serial.println("button pressed for going out of first loop");
        Serial.println("keypressed number");
        Serial.println(keypress1);
        lcd.clear();
        buttonPressed2=false;
        keypress1++;
        break;
        } 
    }

    EEPROM.write(0, m_on_hour);
    EEPROM.commit();
    Serial.println("keypressed");
    Serial.println(keypress1);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Morning Time On");
    lcd.setCursor(5,1);
    lcd.print(m_on_hour, DEC);
    lcd.print(":00");
    delay(2000);
    lcd.clear();
    keypress1=0;
  }

 while(buttonPressed3)  // <====== Morning Time Off button pressed
  {

  Serial.println("Morning Time Off pulse received! Running function...");
  buttonPressed3=false;

    keypress2++;

    while(keypress2==1)
    {
        lcd.clear();
        var2 = analogRead(A0);
        Serial.println("Pot data:");
        Serial.println(var2);
        m_off_hour = map(var2,0,4095,0,23);
        lcd.setCursor(0,0);
        lcd.print("Set off Hour: ");
        lcd.print(m_off_hour,DEC);
        Serial.println(m_off_hour);
        delay(500);
        Serial.println("key pressed number:");
        Serial.println(keypress2);
        while(buttonPressed3)
        {
        Serial.println("button pressed for going out of first loop");
        Serial.println("keypressed number");
        Serial.println(keypress2);
        lcd.clear();
        buttonPressed3=false;
        keypress2++;
        break;
        } 
    }

    EEPROM.write(1, m_off_hour);
    EEPROM.commit();
    Serial.println("keypressed");
    Serial.println(keypress2);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Morning Time Off");
    lcd.setCursor(5,1);
    lcd.print(m_off_hour, DEC);
    lcd.print(":00");
    delay(2000);
    lcd.clear();
    keypress2=0;
  }

    while(buttonPressed4)  // <====== Evening Time ON button pressed
  {

  Serial.println("Evening Time On pulse received! Running function...");
  buttonPressed4=false;

    keypress3++;

    while(keypress3==1)
    {
        lcd.clear();
        var3 = analogRead(A0);
        Serial.println("Pot data:");
        Serial.println(var3);
        e_on_hour = map(var3,0,4095,0,23);
        lcd.setCursor(0,0);
        lcd.print("Set on Hour: ");
        lcd.print(e_on_hour,DEC);
        Serial.println(e_on_hour);
        delay(500);
        Serial.println("key pressed number:");
        Serial.println(keypress3);
        while(buttonPressed4)
        {
        Serial.println("button pressed for going out of first loop");
        Serial.println("keypressed number");
        Serial.println(keypress3);
        lcd.clear();
        buttonPressed4=false;
        keypress3++;
        break;
        } 
    }

    EEPROM.write(2, e_on_hour);
    EEPROM.commit();
    Serial.println("keypressed");
    Serial.println(keypress3);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Evening Time On");
    lcd.setCursor(5,1);
    lcd.print(e_on_hour, DEC);
    lcd.print(":00");
    delay(2000);
    lcd.clear();
    keypress3=0;
  }

    while(buttonPressed5)  // <====== Evening Time OFF button pressed
  {

  Serial.println("Evening Time Off pulse received! Running function...");
  buttonPressed5=false;

    keypress4++;

    while(keypress4==1)
    {
        lcd.clear();
        var4 = analogRead(A0);
        Serial.println("Pot data:");
        Serial.println(var4);
        e_off_hour = map(var4,0,4095,0,23);
        lcd.setCursor(0,0);
        lcd.print("Set off Hour: ");
        lcd.print(e_off_hour,DEC);
        Serial.println(e_off_hour);
        delay(500);
        Serial.println("key pressed number:");
        Serial.println(keypress4);
        while(buttonPressed5)
        {
        Serial.println("button pressed for going out of first loop");
        Serial.println("keypressed number");
        Serial.println(keypress4);
        lcd.clear();
        buttonPressed5=false;
        keypress4++;
        break;
        } 
    }

    EEPROM.write(3, e_off_hour);
    EEPROM.commit();
    Serial.println("keypressed");
    Serial.println(keypress4);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Evening Time Off");
    lcd.setCursor(5,1);
    lcd.print(e_off_hour, DEC);
    lcd.print(":00");
    delay(2000);
    lcd.clear();
    keypress4=0;
  }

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

void displayTemp(float temp)
{
    Serial.print("Temperature:");
    Serial.println(temp);
    lcd.setCursor(0,1);
    lcd.print("Temp:");
    lcd.print(temp);
    lcd.print(" C");
}