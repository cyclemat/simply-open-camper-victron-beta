// MPU-6050 am Geraet fuer die Wasserwaage – siehe level_mpu.h
#include "level_mpu.h"
#if WITH_LEVEL_MPU
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "level.h"
#include "i18n/i18n.h"

namespace {
bool s_init = false;       // I2C gestartet
uint8_t s_addr = 0;        // gefundene Adresse, 0 = (noch) keiner
float s_g[3] = {NAN, NAN, NAN};
uint32_t s_ok_ms = 0, s_next_ms = 0, s_retry_ms = 0;
const char *s_status = "";
}  // namespace

static bool wr(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(s_addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool rd(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(s_addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(s_addr, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// Suchen und einstellen: aufwecken, Tiefpass ~10 Hz (ruhiger Wert), Messbereich +-2 g
static bool probe() {
  static const uint8_t ADDR[2] = {0x68, 0x69};
  for (uint8_t a : ADDR) {
    s_addr = a;
    uint8_t who = 0;
    if (!rd(0x75, &who, 1)) continue;   // WHO_AM_I: 0x68 (MPU-6050), 0x70/0x71/0x73 (Nachbauten) – nur Antwort zaehlt
    if (wr(0x6B, 0x00) && wr(0x1A, 0x05) && wr(0x1C, 0x00)) {
      log_i("MPU-6050 an 0x%02X (WHO_AM_I 0x%02X)", a, who);
      return true;
    }
  }
  s_addr = 0;
  return false;
}

static void stop() {
  if (!s_init) return;
  Wire.end();
  s_init = false;
  s_addr = 0;
  s_g[0] = s_g[1] = s_g[2] = NAN;
  s_status = "";
}

void level_mpu_loop() {
  uint32_t now = millis();
  if ((int32_t)(now - s_next_ms) < 0) return;
  s_next_ms = now + 100;
  LevelCfg c = level_cfg();
  if (!c.on || c.src != LEVEL_MPU_KEY) {   // nicht gebraucht: Pins frei lassen
    stop();
    s_next_ms = now + 1000;
    return;
  }
  if (!s_init) {
    Wire.begin(LEVEL_MPU_SDA, LEVEL_MPU_SCL, 100000);
    Wire.setTimeOut(20);
    s_init = true;
    s_retry_ms = now;
  }
  if (!s_addr) {
    if ((int32_t)(now - s_retry_ms) < 0) return;
    s_retry_ms = now + 5000;   // alle 5 s neu suchen
    if (!probe()) {
      s_status = tr("MPU-6050 nicht gefunden – Anschluss an CN1 prüfen (SDA = GPIO 27, SCL = GPIO 22).");
      return;
    }
  }
  uint8_t b[6];
  if (!rd(0x3B, b, 6)) {
    s_addr = 0;   // abgezogen oder gestoert: neu suchen
    s_retry_ms = now + 1000;
    s_status = tr("MPU-6050 antwortet nicht mehr.");
    return;
  }
  float g[3];
  for (int k = 0; k < 3; k++) g[k] = (int16_t)((b[2 * k] << 8) | b[2 * k + 1]) / 16384.0f;
  if (isnan(s_g[0]))
    for (int k = 0; k < 3; k++) s_g[k] = g[k];
  else
    for (int k = 0; k < 3; k++) s_g[k] += 0.2f * (g[k] - s_g[k]);   // glaetten: Tueren, Schritte im Fahrzeug
  s_ok_ms = now;
  s_status = "";
}

bool level_mpu_get(float *g, int32_t *age_s) {
  if (isnan(s_g[0]) || millis() - s_ok_ms > 3000) return false;
  for (int k = 0; k < 3; k++) g[k] = s_g[k];
  if (age_s) *age_s = (millis() - s_ok_ms) / 1000;
  return true;
}

const char *level_mpu_status() { return s_status; }
#endif
