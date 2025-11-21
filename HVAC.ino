#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_MLX90614.h>
#include <DHT.h>
#include <WiFi.h>
#include <ThingSpeak.h>

// WiFi settings
const char* ssid = "digital1";
const char* password = "123456789";

// ThingSpeak settings
unsigned long channelID = 2924115;
const char* apiKey = "990OJU634SKZURNX";

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// IR Sensor
#define IR_PIN 15
#define IR_PIN_exit 27

// DHT11 setup
#define DHTPIN 23
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// MLX90614 setup
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

// Heater and Cooler Pins
#define HEATER_PIN 33
#define HEATER_PIN2 25
#define COOLER_PIN 32

// WiFi and ThingSpeak
WiFiClient client;

float roomTemp;
int i=0;
int count=0;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("HVAC Management");
  lcd.setCursor(0, 1);
  lcd.print("System Starting");
  delay(2000);
  lcd.clear();

  pinMode(IR_PIN, INPUT);
  pinMode(IR_PIN_exit, INPUT);
  pinMode(HEATER_PIN, OUTPUT);
  pinMode(HEATER_PIN2, OUTPUT);
  pinMode(COOLER_PIN, OUTPUT);

  dht.begin();
  mlx.begin();

  // Connect WiFi
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 20) {
    delay(500);
    Serial.print(".");
    attempt++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WiFi Connected");
  } else {
    lcd.print("WiFi Failed");
  }
  delay(2000);
  lcd.clear();

  ThingSpeak.begin(client);
}

void loop() {
  int irDetected = digitalRead(IR_PIN);
  int exitirDetected = digitalRead(IR_PIN_exit);
  roomTemp = dht.readTemperature();

  if (irDetected == LOW)
  {
    count++;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Measuring");
    lcd.setCursor(0, 1);
    lcd.print("Temp...");
    delay(1000);
    float personTemp = mlx.readObjectTempC();
    roomTemp = dht.readTemperature();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SENDING DATA ");
    lcd.setCursor(0, 1);
    lcd.print("TO THINGSPEAK");
    delay(1000);

    ThingSpeak.setField(1, roomTemp);
    ThingSpeak.setField(2, personTemp);
    int x = ThingSpeak.writeFields(channelID, apiKey);
    Serial.print("ThingSpeak Update Code: ");
    Serial.println(x);
    delay(3000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Receiving data");
    lcd.setCursor(0, 1);
    lcd.print("from model...");
    delay(1000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Room: ");
    lcd.print(roomTemp);
    lcd.print("C");
    lcd.setCursor(0, 1);
    lcd.print("Person: ");
    lcd.print(personTemp);
    lcd.print("C");
    delay(2000);

    if (personTemp > roomTemp) {
      digitalWrite(COOLER_PIN, LOW);
      digitalWrite(HEATER_PIN, HIGH);
      digitalWrite(HEATER_PIN2, HIGH);
      lcd.init(); // Reset LCD
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("Heating Room...");
      delay(2000);
    } else if (personTemp < roomTemp) {
      digitalWrite(COOLER_PIN, HIGH);
      digitalWrite(HEATER_PIN, LOW);
      digitalWrite(HEATER_PIN2, LOW);
      lcd.init(); // Reset LCD
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("Cooling Room...");
      delay(2000);
    } else {
      digitalWrite(COOLER_PIN, LOW);
      digitalWrite(HEATER_PIN, LOW);
      digitalWrite(HEATER_PIN2, LOW);
      lcd.init(); // Reset LCD
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("Temp Stable");
      delay(2000);
    }
    for(i=0;i<10;i++)
    {
    roomTemp = dht.readTemperature();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Room: ");
    lcd.print(roomTemp);
    lcd.print("C");
    lcd.setCursor(0, 1);
    lcd.print("Person: ");
    lcd.print(personTemp);
    lcd.print("C");
    delay(1000);
    }
  } 
  else 
  {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Waiting for entry");
    lcd.setCursor(0, 1);
    lcd.print("RTemp: ");
    lcd.print(int(roomTemp));
    lcd.print("C");
    lcd.print(" C: ");
    lcd.print(count);
    lcd.print("C");
    delay(1000);
  }

  if(count>1)
  {
  if (roomTemp > 31.0) 
  {
    digitalWrite(COOLER_PIN, HIGH);
    digitalWrite(HEATER_PIN, LOW);
    digitalWrite(HEATER_PIN2, LOW);
    lcd.init(); // Reset LCD
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Cooling Room...");
    delay(1000);
  } 
  else if (roomTemp < 26.0) 
  {
    digitalWrite(HEATER_PIN, HIGH);
    digitalWrite(HEATER_PIN2, HIGH);
    digitalWrite(COOLER_PIN, LOW);
    lcd.init(); // Reset LCD
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Heating Room...");
    delay(1000);
  } 
  else
  {
    digitalWrite(HEATER_PIN, LOW);
    digitalWrite(HEATER_PIN2, LOW);
    digitalWrite(COOLER_PIN, LOW);
    lcd.init(); // Reset LCD
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Temp Stable");
    delay(1000);
  }
  }
  else
  {
   lcd.clear();
   lcd.setCursor(0, 0);
   lcd.print("PERSON COUNT");
   lcd.setCursor(0, 1);
   lcd.print("ZERO");
   delay(1000); 
  }

  if(exitirDetected == LOW)
  {
   count--;
   delay(1000); 
  }

  delay(2000);
}
