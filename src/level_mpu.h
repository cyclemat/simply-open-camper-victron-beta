// MPU-6050 direkt am Geraet (I2C) als Sensor fuer die Wasserwaage (level.h) – zuerst fuer das Victron-Display (CYD):
// Stecker CN1 = 3,3 V, GND, GPIO 27 (SDA), GPIO 22 (SCL). Auch Nachbauten (MPU-6500, MPU-9250) gehen, Adresse 0x68
// oder 0x69 (AD0 auf 3,3 V). Kein eigener Task: level_mpu_loop() liest alle 100 ms aus loop(), und nur, solange die
// Wasserwaage eingeschaltet und dieser Sensor gewaehlt ist (vorher wird I2C nicht einmal gestartet).
// Build-Schalter WITH_LEVEL_MPU (ab Werk 0), Pins LEVEL_MPU_SDA / LEVEL_MPU_SCL.
#pragma once
#include <stdint.h>

#ifndef WITH_LEVEL_MPU
#define WITH_LEVEL_MPU 0
#endif
#ifndef LEVEL_MPU_SDA
#define LEVEL_MPU_SDA 27
#endif
#ifndef LEVEL_MPU_SCL
#define LEVEL_MPU_SCL 22
#endif

#define LEVEL_MPU_KEY "mpu:local"

#if WITH_LEVEL_MPU
void level_mpu_loop();
// Beschleunigung x/y/z in g (geglaettet); false = kein (frischer) Wert
bool level_mpu_get(float *g, int32_t *age_s);
// "" = in Ordnung, sonst warum kein Wert (z. B. nicht gefunden)
const char *level_mpu_status();
#else
inline void level_mpu_loop() {}
#endif
