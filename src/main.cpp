#include <Arduino.h>
#include <Wire.h>

#define I2C_SDA 4
#define I2C_SCL 5
#define MCP79411_ADDR 0x6F

static uint8_t decToBcd(uint8_t v){ return ((v/10)<<4) | (v%10); }
static uint8_t bcdToDec(uint8_t v){ return ((v>>4)*10) + (v & 0x0F); }

static bool mcpReadBurst(uint8_t startReg, uint8_t *buf, size_t len) {
  Wire.beginTransmission(MCP79411_ADDR);
  Wire.write(startReg);
  if (Wire.endTransmission(false) != 0) return false; // repeated start

  size_t got = Wire.requestFrom((uint8_t)MCP79411_ADDR, (size_t)len, (bool)true);
  if (got != len) return false;

  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static void mcpSetTime(uint8_t sec, uint8_t min, uint8_t hour,
                       uint8_t dow, uint8_t date, uint8_t month, uint8_t year) {
  Wire.beginTransmission(MCP79411_ADDR);
  Wire.write(0x00);
  Wire.write(decToBcd(sec) | 0x80);     // ST=1
  Wire.write(decToBcd(min));
  Wire.write(decToBcd(hour) & 0x3F);    // 24h only
  Wire.write(dow & 0x07);
  Wire.write(decToBcd(date));
  Wire.write(decToBcd(month) & 0x1F);
  Wire.write(decToBcd(year));
  Wire.endTransmission();
}

static void printRawAndDecodedSameOrder() {
  uint8_t r[7];
  if (!mcpReadBurst(0x00, r, sizeof(r))) {
    Serial.println("I2C read failed");
    return;
  }

  // ---- LINE 1: RAW stream (same order as received) ----
  // 00 01 02 03 04 05 06 (bytes)
  Serial.printf("RAW: %02X %02X %02X %02X %02X %02X %02X\n",
                r[0], r[1], r[2], r[3], r[4], r[5], r[6]);

  // ---- LINE 2: DECODED (keep same byte order) ----
  uint8_t sec   = bcdToDec(r[0] & 0x7F);   // byte0
  uint8_t min   = bcdToDec(r[1] & 0x7F);   // byte1
  uint8_t hour  = bcdToDec(r[2] & 0x3F);   // byte2 (24h)
  uint8_t dow   = (r[3] & 0x07);           // byte3
  uint8_t date  = bcdToDec(r[4] & 0x3F);   // byte4
  uint8_t month = bcdToDec(r[5] & 0x1F);   // byte5
  uint8_t year  = bcdToDec(r[6]);          // byte6

  // แสดง decode เรียงตาม byte : sec min hour dow date month year
  Serial.printf("DEC: %02u %02u %02u %u %02u %02u %02u  =>  %02u/%02u/20%02u %02u:%02u:%02u\n",
                sec, min, hour, dow, date, month, year,
                date, month, year, hour, min, sec);
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {}

  Wire.begin(I2C_SDA, I2C_SCL);

  // sec, min, hour, dow, date, month, year
  mcpSetTime(0, 30, 14, 3, 14, 1, 26);
}

void loop() {
  printRawAndDecodedSameOrder();
  delay(1000);
}
