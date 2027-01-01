// WeatherStick - StickS3 hardware: power chip (M5PM1) and motion sensor (Bosch BMI270)
#pragma once
#include <M5Unified.h>
#define PIN_KEY1 11                       // blue button on the front
#define PIN_KEY2 12                       // button on the side
#define PIN_IRQ  13                       // motion sensor -> power chip -> ESP32

void i2cStart();
void pm1Wake();
void pm1Setup();                          // pass the motion signal on to GPIO13
void pm1BeforeSleep();                    // screen and sound power off, power chip asleep
void pm1Led(bool on);                     // green power LED
uint16_t batteryMv();
bool usbPower();
uint8_t batteryPct(uint16_t mv);
bool imuSetup();                          // accelerometer on, interrupt on any motion
bool imuRead(float* g);                   // acceleration in g, sensor axes
