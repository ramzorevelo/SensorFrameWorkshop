#pragma once
// ================================================================
//  ui.h  --  Windows Console Display Layer
//  Workshop: Binary Data Representation and Manipulation
//
//  LAYOUT (110 x 28 console window):
//
//    Row  0   title bar: tick | speed | pause state
//    Row  1   separator
//    Rows 2-16  three panels:
//               col 0-27  SENSOR STATE
//               col 28    |
//               col 29-68 WIRE (8 bytes)
//               col 69    |
//               col 70-109 DECODED
//    Row 17   separator
//    Row 18   FRAME LOG header
//    Row 19   separator
//    Rows 20-23  scrolling frame log (last 4 frames)
//    Row 24   separator
//    Row 25   keybind help bar
// ================================================================

#include "frame.h"

// ----------------------------------------------------------------
//  LOG ENTRY
// ----------------------------------------------------------------
struct LogEntry {
  uint8_t raw[frame_size];
  bool checksum_ok;
  bool was_corrupt_inject;
};

constexpr int LOG_ENTRY_MAX = 64;


struct DisplayState {
  SensorFrame pre;         
  uint8_t raw[frame_size]; 
  SensorFrame post;        
  bool checksum_ok;
  bool is_corrupt_inject;

  uint16_t history[32]; 
  uint8_t history_len;

  LogEntry log[LOG_ENTRY_MAX];
  int log_count;

  bool paused;
  int speed_ms; 
  uint32_t tick;
};


void ui_run(DisplayState &state, void (*on_tick)(DisplayState &),
            void (*on_corrupt)(DisplayState &));