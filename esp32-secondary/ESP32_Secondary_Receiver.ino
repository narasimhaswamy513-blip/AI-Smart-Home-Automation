/* ESP32 Secondary board - ESP-NOW command receiver.
 * Enter the FIRST ESP32's Wi-Fi STA MAC below (not Bluetooth MAC).
 * Both ESP32 boards must use the same Wi-Fi channel.
 */
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// USER CONFIGURATION: replace with the first ESP32's Wi-Fi STA MAC.
const uint8_t FIRST_ESP_MAC[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
const uint8_t ESPNOW_CHANNEL = 1; // Match the channel printed by the first ESP32.
#define LIGHT1 22
#define LIGHT2 23
#define FAN 21

void applyCommand(const char* cmd) {
  if(!strcmp(cmd,"1")||!strcmp(cmd,"L1_ON")) digitalWrite(LIGHT1,LOW);
  else if(!strcmp(cmd,"2")||!strcmp(cmd,"L2_ON")) digitalWrite(LIGHT2,LOW);
  else if(!strcmp(cmd,"3")||!strcmp(cmd,"FAN_ON")) digitalWrite(FAN,LOW);
  else if(!strcmp(cmd,"0")||!strcmp(cmd,"ALL_OFF")) {
    digitalWrite(LIGHT1,HIGH);digitalWrite(LIGHT2,HIGH);digitalWrite(FAN,HIGH);
  } else if(!strcmp(cmd,"L1_OFF")) digitalWrite(LIGHT1,HIGH);
  else if(!strcmp(cmd,"L2_OFF")) digitalWrite(LIGHT2,HIGH);
  else if(!strcmp(cmd,"FAN_OFF")) digitalWrite(FAN,HIGH);
  else if(!strcmp(cmd,"ALL_ON")) {
    digitalWrite(LIGHT1,LOW);digitalWrite(LIGHT2,LOW);digitalWrite(FAN,LOW);
  }
}

void onDataRecv(const esp_now_recv_info_t *info,const uint8_t *data,int len) {
  if(memcmp(info->src_addr,FIRST_ESP_MAC,6)!=0||len<=0)return;
  char cmd[33]={0};int n=len<32?len:32;memcpy(cmd,data,n);
  applyCommand(cmd);Serial.printf("Accepted command: %s\\n",cmd);
}

void setup() {
  Serial.begin(115200);
  pinMode(LIGHT1,OUTPUT);pinMode(LIGHT2,OUTPUT);pinMode(FAN,OUTPUT);
  digitalWrite(LIGHT1,HIGH);digitalWrite(LIGHT2,HIGH);digitalWrite(FAN,HIGH);
  WiFi.mode(WIFI_STA);WiFi.disconnect();
  esp_wifi_set_channel(ESPNOW_CHANNEL,WIFI_SECOND_CHAN_NONE);
  if(esp_now_init()!=ESP_OK){Serial.println("ESP-NOW init failed");return;}
  esp_now_register_recv_cb(onDataRecv);
  Serial.println("Secondary ESP32 ready.");
}
void loop() {}
