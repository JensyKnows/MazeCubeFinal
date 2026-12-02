
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Wire.h>

// MAC address of the OTHER ESP8266
// This version: ESP8266 2 sends to ESP8266 1
// --- 5C:CF:7F:E5:25:F9   ---- ESP1 address
//---- 0x5C, 0xCF, 0x7F, 0xE5, 0x25, 0xF9
//----- 10:52:1C:EA:5F:69 --- ESP2 address
//---  0x10, 0x52, 0x1C, 0xEA, 0x5F, 0x69


//address variable
uint8_t peerAddress[] = {
  0x5C, 0xCF, 0x7F, 0xE5, 0x25, 0xF9
};

#define ATMEGA_ADDRESS 10

//the data set we want to send including face, sPX, sPY, stage
typedef struct struct_message {
  byte face;
  byte sPX;
  byte sPY;
  byte stage;
} struct_message;

struct_message localData;
struct_message remoteData;

volatile bool newData = false;

unsigned long lastPoll = 0;

//figure out whether data was sent
void OnDataSent(uint8_t *mac, uint8_t status) {
  Serial.print("ESP-NOW send: ");
  Serial.println(status == 0 ? "Success" : "Failed");
}

// ESP-NOW receive callback -- including data size in bytes
void OnDataRecv(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (len != sizeof(remoteData)) {
    return;
  }

  memcpy(&remoteData, data, sizeof(remoteData));
  newData = true;
}

//setup
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("ESP8266 bridge starting");

  // ESP8266 I2C master:
  // NodeMCU / Wemos D1 mini: SDA = D2, SCL = D1
  Wire.begin(4, 5);
  Wire.setClock(100000);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  Serial.print("My MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);

//calling methods depending on what was sent and received
  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);

  if (esp_now_add_peer(
        peerAddress,
        ESP_NOW_ROLE_COMBO,
        0,
        NULL,
        0) != 0) {
    Serial.println("Failed to add ESP-NOW peer");
    return;
  }

  Serial.println("Bridge ready");
}

void loop() {
  //  Poll the ATmega328P for our current position
  if (millis() - lastPoll >= 100) {
    lastPoll = millis();

    uint8_t received = Wire.requestFrom(
      (uint8_t)ATMEGA_ADDRESS,
      (uint8_t)sizeof(localData)
    );

//when we receive data we read it
    if (received == sizeof(localData)) {
      localData.face = Wire.read();
      localData.sPX = Wire.read();
      localData.sPY = Wire.read();
      localData.stage = Wire.read();

//check position we recie
      Serial.print("Local position: ");
      Serial.print(localData.face);
      Serial.print(", ");
      Serial.print(localData.sPX);
      Serial.print(", ");
      Serial.println(localData.sPY);
      Serial.print(", ");
      Serial.println(localData.stage);

      //Send our position to the other ESP8266/ cube setup
      int result = esp_now_send(
        peerAddress,
        (uint8_t *)&localData,
        sizeof(localData)
      );

      if (result != 0) {
        Serial.println("ESP-NOW send request failed");
      }
    } else {
      Serial.println("I2C read failed: check ATmega connection");
      while (Wire.available()) {
        Wire.read();
      }
    }
  }

//
  if (newData) {
    noInterrupts();
    struct_message receivedData = remoteData;
    newData = false;
    interrupts();


    //pass on the other cubes position to the
    Wire.beginTransmission(ATMEGA_ADDRESS);
    Wire.write(receivedData.face);
    Wire.write(receivedData.sPX);
    Wire.write(receivedData.sPY);
    Wire.write(receivedData.stage);


    uint8_t result = Wire.endTransmission();

    Serial.print("Opponent position: ");
    Serial.print(receivedData.face);
    Serial.print(", ");
    Serial.print(receivedData.sPX);
    Serial.print(", ");
    Serial.println(receivedData.sPY);
    Serial.print(", ");
    Serial.println(receivedData.face);
    Serial.print(", ");

    if (result != 0) {
      Serial.println("I2C write failed");
    }
  }

  delay(20);
}
