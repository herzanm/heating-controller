#include <Wire.h>
#include <U8g2lib.h>
#include <Keypad.h>

// =======================
// OLED
// =======================

#define OLED_SDA 25
#define OLED_SCL 26

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0);

// =======================
// RELAYS
// =======================

#define BOILER_RELAY 16
#define PUMP1_RELAY 14
#define PUMP2_RELAY 27

// =======================
// FEEDBACK INPUTS
// =======================

#define BOILER_FB 34
#define PUMP1_FB 36
#define PUMP2_FB 39

// =======================
// KEYPAD
// =======================

#define RADKY 2
#define SLOUPCE 2

#define PIN_L1 23
#define PIN_L2 5
#define PIN_R1 13
#define PIN_R2 12

char tlacitka[RADKY][SLOUPCE] = {
  {'U','O'},
  {'D','B'}
};

byte pinyRadky[RADKY] = {PIN_R1, PIN_R2};
byte pinySloupce[SLOUPCE] = {PIN_L1, PIN_L2};

Keypad keypad = Keypad(
  makeKeymap(tlacitka),
  pinyRadky,
  pinySloupce,
  RADKY,
  SLOUPCE
);

// =======================
// RELAY DATA
// =======================

struct RelayData
{
  const char* name;
  uint8_t relayPin;
  uint8_t feedbackPin;
};

RelayData relays[] =
{
  { "BOILER", BOILER_RELAY, BOILER_FB },
  { "PUMP1",  PUMP1_RELAY,  PUMP1_FB  },
  { "PUMP2",  PUMP2_RELAY,  PUMP2_FB  }
};

const int relayCount = 3;
int selectedRelay = 0;

// =======================
// HELPERS
// =======================

void drawScreen()
{
  RelayData& relay = relays[selectedRelay];

  bool commandState =
      digitalRead(relay.relayPin);

  bool feedbackState =
      digitalRead(relay.feedbackPin);

  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_6x13_tf);

  u8g2.drawStr(0, 12, "RELAY TEST");

  u8g2.drawLine(0, 16, 128, 16);

  u8g2.setCursor(0, 34);
  u8g2.print(relay.name);

  u8g2.setCursor(0, 50);
  u8g2.print("CMD:");

  u8g2.setCursor(50, 50);
  u8g2.print(commandState ? "ON" : "OFF");

  u8g2.setCursor(0, 62);
  u8g2.print("FB:");

  u8g2.setCursor(50, 62);
  u8g2.print(feedbackState ? "ON" : "OFF");

  u8g2.sendBuffer();
}

void allRelaysOff()
{
  digitalWrite(BOILER_RELAY, LOW);
  digitalWrite(PUMP1_RELAY, LOW);
  digitalWrite(PUMP2_RELAY, LOW);
}

// =======================
// SETUP
// =======================

void setup()
{
  Serial.begin(115200);

  pinMode(BOILER_RELAY, OUTPUT);
  pinMode(PUMP1_RELAY, OUTPUT);
  pinMode(PUMP2_RELAY, OUTPUT);

  pinMode(BOILER_FB, INPUT);
  pinMode(PUMP1_FB, INPUT);
  pinMode(PUMP2_FB, INPUT);

  allRelaysOff();

  Wire.begin(OLED_SDA, OLED_SCL);

  u8g2.begin();

  drawScreen();
}

// =======================
// LOOP
// =======================

void loop()
{
  char key = keypad.getKey();

  if (key)
  {
    switch(key)
    {
      case 'U':

        selectedRelay--;

        if(selectedRelay < 0)
          selectedRelay = relayCount - 1;

        break;

      case 'D':

        selectedRelay++;

        if(selectedRelay >= relayCount)
          selectedRelay = 0;

        break;

      case 'O':

        digitalWrite(
          relays[selectedRelay].relayPin,
          HIGH
        );

        break;

      case 'B':

        digitalWrite(
          relays[selectedRelay].relayPin,
          LOW
        );

        break;
    }

    drawScreen();
  }

  static unsigned long lastRefresh = 0;

  if(millis() - lastRefresh > 250)
  {
    lastRefresh = millis();

    drawScreen();
  }
}