#include "HX711.h"

// ---------------- MODE & HARDWARE SETTINGS ----------------
// true  = stream simulated 250 Hz takeoff pulses (no wiring required)
// false = read real HX711 load-cell amplifier on pins 2 & 3
const bool SIMULATE_SENSOR = true;

const int LOADCELL_DOUT_PIN = 2;
const int LOADCELL_SCK_PIN  = 3;

// Leave 1.0f until calibrated with known weights.
// Calibration formula: COUNTS_PER_NEWTON = tared_counts / (mass_kg * 9.81)
const float COUNTS_PER_NEWTON = 1.0f;

const unsigned long DISCONNECT_TIMEOUT_MS = 500;
const unsigned long SIM_INTERVAL_US       = 4000;   // 250 Hz simulated stream
const float         SIM_CYCLE_S           = 2.0f;   // 1 pulse every 2.0 s
const float         SIM_TD_S              = 0.50f;  // touchdown inside cycle
const float         SIM_TC_S              = 0.125f; // 125 ms contact time

unsigned long t0_us         = 0;
unsigned long last_ready_ms = 0;
unsigned long last_sim_us   = 0;

HX711 scale;

void setup() {
  Serial.begin(115200);
  Serial.println("time_s,fz_raw_n");

  if (SIMULATE_SENSOR) {
    Serial.println("# SIMULATE_SENSOR=true (250 Hz synthetic takeoff loop; no HX711 wired)");
    t0_us = micros();
    last_sim_us = t0_us;
  } else {
    scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
    scale.set_scale(COUNTS_PER_NEWTON);

    if (scale.wait_ready_timeout(1500)) {
      scale.tare(10); // keep plate unloaded during startup
      Serial.println("# Tare complete");
    } else {
      Serial.println("# WARN: HX711 not ready at startup - check wiring");
    }

    t0_us = micros();
    last_ready_ms = millis();
  }
}

void loop() {
  if (SIMULATE_SENSOR) {
    unsigned long now_us = micros();
    if (now_us - last_sim_us >= SIM_INTERVAL_US) {
      last_sim_us = now_us;

      float time_s = (now_us - t0_us) / 1000000.0f;
      float t_cycle = fmodf(time_s, SIM_CYCLE_S);

      // Baseline DC offset + small random sensor noise
      float force_n = 18.0f + (float)random(-45, 46);

      // Active propulsive hump + initial impact transient during contact
      if (t_cycle >= SIM_TD_S && t_cycle <= (SIM_TD_S + SIM_TC_S)) {
        float tc_local = t_cycle - SIM_TD_S;
        float active_n = 3900.0f * sinf(PI * tc_local / SIM_TC_S);
        float z = (tc_local - 0.018f) / 0.007f;
        float impact_n = 3600.0f * expf(-0.5f * z * z);
        force_n += active_n + impact_n;
      }

      Serial.print(time_s, 4);
      Serial.print(',');
      Serial.println(force_n, 2);
    }
    return;
  }

  // Real HX711 reading path (runs once SIMULATE_SENSOR = false)
  if (scale.is_ready()) {
    last_ready_ms = millis();

    float time_s = (micros() - t0_us) / 1000000.0f;
    float force_n = scale.get_units(1);

    Serial.print(time_s, 4);
    Serial.print(',');
    Serial.println(force_n, 2);
  } else if (millis() - last_ready_ms > DISCONNECT_TIMEOUT_MS) {
    Serial.println("# WARN: No HX711 signal for >500 ms");
    last_ready_ms = millis();
  }
}