#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2cScd4x.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

#define OLED_SDA  32
#define OLED_SCL  33
#define OLED_W    128
#define OLED_H    64

SensirionI2cScd4x sensor;
TwoWire I2C_OLED = TwoWire(1);
Adafruit_SSD1306 display(OLED_W, OLED_H, &I2C_OLED, -1);

static char errMsg[64];
static int16_t err;

void setup() {
    Serial.begin(115200);

    // SCD41 on Wire (GPIO 21/22)
    Wire.begin(21, 22);
    sensor.begin(Wire, SCD41_I2C_ADDR_62);
    delay(30);
    sensor.wakeUp();
    sensor.stopPeriodicMeasurement();
    sensor.reinit();

    err = sensor.startPeriodicMeasurement();
    if (err != NO_ERROR) {
        errorToString(err, errMsg, sizeof errMsg);
        Serial.print("SCD41 start error: ");
        Serial.println(errMsg);
    }

    // OLED on Wire1 (GPIO 32/33)
    I2C_OLED.begin(OLED_SDA, OLED_SCL);
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("OLED init failed");
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(20, 24);
    display.println("SCD41 starting...");
    display.display();

    Serial.println("SCD41 started. First reading in ~5s.");
}

void loop() {
    delay(5000);

    bool dataReady = false;
    err = sensor.getDataReadyStatus(dataReady);
    if (err != NO_ERROR || !dataReady) return;

    uint16_t co2 = 0;
    float temperature = 0.0;
    float humidity = 0.0;
    err = sensor.readMeasurement(co2, temperature, humidity);
    if (err != NO_ERROR) return;

    float tempF = temperature * 9.0 / 5.0 + 32.0;

    // Serial output
    Serial.print(co2);
    Serial.print(" ppm  |  ");
    Serial.print(tempF, 1);
    Serial.print(" F  |  ");
    Serial.print(humidity, 1);
    Serial.println(" %");

    // OLED output
    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("  SCD41 Monitor");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(0, 16);
    display.print(co2);
    display.setTextSize(1);
    display.println(" ppm");

    display.setTextSize(2);
    display.setCursor(0, 36);
    display.print(tempF, 1);
    display.setTextSize(1);
    display.println(" F");

    display.setTextSize(2);
    display.setCursor(70, 36);
    display.print(humidity, 0);
    display.setTextSize(1);
    display.println(" %");

    display.display();
}
