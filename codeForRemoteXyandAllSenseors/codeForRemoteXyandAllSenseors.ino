#include <NewPing.h>
#include <DHT.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

//////////////////////////////////////////////
//        RemoteXY include library          //
//////////////////////////////////////////////

#define REMOTEXY_MODE__WIFI
#define REMOTEXY_WIFI_SSID "elsayed"
#define REMOTEXY_WIFI_PASSWORD "123456789"
#define REMOTEXY_SERVER_PORT 6377

#include <RemoteXY.h>

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t RemoteXY_CONF[] =   // 134 bytes
  { 255,0,0,11,0,127,0,19,0,0,0,0,28,1,126,200,1,1,5,0,
  130,4,62,118,76,26,30,71,10,68,104,104,56,4,27,24,75,0,0,0,
  0,0,0,200,66,0,0,160,65,0,0,32,65,0,0,160,64,24,0,135,
  0,0,0,0,0,0,32,66,94,0,0,32,66,0,0,130,66,38,0,0,
  130,66,0,0,180,66,1,0,0,180,66,0,0,200,66,65,88,18,22,22,
  120,67,20,20,50,18,76,2,26,2,129,23,163,79,10,64,16,68,101,115,
  105,103,110,32,98,121,32,84,101,97,109,32,51,0 };
  
struct {
  float instrument_1; 
  uint8_t led_1_r; 
  uint8_t led_1_g; 
  uint8_t led_1_b; 
  float text_1;
  uint8_t connect_flag;
} RemoteXY;   
#pragma pack(pop)

//////////////////////////////////////////////
//           END RemoteXY include           //
//////////////////////////////////////////////

// ================== Pins ==================
#define TRIG_PIN D5       
#define ECHO_PIN D6       
#define MAX_DISTANCE 300  

#define DHTPIN D4         
#define DHTTYPE DHT11     

#define MQ2_PIN A0        

NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);
DHT dht(DHTPIN, DHTTYPE);

// ================== WiFi + Raspberry Pi ==================
const char* serverName = "http://192.168.137.235:5000/bin"; // عدل الـ IP بتاع الراسبيري
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 10000; // كل 10 ثواني

// ================== Setup ==================
void setup() {
  Serial.begin(115200);
  dht.begin();

  // اتصال بالواي فاي
  WiFi.begin(REMOTEXY_WIFI_SSID, REMOTEXY_WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  // بدء RemoteXY بعد الاتصال
  RemoteXY_Init();
  Serial.println("System Initialized...");
}

// ================== Loop ==================
void loop() {
  RemoteXY_Handler();

  // قراءة الحساسات
  unsigned int distance = sonar.ping_cm();
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int gasValue = analogRead(MQ2_PIN);

  int binStatus = (distance > 0 && distance < 10) ? 1 : 0;

  // عرض على Serial
  Serial.println("===== Sensor Data =====");
  Serial.print("Distance: "); Serial.print(distance); Serial.println(" cm");
  Serial.print("Bin Status: "); Serial.println(binStatus);
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 Error reading data!");
  } else {
    Serial.print("Temperature: "); Serial.print(temperature); Serial.println(" °C");
    Serial.print("Humidity: "); Serial.print(humidity); Serial.println(" %");
  }
  Serial.print("Gas Value: "); Serial.println(gasValue);
  Serial.println("=======================");

  // تحديث RemoteXY
  RemoteXY.text_1 = distance;
  RemoteXY.instrument_1 = gasValue / 10.0;
  if(binStatus == 1){RemoteXY.led_1_r=255; RemoteXY.led_1_g=0;}
  else{RemoteXY.led_1_r=0; RemoteXY.led_1_g=255;}

  // إرسال للـ Raspberry Pi كل sendInterval
  if(WiFi.status() == WL_CONNECTED && millis() - lastSendTime > sendInterval){
    lastSendTime = millis();
    WiFiClient client;
    HTTPClient http;
    if(http.begin(client, serverName)){
      http.addHeader("Content-Type", "application/x-www-form-urlencoded");
      String postData = "status=" + String(binStatus);
      int code = http.POST(postData);
      Serial.println("HTTP response: " + String(code));
      http.end();
    }
  }

  RemoteXY_delay(200); // loop سريع بدون WDT reset
}
