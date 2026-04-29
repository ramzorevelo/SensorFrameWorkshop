// ================================================================
//  sim.cpp  --  Sensor Simulation
// ================================================================

#include "sim.h"
#include <cstring>
#include <cstdlib>


static uint32_t lcg_state = 0xDEADBEEFu;

static int lcg_rand(int lo, int hi) {
    lcg_state = lcg_state * 1664525u + 1013904223u;
    uint32_t r = (lcg_state >> 16) & 0x7FFF;
    return lo + static_cast<int>(r % static_cast<uint32_t>(hi - lo + 1));
}

void sim_init(SimState& s, uint8_t device_id, const char* tag) {
    s.device_id    = device_id;
    s.msg_type     = msg_data;
    s.tag[0]       = tag[0];
    s.tag[1]       = tag[1];
    s.tag[2]       = tag[2];
    s.tag[3]       = '\0';
    s.value        = 512;
    s.tick         = 0;
    s.inject_corrupt = false;
    s.drift        = 0.0f;
    s.history_head  = 0;
    s.history_count = 0;

    for (uint8_t i = 0; i < SIM_HISTORY_LEN; i++)
        s.history[i] = 512;
}

void sim_tick(SimState& s, SensorFrame& frame) {
  // Sine wave + noise 
  double period = 200.0; // ticks per full cycle
  double phase = s.tick / period;
  double base = 550.0 + 350.0 * sin(phase * 6.283185307);
  int noise = lcg_rand(-20, 20);
  int new_val = static_cast<int>(base) + noise;
  if (new_val < SIM_VALUE_MIN)
    new_val = SIM_VALUE_MIN;
  if (new_val > SIM_VALUE_MAX)
    new_val = SIM_VALUE_MAX;
  s.value = static_cast<uint16_t>(new_val);

    // Update rolling history
    s.history[s.history_head] = s.value;
    s.history_head = (s.history_head + 1) % SIM_HISTORY_LEN;
    if (s.history_count < SIM_HISTORY_LEN) s.history_count++;

    // Build status flags based on sensor value
    uint8_t status = 0x00;
    set_flag(status, StatusFlag::DATA_READY);
    if (s.value < SIM_BATTERY_TRIGGER)
        set_flag(status, StatusFlag::BATTERY_LOW);
    if (s.value > SIM_THRESHOLD)
        set_flag(status, StatusFlag::THRESHOLD_EXCEEDED);

    // Occasional CALIBRATING burst (every ~40 ticks, lasts 5 ticks)
    if ((s.tick % 40) < 5)
        set_flag(status, StatusFlag::CALIBRATING);

    // Randomly inject an error (2% chance)
    if (lcg_rand(0, 99) < 2)
      set_flag(status, StatusFlag::ERROR);

    // msg_type: alert when threshold exceeded, else data
    s.msg_type = (s.value > SIM_THRESHOLD) ? msg_alert : msg_data;

    // Fill frame
    frame.device_id    = s.device_id;
    frame.msg_type     = s.msg_type;
    frame.sensor_value = s.value;
    frame.tag[0]       = s.tag[0];
    frame.tag[1]       = s.tag[1];
    frame.tag[2]       = s.tag[2];
    frame.tag[3]       = '\0';
    frame.status       = status;

    s.inject_corrupt = false;   // cleared after use by main_app
    s.tick++;
}

uint8_t sim_get_history(const SimState& s, uint16_t* out) {
    uint8_t n = s.history_count;
    // Reorder oldest-first from the ring buffer
    uint8_t start = (s.history_head + SIM_HISTORY_LEN - n) % SIM_HISTORY_LEN;
    for (uint8_t i = 0; i < n; i++) {
        out[i] = s.history[(start + i) % SIM_HISTORY_LEN];
    }
    return n;
}
