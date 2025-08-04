// Date and time functions using a DS3231 RTC connected via I2C and Wire lib
//#define BLYNK_TEMPLATE_ID "TMPL3H58UJUUJ"
//#define BLYNK_TEMPLATE_NAME "real time without rtc"
#define EEPROM_SIZE 15
#define RNOMINAL 100.0
#define RREF 430
#include <Arduino.h>
#include <String.h>
#include <FirebaseESP32.h>
#include <WiFi.h>
#include <Adafruit_MAX31865.h>    //For PT100 Sensor and MAX31865 Module
#include <EEPROM.h>               //To enable comunication with EEPROM
#include <Wire.h>                 //For communication with I2C Devices
#include <RTClib.h>               //To enable comunication with RTC
#include <LiquidCrystal_I2C.h>    //To control LCD(I2C) screen
#include <WiFiClient.h>
//#include <BlynkSimpleEsp32.h>
#include <TimeLib.h>
//#include <WidgetRTC.h>

// Provide the token generation process info.
#include <addons/TokenHelper.h>

// Provide the RTDB payload printing info and other helper functions.
#include <addons/RTDBHelper.h>

/* 1. Define the WiFi credentials */
#define WIFI_SSID "T_2GHz"
#define WIFI_PASSWORD "snet12345"
/* 2. Define the Web API Key */
#define API_KEY "AIzaSyBiDZGXPrdHT97K7Wn-PKWQtmjfuj65SMg"    //GJeUhqKZx4RMjm9j0LiTfugrN3dypolRQEerRXJC 

/* 3. Define the RTDB URL */ 
#define DATABASE_URL "https://water-heater-system-default-rtdb.firebaseio.com" // https://fir-esp32-65586-default-rtdb.firebaseio.com/  

/* 4. Define the User Email and Password that is already registered or added in your project's Authentication */
#define USER_EMAIL "pqr123@gmail.com"
#define USER_PASSWORD "xyz@123"

// Define Firebase Data object
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void displayTime(void);   //To display current time using RTC
void displayTemp(void);   //To display current temperature using PT-100
void SetTime(void);       //To set On/Off times for morning and evening in Timer Mode
void SetTemp1(void);      //To set temperature in Timer Mode
void man_mode(void);      //Function for Timer Mode
void Output(void);        //Function for output in Timer Mode
void per_mode(void);      //Function for Permanent Hot Mode
void SetTemp2(void);      //To set temperature in Permanent Hot Mode
void TempControl(void);   //Function for output in Permanent Hot Mode
void auto_mode(void);      //Function for Auto Mode
void auto_output_timer(void);
void auto_output_permamode(void);
void getWifi(void);
void setWifi(String,String);
void Dis_Inter(void);     //Function to disable interrupts obtained by pressing push-buttons

//DateTime now;
RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
Adafruit_MAX31865 thermo = Adafruit_MAX31865(14,32,35,19);  //CS,SDI,SDO,CLK Pins

//char auth[] = "ZhfCEg-3aNfNUfNjVSWvCZGRoXTUlg36";
//char ssid[] = "Tilk-2GHz";//Enter your WIFI name
//char pass[] = "snet12345";//Enter your WIFI password

unsigned long sendDataPrevMillis = 0;

String name = "", password = "", name1 = "", password1 = "";
bool signupOK;
int monh, moffh, tset;
int extra3=0,extra4=0;
int ptm_data;
int flag=1;
String uid = "soS0b14mX7fnUhVHEeWEbVJyuSB3";    //UID of the node in Firebase where we can see the device's data

volatile bool buttonPressed1 = false;  // Flag to indicate if Set Time button is pressed
volatile bool buttonPressed2 = false;  // Flag to indicate if MT On button was pressed
volatile bool buttonPressed3 = false;  // Flag to indicate if MT Off button was pressed
volatile bool buttonPressed4 = false;  // Flag to indicate if ET On button was pressed
volatile bool buttonPressed5 = false;  // Flag to indicate if ET Off button was pressed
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

