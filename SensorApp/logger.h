#pragma once
// ================================================================
//  logger.h  --  Binary Frame Logger
//  Workshop: Binary Data Representation and Manipulation
//
//  Storage layer.  Responsibilities:
//    - Append encoded frames to a binary log file
//    - Read frames back and display them via print_frame()
//    - Report the number of stored frames
//
//  Architecture:
//    frame.cpp    = CODEC   -- encode/decode bytes  (students write)
//    logger.cpp   = STORAGE -- read/write bytes to file  (pre-written)
//    sim.cpp      = SIM     -- generates sensor data  (pre-written)
//    ui.cpp       = UI      -- FTXUI rendering  (pre-written)
//    main_app.cpp = APP     -- orchestrates everything  (pre-written)
// ================================================================

#include "frame.h"

constexpr const char* log_path = "sensor_log.bin";

// Append one encoded frame (frame_size bytes) to the log file.
// Returns true on success.
bool log_frame  (const char* path, const uint8_t* raw);

// Read and display every frame in the log.
// Returns number of frames read, or -1 on file error.
int  replay_log (const char* path);

// Return the number of frames stored in the log file.
// Returns -1 if file does not exist.
int  frame_count(const char* path);
