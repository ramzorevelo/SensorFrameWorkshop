#pragma once
// ================================================================
//  sim.h  --  Sensor Simulation
//  Workshop: Binary Data Representation and Manipulation
//
//  Pre-written.  Students do not modify this file.
//
//  Generates realistic sensor frames over time:
//    - Sensor value drifts with noise (simulates a real sensor)
//    - Flags trigger automatically based on thresholds
//    - Corrupt frames can be injected on demand
//    - Speed is adjustable
//
//  The sim knows nothing about encoding or UI.
//  It produces SensorFrame structs -- main_app.cpp calls encode().
// ================================================================

#include "frame.h"

// ----------------------------------------------------------------
//  SIMULATION PARAMETERS
// ----------------------------------------------------------------
constexpr uint16_t SIM_VALUE_MIN        = 200;
constexpr uint16_t SIM_VALUE_MAX        = 900;
constexpr uint16_t SIM_THRESHOLD        = 800;   // THRESHOLD_EXCEEDED fires above this
constexpr uint16_t SIM_BATTERY_TRIGGER  = 250;   // BATTERY_LOW fires below this
constexpr uint16_t SIM_HISTORY_LEN      = 32;    // rolling history for UI sparkline

// ----------------------------------------------------------------
//  SIMULATION STATE
//  Opaque to main_app -- use sim_* functions to interact.
// ----------------------------------------------------------------
struct SimState {
    uint16_t value;            // current sensor reading
    uint16_t history[SIM_HISTORY_LEN]; // rolling history (oldest first)
    uint8_t  history_head;    // index of oldest entry
    uint8_t  history_count;   // how many entries are valid

    uint8_t  device_id;
    uint8_t  msg_type;
    char     tag[4];

    uint32_t tick;            // frame counter since sim started
    bool     inject_corrupt;  // set true for one tick to corrupt next frame

    float    drift;           // internal: random walk direction
};

// ----------------------------------------------------------------
//  SIMULATION API
// ----------------------------------------------------------------

// Initialise the simulation.  Call once at startup.
void sim_init(SimState& s, uint8_t device_id, const char* tag);

// Advance the simulation by one tick.
// Fills 'frame' with the new sensor state.
// If s.inject_corrupt is true, it is cleared and frame is valid.
// main_app.cpp is responsible for corrupting the encoded bytes.
void sim_tick(SimState& s, SensorFrame& frame);

// History query for sparkline rendering.
// Fills 'out' with up to SIM_HISTORY_LEN values, oldest first.
// Returns the number of valid entries written.
uint8_t sim_get_history(const SimState& s, uint16_t* out);
