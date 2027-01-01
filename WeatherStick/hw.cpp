// WeatherStick - StickS3 hardware. Power chip and sleep code from StickWatch.
#include "hw.h"
extern "C" {
#include "src/bmi270/bmi270.h"
}
static constexpr uint8_t PM1 = 0x6E, IMU = 0x68;
static constexpr uint32_t F1 = 100000, F4 = 400000;
static auto& bus = M5.In_I2C;

void i2cStart() { bus.begin(I2C_NUM_1, 47, 48); }
static uint8_t rd(uint8_t r) { return bus.readRegister8(PM1, r, F1); }
static void wr(uint8_t r, uint8_t v) { if (!bus.writeRegister8(PM1, r, v, F1)) { delay(5); bus.writeRegister8(PM1, r, v, F1); } }
static void rmw(uint8_t r, uint8_t mask, uint8_t v) { wr(r, (rd(r) & ~mask) | (v & mask)); }
static void pm1ClearIrq() { wr(0x40, 0); wr(0x41, 0); wr(0x42, 0); }
void pm1Wake() {                                          // the first call after sleep only wakes the chip
  for (int i = 0; i < 5; i++) { uint8_t b; bool ok = bus.readRegister(PM1, 0x00, &b, 1, F1); delay(3); if (ok) break; }
  wr(0x09, 0x00);
}
void pm1Setup() {
  pm1Wake();
  rmw(0x16, 0b00001100, 0b00000100);                      // G1: interrupt to the ESP32 (GPIO13)
  rmw(0x17, 0b00000011, 0);                               // G4: input, comes from the motion sensor
  rmw(0x10, 0b00010010, 0b00000010);
  rmw(0x13, 0b00000010, 0);
  rmw(0x15, 0b00000011, 0b00000001);
  wr(0x43, 0x0F); wr(0x44, 0x3F); wr(0x45, 0x07);         // only G4 may report
  pm1ClearIrq();
}
void pm1Led(bool on) {                                    // charging and power bits live in the same register: only write after a good read
  uint8_t v = 0; bool ok = false;
  for (int i = 0; i < 3 && !ok; i++) { ok = bus.readRegister(PM1, 0x06, &v, 1, F1); if (!ok) delay(4); }
  if (!ok || !(v & 0x07) || (v & 0xE0)) return;
  uint8_t n = on ? v | 0x10 : v & ~0x10;
  if (n != v) wr(0x06, n);
}
void pm1BeforeSleep() {
  rmw(0x11, 0b00001100, 0);                               // amplifier (G3) and L3B (G2: screen, microphone, speaker) off
  pm1ClearIrq();
  wr(0x09, 0x01);                                         // power chip sleeps after 1 second of silence on the bus
}
static uint16_t rd16(uint8_t r) {
  uint8_t b[2] = {0, 0};
  if (!bus.readRegister(PM1, r, b, 2, F1)) { delay(3); bus.readRegister(PM1, r, b, 2, F1); }
  return b[0] | (b[1] & 0x3F) << 8;
}
uint16_t batteryMv() { return rd16(0x22); }
bool usbPower() { return rd16(0x24) > 4000; }
uint8_t batteryPct(uint16_t mv) {
  static const uint16_t v[] = {3300, 3500, 3600, 3680, 3740, 3770, 3800, 3850, 3920, 4000, 4080, 4150};
  static const uint8_t p[] = {0, 4, 8, 15, 25, 35, 45, 57, 70, 82, 93, 100};
  if (mv <= v[0]) return 0;
  for (int i = 1; i < 12; i++) if (mv < v[i]) return p[i - 1] + (p[i] - p[i - 1]) * (mv - v[i - 1]) / (v[i] - v[i - 1]);
  return 100;
}

// ---------------------------------------------------------------- BMI270
static int8_t bRead(uint8_t r, uint8_t* d, uint32_t n, void*) { return bus.readRegister(IMU, r, d, n, F4) ? 0 : -2; }
static int8_t bWrite(uint8_t r, const uint8_t* d, uint32_t n, void*) { return bus.writeRegister(IMU, r, d, n, F4) ? 0 : -2; }
static void bDelay(uint32_t us, void*) { if (us >= 2000) delay(us / 1000 + 1); else delayMicroseconds(us); }

bool imuSetup() {
  static bmi2_dev d; memset(&d, 0, sizeof d);
  d.intf = BMI2_I2C_INTF; d.read = bRead; d.write = bWrite; d.delay_us = bDelay; d.read_write_len = 64; d.config_file_ptr = nullptr;
  if (bmi270_init(&d) != BMI2_OK) return false;
  bmi2_sens_config a; memset(&a, 0, sizeof a);
  a.type = BMI2_ACCEL; a.cfg.acc.odr = BMI2_ACC_ODR_50HZ; a.cfg.acc.range = BMI2_ACC_RANGE_4G;
  a.cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4; a.cfg.acc.filter_perf = BMI2_POWER_OPT_MODE;
  int8_t e = bmi270_set_sensor_config(&a, 1, &d);
  uint8_t on[2] = {BMI2_ACCEL, BMI2_ANY_MOTION};
  e |= bmi270_sensor_enable(on, 2, &d);
  bmi2_sens_config m; memset(&m, 0, sizeof m); m.type = BMI2_ANY_MOTION;
  e |= bmi270_get_sensor_config(&m, 1, &d);
  m.cfg.any_motion.duration = 4;                          // x 20 ms
  m.cfg.any_motion.threshold = 205;                       // x 0.49 mg = 0.1 g: picking it up is enough, a bump on the table is not
  m.cfg.any_motion.select_x = m.cfg.any_motion.select_y = m.cfg.any_motion.select_z = BMI2_ENABLE;
  e |= bmi270_set_sensor_config(&m, 1, &d);
  bmi2_int_pin_config p; memset(&p, 0, sizeof p);
  p.pin_type = BMI2_INT1; p.int_latch = BMI2_INT_NON_LATCH;
  p.pin_cfg[0].lvl = BMI2_INT_ACTIVE_LOW; p.pin_cfg[0].od = BMI2_INT_PUSH_PULL;
  p.pin_cfg[0].output_en = BMI2_INT_OUTPUT_ENABLE; p.pin_cfg[0].input_en = BMI2_INT_INPUT_DISABLE;
  e |= bmi2_set_int_pin_config(&p, &d);
  bmi2_sens_int_config si; si.type = BMI2_ANY_MOTION; si.hw_int_pin = BMI2_INT1;
  e |= bmi270_map_feat_int(&si, 1, &d);
  e |= bmi2_set_adv_power_save(BMI2_ENABLE, &d);
  return e == BMI2_OK;
}
bool imuRead(float* g) {
  uint8_t b[6];
  if (!bus.readRegister(IMU, 0x0C, b, 6, F4)) return false;
  for (int i = 0; i < 3; i++) g[i] = (int16_t)(b[2 * i] | b[2 * i + 1] << 8) / 8192.0f;
  return true;
}
