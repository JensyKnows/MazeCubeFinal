
//the code to get the mac address --> then we can connect peer to peer -- ESP-NOW
#include <ESP8266WiFi.h>

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);

  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
}

//print address every 2 seconds
void loop() {
  Serial.println(WiFi.macAddress());
  delay(2000);
}
