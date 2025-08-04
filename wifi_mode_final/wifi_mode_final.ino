#include <Arduino.h>
//#if defined(ESP32)
#include <FirebaseESP32.h>
#include <WiFi.h>
//#include <Firebase_ESP_Client.h>

//#elif defined(ESP8266)
//#include <ESP8266WiFi.h>
//#include <FirebaseESP8266.h>
//#elif defined(ARDUINO_RASPBERRY_PI_PICO_W)
//#include <WiFi.h>
//#include <FirebaseESP8266.h>
//#endif
#include <Adafruit_MAX31865.h>    //For PT100 Sensor and MAX31865 Module
#include <EEPROM.h>               //To enable comunication with EEPROM
#include <Wire.h>                 //For communication with I2C Devices
#include <RTClib.h>               //To enable comunication with RTC
#include <LiquidCrystal_I2C.h>    //To control LCD(I2C) screen
#include <WiFiClient.h>
#include <TimeLib.h>
//#include <WidgetRTC.h>
// Provide the token generation process info.
#include <addons/TokenHelper.h>

// Provide the RTDB payload printing info and other helper functions.
#include <addons/RTDBHelper.h>

/* 1. Define the WiFi credentials */
#define WIFI_SSID "Tilk-2GHz"
#define WIFI_PASSWORD "snet12345"
//#define BLYNK_TEMPLATE_ID "TMPL3H58UJUUJ"
//#define BLYNK_TEMPLATE_NAME "real time without rtc"

// For the following credentials, see examples/Authentications/SignInAsUser/EmailPassword/EmailPassword.ino

/* 2. Define the Web API Key */
#define API_KEY "AIzaSyBiDZGXPrdHT97K7Wn-PKWQtmjfuj65SMg"    //GJeUhqKZx4RMjm9j0LiTfugrN3dypolRQEerRXJC 

/* 3. Define the RTDB URL */ 
#define DATABASE_URL "https://water-heater-system-default-rtdb.firebaseio.com" // https://fir-esp32-65586-default-rtdb.firebaseio.com/  <databaseName>.firebaseio.com or <databaseName>.<region>.firebasedatabase.app

/* 4. Define the User Email and Password that is already registered or added in your project's Authentication */
#define USER_EMAIL "pqr123@gmail.com"
#define USER_PASSWORD "xyz@123"

// Define Firebase Data object
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

#define LEDPIN 4
#define PTM A0
#define EEPROM_SIZE 15
#define RNOMINAL 100.0
#define RREF 430

RTC_DS3231 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display
Adafruit_MAX31865 thermo = Adafruit_MAX31865(14,32,35,19);  //CS,SDI,SDO,CLK Pins

void getWifi(void);
void setWifi(String,String);
void displayTime(void); 
void displayTemp(void);
void Output(void);

unsigned long sendDataPrevMillis = 0;

String name = "", password = "", name1 = "", password1 = "";
bool signupOK;
int monh, moffh, tset;
int extra3=0,extra4=0;
int ptm_data;
int flag=1;

String uid = "soS0b14mX7fnUhVHEeWEbVJyuSB3";
//Serial.println("Tilak Shrey");

void setup()
{
  lcd.init();
  lcd.backlight();
  pinMode(PTM,INPUT);
  pinMode(LEDPIN,OUTPUT);
Serial.begin(9600);
  thermo.begin(MAX31865_3WIRE);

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
  //Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);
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

void loop()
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
}
   else{
            Firebase.reconnectWiFi(true);
      Serial.println("Failed for real temp" + fbdo.errorReason());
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
    /*if(now.hour()>=moffh){
    extra3=0;
    }
    //if(now.hour()>=info4){
    //extra4=0;
    //}

    if(extra3==0){
      Serial.print("Into Tilak");
    Output();
    }*/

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

void Output()
{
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
