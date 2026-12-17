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
// LEDS
// =======================

#define BOILER_LED_ON 18
#define BOILER_LED_OFF 19
#define ERROR_LED 2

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
// TEST ITEMS
// =======================

int currentTest = 0;

const char* testNames[] =
{
  "BOILER RELAY",
  "PUMP1 RELAY",
  "PUMP2 RELAY",
  "BOILER LED ON",
  "BOILER LED OFF",
  "ERROR LED"
};

const int TEST_COUNT = 6;

// =======================
// FUNCTIONS
// =======================

void allOff()
{
  digitalWrite(BOILER_RELAY, LOW);
  digitalWrite(PUMP1_RELAY, LOW);
  digitalWrite(PUMP2_RELAY, LOW);

  digitalWrite(BOILER_LED_ON, LOW);
  digitalWrite(BOILER_LED_OFF, LOW);
  digitalWrite(ERROR_LED, LOW);
}

void switchOnSelected()
{
  switch(currentTest)
  {
    case 0:
      digitalWrite(BOILER_RELAY, HIGH);
      break;

    case 1:
      digitalWrite(PUMP1_RELAY, HIGH);
      break;

    case 2:
      digitalWrite(PUMP2_RELAY, HIGH);
      break;

    case 3:
      digitalWrite(BOILER_LED_ON, HIGH);
      break;

    case 4:
      digitalWrite(BOILER_LED_OFF, HIGH);
      break;

    case 5:
      digitalWrite(ERROR_LED, HIGH);
      break;
  }
}

void drawScreen()
{
  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_6x13_tf);

  u8g2.drawStr(0, 12, "MASTER HW TEST");

  u8g2.drawLine(0, 18, 128, 18);

  u8g2.drawStr(0, 38, testNames[currentTest]);

  u8g2.drawStr(0, 54, "UP/DOWN SELECT");
  u8g2.drawStr(0, 64, "OK ON  BACK OFF");

  u8g2.sendBuffer();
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

  pinMode(BOILER_LED_ON, OUTPUT);
  pinMode(BOILER_LED_OFF, OUTPUT);
  pinMode(ERROR_LED, OUTPUT);

  allOff();

  Wire.begin(OLED_SDA, OLED_SCL);

  u8g2.begin();

  drawScreen();

  Serial.println("MASTER HW TEST READY");
}

// =======================
// LOOP
// =======================

void loop()
{
  char key = keypad.getKey();

  if (!key)
    return;

  Serial.print("KEY: ");
  Serial.println(key);

  switch(key)
  {
    case 'U':

      currentTest--;

      if(currentTest < 0)
        currentTest = TEST_COUNT - 1;

      drawScreen();
      break;

    case 'D':

      currentTest++;

      if(currentTest >= TEST_COUNT)
        currentTest = 0;

      drawScreen();
      break;

    case 'O':

      allOff();
      switchOnSelected();

      drawScreen();
      break;

    case 'B':

      allOff();

      drawScreen();
      break;
  }
}