#include "display.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
void displayInit()
{
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
  {
    logger.error("OLED", "OLED init failed");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(4);
  display.setCursor(0, 0);
  display.println("HDWS init");
  display.display();
}
void displayShowWindSpeed(float speedMs, bool useKph)
{
  char buf[24];
  float speedKph = speedMs * 3.6;
  if (useKph)
    snprintf(buf, sizeof(buf), "%4.1f", speedKph);
  else
    snprintf(buf, sizeof(buf), "%4.1f", speedMs);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(4);
  display.setCursor(0, 0);
  display.println(buf);
  display.setTextSize(1);
  display.setCursor(98, 22);
  if (useKph)
    display.println("km/h");
  else
    display.println("m/s");
  display.display();
}
void displayShowError(const String &err)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println("ERROR");
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println(err);
  display.display();
}
void displayShowDebug(const String &debugMsg)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("DEBUG MODE");
  display.setCursor(0, 10);
  display.println(debugMsg);
  display.display();
}
void displayShowMessage(const String &msg)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(msg);
  display.display();
}
