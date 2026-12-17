#include <Wire.h>
#include <U8g2lib.h>

// =======================
// OLED
// =======================

#define OLED_SDA 25
#define OLED_SCL 26

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0);

// =======================
// INPUTS
// =======================

#define DEMAND_1NP 4
#define DEMAND_2NP 35

// =======================
// OUTPUTS
// =======================

#define BOILER_RELAY 16
#define PUMP1_RELAY 14
#define PUMP2_RELAY 27

// =======================
// DISPLAY
// =======================

void drawState(const char* label, bool state, int y)
{
  u8g2.setCursor(0, y);
  u8g2.print(label);

  u8g2.setCursor(72, y);
  u8g2.print(state ? "ON" : "OFF");
}

// =======================
// SETUP
// =======================

void setup()
{
  Serial.begin(115200);

  pinMode(DEMAND_1NP, INPUT);
  pinMode(DEMAND_2NP, INPUT);

  pinMode(BOILER_RELAY, OUTPUT);
  pinMode(PUMP1_RELAY, OUTPUT);
  pinMode(PUMP2_RELAY, OUTPUT);

  digitalWrite(BOILER_RELAY, LOW);
  digitalWrite(PUMP1_RELAY, LOW);
  digitalWrite(PUMP2_RELAY, LOW);

  Wire.begin(OLED_SDA, OLED_SCL);

  u8g2.begin();
  u8g2.setFont(u8g2_font_6x13_tf);
}

// =======================
// LOOP
// =======================

void loop()
{
  // Read inputs

  bool demand1 = digitalRead(DEMAND_1NP);
  bool demand2 = digitalRead(DEMAND_2NP);

  // Heating logic

  bool pump1 = demand1;
  bool pump2 = demand2;

  bool boiler =
      demand1 ||
      demand2;

  // Apply outputs

  digitalWrite(PUMP1_RELAY, pump1);
  digitalWrite(PUMP2_RELAY, pump2);
  digitalWrite(BOILER_RELAY, boiler);

  // OLED

  u8g2.clearBuffer();

  u8g2.drawStr(0, 12, "DEMAND TEST");

  drawState("D1", demand1, 28);
  drawState("D2", demand2, 42);

  drawState("BOIL", boiler, 56);

  u8g2.sendBuffer();

  // Serial debug

  Serial.print("D1=");
  Serial.print(demand1);

  Serial.print(" D2=");
  Serial.print(demand2);

  Serial.print(" P1=");
  Serial.print(pump1);

  Serial.print(" P2=");
  Serial.print(pump2);

  Serial.print(" Boiler=");
  Serial.println(boiler);

  delay(100);
}