lcd.clear();
   lcd.setCursor(2,0);
   lcd.print("Sun Free Heat  ");
   lcd.setCursor(4,1);
   lcd.print("Industries   ");
   delay(3000);
lcd.clear();
   lcd.setCursor(3,0);
   lcd.print("V.U.Nagar,   ");
   lcd.setCursor(0,1);
   lcd.print("Gujarat, India  ");
   delay(3000);
lcd.clear();

  EEPROM.begin(EEPROM_SIZE);
  thermo.begin(MAX31865_3WIRE);   //MAX31865 Module with Temperature Sensor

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

  /*pinMode(27,INPUT_PULLUP);   Enter Button (Permanent Hot Mode button)  ***This was a push button which is now replaced with a toggle switch
  attachInterrupt(digitalPinToInterrupt(27), handleButtonPress7, RISING); //When interrupt is detected at particular pin,handleButtonPress_i function is called*/

  pinMode(A0,INPUT);    //Potentiometer Input-GPIO36 Pin
  pinMode(4,OUTPUT);    //LED Pin for indicating output 
  pinMode(15,OUTPUT);   //Relay Output to Gas Burner of Water Heater System
  pinMode(18,INPUT);    //Switch for toggling between Timer and Auto Mode (Switch Press:Low Signal, Switch Open:High Signal)
  pinMode(27,INPUT);    //Switch for toggling between Timer and Auto Mode (Switch Press:Low Signal, Switch Open:High Signal)

WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
 while (WiFi.status() != WL_CONNECTED) //&& flag==1)
  {
    Serial.print(".");
    delay(1000);
   // if(WiFi.status() != WL_CONNECTED){
     // flag=0;
   // }
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();
  /* Assign the api key (required) */
  config.api_key = API_KEY;

  /* Assign the user sign in credentials */
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  /* Assign the RTDB URL (required) */
  config.database_url = DATABASE_URL;
   
/* Assign the callback function for the long running token generation task */
  config.token_status_callback = tokenStatusCallback; // see addons/TokenHelper.h

  //Comment or pass false value when WiFi reconnection will control by your code or third party library
  Firebase.reconnectNetwork(true);

  Firebase.begin(&config, &auth);     //  Firebase.begin(DATABASE_URL, API_KEY);

  Firebase.setDoubleDigits(5);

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

if(digitalRead(18) == HIGH && digitalRead(27) == HIGH)    //Both switches open
 {
        lcd.clear();
        Serial.println("Timer Mode switch pulse received! Running inside...");
        lcd.setCursor(3,0);
        lcd.println("Timer Mode    ");
        lcd.setCursor(5,1);
        lcd.println("Started     ");   
        delay(3000);     
        lcd.clear();

   man_mode();
 }

 else if(digitalRead(18) == LOW && digitalRead(27) == HIGH)    //Switch-1 close, Switch-27 open
 {
        lcd.clear();
        Serial.println("Auto Mode switch pulse received! Running inside...");
        lcd.setCursor(4,0);
        lcd.println("Auto Mode   ");
        lcd.setCursor(5,1);
        lcd.println("Started    ");   
        delay(3000);     
        lcd.clear();

   auto_mode();
 }

 else if(digitalRead(18) == HIGH && digitalRead(27) == LOW)    //Switch-1 open, Switch-27 close
 {
        lcd.clear();
        Serial.println("Permanent Hot Mode switch pulse received! Running inside...");
        lcd.setCursor(0,0);
        lcd.println("Permanent Hot    ");
        lcd.setCursor(0,1);
        lcd.println("Mode Started    ");   
        delay(3000);     
        lcd.clear();

   per_mode();
 }
 
 else if(digitalRead(18) == LOW && digitalRead(27) == LOW)    //Both switches close
 {
        lcd.clear(); 
        Serial.println("Permanent Hot Mode button pulse received! Running inside...");
        lcd.setCursor(0,0);
        lcd.println("Permanent Hot    ");
        lcd.setCursor(0,1);
        lcd.println("Mode Started    ");   
        delay(3000);     
        lcd.clear();

   per_mode();
 }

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
       /* void handleButtonPress7() {
          buttonPressed7 = true;
        }*/

void man_mode()
{
  int keypress4=0;

    //buttonPressed7=false;
    keypress4++;

  while(keypress4==1)
    {
    DateTime now = rtc.now();
    displayTime(now);

    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    displayTemp(temp);

  delay(1000);

  if(buttonPressed1){  //Set Time button Pressed
    Serial.println("Set Time Button pulse received! Running function...");
    delay(2000); //After pressing SetTime button, wait 2sec for any On/Off Button to be pressed
    SetTime();
    buttonPressed1=false;
  }

  if(buttonPressed6){  //Set Temp button Pressed
    Serial.println("Set Temp Button pulse received! Running function...");
    buttonPressed6=false;    
    SetTemp1();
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

  if(digitalRead(27) == LOW || digitalRead(18) == LOW)     //Switch-27 close or Switch-1 close for going out of the timer mode
        {
        lcd.clear();
        Serial.println("button pressed for going out of above loop");
        Serial.println("keypressed number");
        Serial.println(keypress4);
        lcd.setCursor(2,0);
        lcd.println("Timer Mode    ");
        lcd.setCursor(4,1);
        lcd.println("Finished    ");   
        delay(3000);     
        lcd.clear();
    //  buttonPressed7=false;
        keypress4++;
        break;
        }
    }
    Serial.println("keypressed");
    Serial.println(keypress4);
    Serial.println("Out of the Timer Mode");
    keypress4=0;
  delay(1000);

 /*   if(buttonPressed7)    //Button used previously for selecting Permanent Hot Mode  
  {
    buttonPressed7=false;
    per_mode();
  }*/
}

void Output()
{
  DateTime now = rtc.now();
  float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    digitalWrite(4,LOW);    //If circuit cuts-off by time and not temp, then Output is LOW, otherwise after time limits,Output remain HIGH
    digitalWrite(15,LOW);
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
    //Serial.print(var1);
        Serial.print("Tilak1: ");
        Serial.println(info1);
        Serial.println(info2);
        //Serial.println(info2);
        //Serial.println(now.second());
        Serial.println(temp);
        Serial.print("Temp set to:");
      Serial.println(tinfo);
        delay(1000);

    digitalWrite(4,HIGH);
    digitalWrite(15,HIGH);
    displayTime(now);
    displayTemp(temp);
    var1=now.hour();
    if(temp>=tinfo)
    {
      Serial.print("Entered and Gone");
      digitalWrite(4,LOW);
      digitalWrite(15,LOW);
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
        Serial.print("Tilak2: ");
        Serial.println(info3);
        Serial.println(info4);
        Serial.println(now.second());
        Serial.println(temp);
        Serial.print("Temp set to:");
      Serial.println(tinfo);
        delay(1000);

    digitalWrite(4,HIGH);
    digitalWrite(15,HIGH);
    displayTime(now);
    displayTemp(temp);
    var1=now.hour();
    if(temp>=tinfo)
    {
      Serial.print("Entered and Gone");
      digitalWrite(4,LOW);
      digitalWrite(15,LOW);
      var1++;
      extra2=1;
      Serial.print(var1);
    }
  }
}

void per_mode()
{
  //EEPROM.write(5, 37);   
   /*This was the tempset initially. When user comes into permanent hot mode, at that time he has to set the temperature. If he sets 70 degree, then at that temp, the gas flame will stop and he can again set the temp until the water temp falls to 65 degree, as after that the flame starts again to reach 70 degree
                          I am writing tempset as 10 degree as If current temperature(of water) is greater than or equal to 6 degree, then every time the user will have to set the temperature.This is an additional functionality of setting temp every time when he comes to permanent hot mode.
                          I commented it bcoz if light goes off and when it comes, at that time the default tempset would be 10 degree, and user can't set at that time*/
  int keypress3=0;

    //buttonPressed7=false;
    keypress3++;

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
  if(digitalRead(27) == HIGH)     //Switch-27 open for going out of the permanent hot mode
        {
        lcd.clear();
        Serial.println("button pressed for going out of above loop");
        Serial.println("keypressed number");
        Serial.println(keypress3);
        lcd.setCursor(0,0);
        lcd.println("Permanent Hot    ");
        lcd.setCursor(0,1);
        lcd.println("Mode Finished    ");   
        delay(2000);     
        lcd.clear();
    //  buttonPressed7=false;
        keypress3++;
        break;
        }
    }
    Serial.println("keypressed");
    Serial.println(keypress3);
    Serial.println("Out of the permanent hot mode");
    keypress3=0;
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

void SetTemp1()       //Function for setting the temperature in Timer Mode  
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

void auto_mode()
{
  DateTime now = rtc.now();
  float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)  

  displayTime(now);
  displayTemp(temp);

if(Firebase.ready()){
  //sendDataPrevMillis = millis();
  getWifi();

if(Firebase.RTDB.setFloat(&fbdo, "/users/"+uid+"/real_temp", temp)){
        Serial.println();
        Serial.println(temp);
        Serial.println("Successfully saved to: " + fbdo.dataPath());
        Serial.println("Data Type: " + fbdo.dataType());
        delay(100);
}
   else{
            Firebase.reconnectWiFi(true);
      Serial.println("Failed for real temp" + fbdo.errorReason());
    }  
    
String dateString = String(now.year()) + "-" + String(now.month()) + "-" + String(now.day());
String timeString = String(now.hour()) + ":" + String(now.minute()) + ":" + String(now.second());

String dateTimeString = dateString + " " + timeString;

if(Firebase.RTDB.setString(&fbdo, "/users/"+uid+"/last_update", dateTimeString.c_str())){
        Serial.println();
        Serial.println("Successfully saved to: " + fbdo.dataPath());
        Serial.println("Data Type: " + fbdo.dataType());
        delay(100);
}
   else{
            Firebase.reconnectWiFi(true);
      Serial.println("Failed for real time and date" + fbdo.errorReason());
    }  
  /*if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/m_on_hour")){
      monh = fbdo.intData();
            Serial.println(monh);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + monh + " (" + fbdo.dataType() + ") ");
}
else{
          Firebase.reconnectWiFi(true);
          //Serial.println(&fbdo);
      Serial.println("Failed for m_on_hour" + fbdo.errorReason());
    }

  if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/m_off_hour")){
      moffh = fbdo.intData();
            Serial.println(moffh);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + moffh + " (" + fbdo.dataType() + ") ");
  }
else{
          Firebase.reconnectWiFi(true);
      Serial.println("Failed for m_off_hour" + fbdo.errorReason());
    }*/

  /*if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/t_set")){
      tset = fbdo.intData();
            Serial.println(tset);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + tset + " (" + fbdo.dataType() + ") ");
  }
else{
          Firebase.reconnectWiFi(true);
      Serial.println("Failed for temp set" + fbdo.errorReason());
            //Firebase.begin(&config, &auth);
    }*/
  
}
Serial.println(now.minute());
    if(now.hour()>=moffh){
    extra3=0;
    }
    //if(now.hour()>=info4){
    //extra4=0;
    //}

    if(extra3==0){
      Serial.print("Into Tilak");
    auto_output_timer();
    }

    //Serial.println("Tilak");
 /* if (Firebase.ready() && (millis() - sendDataPrevMillis>3000 || sendDataPrevMillis==0)) 
  {
    Serial.println("Hello");
    sendDataPrevMillis = millis();
    ptm_data = analogRead(PTM);
    //Firebase.setInt(fbdo, main, 5);
    if(Firebase.RTDB.setInt(&fbdo, "Sensor/Potentiometer", ptm_data))      OR    Firebase.RTDB.setInt(&fbdo, "Sensor/Potentiometer", ptm_data); i.e don't write if
    {
        Serial.println();
        Serial.println(ptm_data);
        Serial.println("Successfully saved to: " + fbdo.dataPath());
        Serial.println("Data Type: " + fbdo.dataType());
    }
    else{
      Serial.println("Failed" + fbdo.errorReason());
    }  
  }*/

}

void auto_output_timer()
{
if(Firebase.ready()){

  if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/m_on_hour")){
      monh = fbdo.intData();
            Serial.println(monh);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + monh + " (" + fbdo.dataType() + ") ");
      delay(100);
}
else{
          Firebase.reconnectWiFi(true);
          //Serial.println(&fbdo);
      Serial.println("Failed for m_on_hour" + fbdo.errorReason());
    }

  if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/m_off_hour")){
      moffh = fbdo.intData();
            Serial.println(moffh);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + moffh + " (" + fbdo.dataType() + ") ");
      delay(100);
  }
