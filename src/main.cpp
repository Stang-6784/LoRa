//รับ

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>

#define LED_PIN 15
#define NSS  5
#define RST  14
#define DIO0 2

const long LORA_FREQ = 433E6;
const uint8_t SYNC_WORD = 0x12;

void printKV(const String& msg) {
  // ตัวอย่าง msg: "TEMP=25.3C,HUM=60.1%,PRES=1008.5hPa"
  float temp = NAN, hum = NAN, pres = NAN;
  // แยกด้วยจุลภาค
  int start = 0;
  while (start < (int)msg.length()) {
    int comma = msg.indexOf(',', start);
    String token = (comma == -1) ? msg.substring(start) : msg.substring(start, comma);
    token.trim();

    int eq = token.indexOf('=');
    if (eq > 0) {
      String key = token.substring(0, eq); key.trim();
      String val = token.substring(eq + 1); val.trim();
      // ตัดหน่วยออกอย่างหยาบ ๆ (C, %, hPa)
      val.replace("C", ""); val.replace("%", ""); val.replace("hPa", "");
      val.trim();
      float f = val.toFloat();

      if (key.equalsIgnoreCase("TEMP")) temp = f;
      else if (key.equalsIgnoreCase("HUM")) hum = f;
      else if (key.equalsIgnoreCase("PRES") || key.equalsIgnoreCase("PRESS") || key.equalsIgnoreCase("PRESSURE")) pres = f;
    }
    if (comma == -1) break;
    start = comma + 1;
  }

  // พิมพ์ผลลัพธ์ (ถ้าค่าไหนแปลงได้)
  if (!isnan(temp) || !isnan(hum) || !isnan(pres)) {
    Serial.print("Sensor -> ");
    if (!isnan(temp)) { Serial.print("T="); Serial.print(temp, 1); Serial.print("C  "); }
    if (!isnan(hum))  { Serial.print("RH="); Serial.print(hum, 1); Serial.print("%  "); }
    if (!isnan(pres)) { Serial.print("P="); Serial.print(pres, 1); Serial.print("hPa"); }
    Serial.println();
  } else {
    // ถ้าฟอร์แมตไม่ตรง ก็พิมพ์ข้อความดิบไว้ดู
    Serial.print("Unparsed payload: ");
    Serial.println(msg);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Set CS (NSS) pin as OUTPUT and drive HIGH to avoid SPI conflicts
  pinMode(NSS, OUTPUT);
  digitalWrite(NSS, HIGH);

  SPI.begin(18, 19, 23, NSS); // changed SS -> NSS
  LoRa.setSPI(SPI);
  LoRa.setPins(NSS, RST, DIO0); // changed SS -> NSS

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1) delay(1000);
  }

  delay(100); // small delay to stabilize after init

  LoRa.setSyncWord(SYNC_WORD);
  LoRa.setSpreadingFactor(9);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();
  LoRa.setPreambleLength(8); // <-- เพิ่มให้ตรงกับ TX

  Serial.println("LoRa RX ready.");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String msg;
    while (LoRa.available()) {
      msg += (char)LoRa.read();
    }
    msg.trim();

    Serial.print("Recv: ");
    Serial.println(msg);

    // 1) คำสั่งควบคุม LED
    if (msg == "LED_ON") {
      digitalWrite(LED_PIN, HIGH);
    } else if (msg == "LED_OFF") {
      digitalWrite(LED_PIN, LOW);
    } else {
      // 2) ลองตีความเป็นข้อมูลเซ็นเซอร์
      //    รองรับ TEMP/HUM/PRES ตามที่ TX ส่งมา
      printKV(msg);
    }

    // ตอบ ACK กลับ (ถ้าต้องการ)
    LoRa.beginPacket();
    LoRa.print("ACK");
    LoRa.endPacket();
  }
}