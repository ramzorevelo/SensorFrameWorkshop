// ================================================================
//  main_app.cpp  --  Sensor Frame Logger  (INTERACTIVE APP)
//  Workshop: Binary Data Representation and Manipulation
//
//  Pre-written.  Students do not modify this file.
//
//  This file is the ONLY place that calls student-written functions:
//    encode(), decode(), set_flag(), check_flag(), etc.
//
//  It feeds the results into DisplayState, which the UI reads.
//  The UI (ui.cpp) never calls any codec function directly.
//
//  To compile (after FTXUI is set up per SETUP.md):
//    In VS: build the "SensorApp" configuration
//    g++: g++ -std=c++17 frame.cpp logger.cpp sim.cpp ui.cpp main_app.cpp
//             -lftxui-component -lftxui-dom -lftxui-screen -lpthread -o sensor_app
// ================================================================

#include "frame.h"
#include "logger.h"
#include "sim.h"
#include "ui.h"
#include <cstring>

// ----------------------------------------------------------------
//  Simulation instance (global to be accessible from callbacks)
// ----------------------------------------------------------------
static SimState g_sim;

// ----------------------------------------------------------------
//  on_tick: called every speed_ms ms by the UI timer
//  This is the ONLY function allowed to call encode/decode.
// ----------------------------------------------------------------
static void on_tick(DisplayState& ds) {
    // 1. Advance simulation -> produces a raw SensorFrame
    SensorFrame frame = {};
    sim_tick(g_sim, frame);

    // 2. Encode the frame using student code
    uint8_t raw[frame_size] = { 0 };
    encode(frame, raw);

    // 3. Optionally corrupt byte 2 (sensor lo) before decode
    bool was_corrupt = ds.is_corrupt_inject;  // flag was set by on_corrupt
    if (was_corrupt) {
        raw[2] ^= 0xFF;   // flip all bits -- XOR, just like the checksum
    }

    // 4. Decode using student code -- may return false if checksum fails
    SensorFrame decoded = {};
    bool ok = decode(raw, decoded);

    // 5. Get sparkline history from sim
    uint16_t hist[32] = {};
    uint8_t  hist_len = sim_get_history(g_sim, hist);

    // 6. Update DisplayState (UI reads this)
    ds.pre             = frame;
    for (int i = 0; i < frame_size; i++) ds.raw[i] = raw[i];
    ds.post            = decoded;
    ds.checksum_ok     = ok;
    ds.is_corrupt_inject = was_corrupt;
    for (uint8_t i = 0; i < hist_len; i++) ds.history[i] = hist[i];
    ds.history_len     = hist_len;
    ds.tick            = g_sim.tick;
    ds.is_corrupt_inject = false;  // reset for next tick

    // 7. Append to frame log
    if (ds.log_count < LOG_ENTRY_MAX) {
        LogEntry& entry = ds.log[ds.log_count++];
        for (int i = 0; i < frame_size; i++) entry.raw[i] = raw[i];
        entry.checksum_ok        = ok;
        entry.was_corrupt_inject = was_corrupt;
    } else {
        // Scroll: drop oldest entry
        for (int i = 0; i < LOG_ENTRY_MAX - 1; i++)
            ds.log[i] = ds.log[i + 1];
        LogEntry& entry = ds.log[LOG_ENTRY_MAX - 1];
        for (int i = 0; i < frame_size; i++) entry.raw[i] = raw[i];
        entry.checksum_ok        = ok;
        entry.was_corrupt_inject = was_corrupt;
    }

    // 8. Log valid frames to disk
    if (ok) {
        log_frame(log_path, raw);
    }
}

// ----------------------------------------------------------------
//  on_corrupt: called when the user presses C
//  Sets a flag -- on_tick will corrupt the NEXT frame.
// ----------------------------------------------------------------
static void on_corrupt(DisplayState& ds) {
    ds.is_corrupt_inject = true;
}

// ----------------------------------------------------------------
//  main
// ----------------------------------------------------------------
int main() {
    // Initialise simulation
    sim_init(g_sim, 5, "SEN");

    // Initialise display state
    DisplayState ds = {};
    ds.paused   = false;
    ds.speed_ms = 500;   // one frame every 500 ms by default
    ds.tick     = 0;
    ds.log_count = 0;
    ds.is_corrupt_inject = false;

    // Prime with first frame so UI isn't blank on launch
    on_tick(ds);

    
    ui_run(ds, on_tick, on_corrupt);

    return 0;
}