else{
          Firebase.reconnectWiFi(true);
      Serial.println("Failed for m_off_hour" + fbdo.errorReason());
    }

  if(Firebase.RTDB.getInt(&fbdo, "/users/"+uid+"/t_set")){
      tset = fbdo.intData();
            Serial.println(tset);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + tset + " (" + fbdo.dataType() + ") ");
  }
else{
          Firebase.reconnectWiFi(true);
      Serial.println("Failed for temp set" + fbdo.errorReason());
            //Firebase.begin(&config, &auth);
    }
}
  DateTime now = rtc.now();
  float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)

  int var3=now.hour();
  Serial.println(var3);
 //int var3=0;
  while(var3==monh && var3<moffh && extra3==0)    //First 2 coditions for output during time limits, last condition to not run the loop once it is terminated by temp. limit
  {
    //break;
      Serial.println(var3);
  Serial.println(monh);
  Serial.println(moffh);

    DateTime now = rtc.now();
    float temp = thermo.temperature(RNOMINAL,RREF);  //public: float temperature(float RTDnominal, float refResistor)
    //Serial.print(var3);
        Serial.print("Tilak: ");
        Serial.println(moffh);
        //Serial.println(info2);
        //Serial.println(now.second());
        Serial.println(temp);
        Serial.print("Temp set to:");
      Serial.println(tset);
        delay(1000);

    digitalWrite(4,HIGH);
    digitalWrite(15,HIGH);
    displayTime(now);
    displayTemp(temp);
    var3=now.hour();
    Serial.println("now var3 is: ");
    Serial.println(var3);
    if(temp>=tset)
    {
      Serial.print("Entered and Gone");
      digitalWrite(4,LOW);
      digitalWrite(15,LOW);
      var3++;
      extra3=1;
      Serial.print(var3);
    }
  }

}

