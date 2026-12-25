/* ESP32 Smart Home Main Controller Firmware.
 * Wi-Fi/HTTP, Bluetooth Classic, ESP-NOW broadcast forwarding, sensors and safety controls.
 * Configure Wi-Fi credentials locally before flashing. Never commit real secrets.
 */
#include <WiFi.h>
#include <WebServer.h>
#include "BluetoothSerial.h"
#include <esp_now.h>
#include <ESP32Servo.h>
#include <DHT.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define MQ2_PIN 35
#define FLAME_PIN 34
#define TOUCH_PIN 23
#define DHT_PIN 4
#define DHTTYPE DHT11
#define LIGHT1_PIN 16
#define LIGHT2_PIN 17
#define FAN_PIN 18
#define RELAY_EXHAUST 19
#define SERVO_PIN 21
#define BUZZER_PIN 22

BluetoothSerial SerialBT;
WebServer server(8080);
DHT dht(DHT_PIN, DHTTYPE);
Servo gasServo;
bool l1=false, l2=false, fan=false, gasRegulatorShut=false;
uint8_t secondaryBroadcastAddress[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
void sendToSecondary(const String &command) {
  if (esp_now_is_peer_exist(secondaryBroadcastAddress)) {
    esp_now_send(secondaryBroadcastAddress, (const uint8_t*)command.c_str(), command.length() + 1);
  }
}
unsigned long lastWifiCheck=0;
const unsigned long wifiCheckInterval=5000;

void handleCommand(String cmd) {
  cmd.trim(); cmd.toUpperCase();
  if (cmd=="1" || cmd.startsWith("1")) l1=true;
  else if (cmd=="2" || cmd.startsWith("2")) l2=true;
  else if (cmd=="3" || cmd.startsWith("3")) fan=true;
  else if (cmd=="0" || cmd.startsWith("0")) { l1=false; l2=false; fan=false; }
  else if (cmd=="L1_ON") l1=true;
  else if (cmd=="L1_OFF") l1=false;
  else if (cmd=="L2_ON") l2=true;
  else if (cmd=="L2_OFF") l2=false;
  else if (cmd=="FAN_ON") fan=true;
  else if (cmd=="FAN_OFF") fan=false;
  else if (cmd=="EXHAUST_ON") digitalWrite(RELAY_EXHAUST,LOW);
  else if (cmd=="EXHAUST_OFF") digitalWrite(RELAY_EXHAUST,HIGH);
  else if (cmd=="GAS_REG_OPEN") { gasRegulatorShut=false; gasServo.write(0); }
  else if (cmd=="GAS_REG_CLOSE") { gasRegulatorShut=true; gasServo.write(150); }
  else if (cmd=="ALL_OFF") { l1=false; l2=false; fan=false; }
  else if (cmd=="ALL_ON") { l1=true; l2=true; fan=true; }
  sendToSecondary(cmd);
}

String buildTelemetryString() {
  bool gasDetected=digitalRead(MQ2_PIN)==LOW;
  bool flameDetected=digitalRead(FLAME_PIN)==LOW;
  float temp=dht.readTemperature(), hum=dht.readHumidity();
  return "TEMP:"+String(isnan(temp)?26.5:temp,1)+
    "|HUM:"+String(isnan(hum)?58.0:hum,1)+
    "|MQ2:"+String(gasDetected?850:120)+
    "|GAS:"+String(gasDetected?1:0)+
    "|FLAME:"+String(flameDetected?1:0)+
    "|L1:"+String(l1?1:0)+"|L2:"+String(l2?1:0)+
    "|FAN:"+String(fan?1:0)+"|EXH:"+String(gasDetected?1:0)+
    "|REG:"+String(gasRegulatorShut?0:1)+
    "|BUZZ:"+String((gasDetected||flameDetected)?1:0);
}

void setup() {
  Serial.begin(115200);
  pinMode(MQ2_PIN,INPUT); pinMode(FLAME_PIN,INPUT); pinMode(TOUCH_PIN,INPUT);
  pinMode(LIGHT1_PIN,OUTPUT); pinMode(LIGHT2_PIN,OUTPUT); pinMode(FAN_PIN,OUTPUT);
  pinMode(RELAY_EXHAUST,OUTPUT); pinMode(BUZZER_PIN,OUTPUT);
  digitalWrite(RELAY_EXHAUST,HIGH);
  digitalWrite(LIGHT1_PIN,HIGH); digitalWrite(LIGHT2_PIN,HIGH); digitalWrite(FAN_PIN,HIGH);
  gasServo.attach(SERVO_PIN); gasServo.write(0); dht.begin();

  WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.begin(ssid,password);
  Serial.print("Connecting to Wi-Fi");
  for(int i=0;i<20 && WiFi.status()!=WL_CONNECTED;i++){delay(500);Serial.print(".");}
  if(WiFi.status()==WL_CONNECTED) {
    Serial.println("\nWi-Fi connected"); Serial.print("IP: "); Serial.println(WiFi.localIP());
    Serial.print("Wi-Fi STA MAC: "); Serial.println(WiFi.macAddress());
    Serial.print("Wi-Fi channel: "); Serial.println(WiFi.channel());
  } else Serial.println("\nWi-Fi not connected; will retry.");

  SerialBT.begin("Smart Home");
  if(esp_now_init()==ESP_OK) {
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, secondaryBroadcastAddress, 6);
    peerInfo.channel = 0; // Follow the Wi-Fi channel selected by the connected router.
    peerInfo.encrypt = false;
    if (esp_now_add_peer(&peerInfo) == ESP_OK) Serial.println("ESP-NOW broadcast sender ready");
    else Serial.println("ESP-NOW peer setup failed");
  } else Serial.println("ESP-NOW init failed");

  server.on("/cmd",[](){
    if(server.hasArg("val")){handleCommand(server.arg("val"));server.send(200,"text/plain","OK");}
    else server.send(400,"text/plain","Missing val param");
  });
  server.on("/status",[](){server.send(200,"text/plain",buildTelemetryString());});
  server.begin();
  Serial.println("Smart Home Main ESP32 ready");
}

void loop() {
  server.handleClient();
  if(millis()-lastWifiCheck>wifiCheckInterval) {
    if(WiFi.status()!=WL_CONNECTED){WiFi.disconnect();WiFi.reconnect();}
    lastWifiCheck=millis();
  }
  bool gasDetected=digitalRead(MQ2_PIN)==LOW;
  bool flameDetected=digitalRead(FLAME_PIN)==LOW;
  bool touchDetected=digitalRead(TOUCH_PIN)==HIGH;
  if(gasDetected){gasRegulatorShut=true;gasServo.write(150);digitalWrite(RELAY_EXHAUST,LOW);}
  else {
    digitalWrite(RELAY_EXHAUST,HIGH);
    if(touchDetected) gasRegulatorShut=false;
    gasServo.write(gasRegulatorShut?150:0);
  }
  digitalWrite(BUZZER_PIN,(gasDetected||flameDetected)?HIGH:LOW);
  digitalWrite(LIGHT1_PIN,l1?LOW:HIGH); digitalWrite(LIGHT2_PIN,l2?LOW:HIGH);
  digitalWrite(FAN_PIN,fan?LOW:HIGH);
  if(SerialBT.available()){String cmd=SerialBT.readStringUntil('\n');handleCommand(cmd);}
  SerialBT.println(buildTelemetryString());
  delay(400);
}