void getWifi()
{
  if(Firebase.RTDB.getString(&fbdo, "/users/"+uid+"/wifi_name")){
      name1 = fbdo.stringData();
            Serial.println(name);
      Serial.println(name1);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + name1 + " (" + fbdo.dataType() + ") ");
      delay(100);
  }
  else{
      Serial.println("Failed for wifi" + fbdo.errorReason());
    }

  if(Firebase.RTDB.getString(&fbdo, "/users/"+uid+"/wifi_password")){
      password1 = fbdo.stringData();
            Serial.println(password);
      Serial.println(password1);
      Serial.println("Successful fetch from " + fbdo.dataPath() + ": " + password1 + " (" + fbdo.dataType() + ") ");
}
else{
      Serial.println("Failed for password" + fbdo.errorReason());
    }

    if(name1 !=name && password1 != password){
    setWifi(name1,password1);
  }

}

void setWifi(String name1, String password1)
{
  name=name1;
  password=password1;
  WiFi.disconnect(true);
  delay(2000);
  Serial.println("Tilak Wifi Credentials Reset");
  WiFi.begin(name,password);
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

void Dis_Inter()    //Function to disable interrupts obtained by pressing push-buttons
{
        buttonPressed1=false;
        buttonPressed2=false;
        buttonPressed3=false;
        buttonPressed4=false;
        buttonPressed5=false;
        buttonPressed6=false;
}