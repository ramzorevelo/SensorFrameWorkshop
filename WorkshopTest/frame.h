#pragma once
// ================================================================
//  frame.h  --  Sensor Telemetry Frame
//  Workshop: Binary Data Representation and Manipulation
// ================================================================

#include <cstdint>

// ----------------------------------------------------------------
//  FRAME SIZE
// ----------------------------------------------------------------
constexpr uint8_t frame_size = 8;

// ----------------------------------------------------------------
//  STATUS FLAGS
//
//     bit:   7   6   5   4   3   2   1   0
//  -------+---+---+---+---+---+---+---+---+
//  0x01   | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |  DATA_READY
//  0x02   | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |  BATTERY_LOW
//  0x04   | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |  THRESHOLD_EXCEEDED
//  0x08   | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 |  CALIBRATING
//  0x10   | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |  ERROR
// ----------------------------------------------------------------
enum class StatusFlag : uint8_t {
    DATA_READY         = (1 << 0),   // 0x01
    BATTERY_LOW        = (1 << 1),   // 0x02
    THRESHOLD_EXCEEDED = (1 << 2),   // 0x04
    CALIBRATING        = (1 << 3),   // 0x08
    ERROR              = (1 << 4),   // 0x10
};

struct FlagInfo {
    StatusFlag  flag;
    const char* name;
};

constexpr FlagInfo flag_table[] = {
    { StatusFlag::DATA_READY,         "DATA_READY"         },
    { StatusFlag::BATTERY_LOW,        "BATTERY_LOW"        },
    { StatusFlag::THRESHOLD_EXCEEDED, "THRESHOLD_EXCEEDED" },
    { StatusFlag::CALIBRATING,        "CALIBRATING"        },
    { StatusFlag::ERROR,              "ERROR"              },
};
constexpr uint8_t flag_count = 5;

// ----------------------------------------------------------------
//  SENSOR FRAME
//
//  Byte  0      1      2      3      4      5      6      7
//       +------+------+------+------+------+------+------+------+
//       | hdr  | s_hi | s_lo | tag0 | tag1 | tag2 | stat | csum |
//       +------+------+------+------+------+------+------+------+
//         ^^^^    ^^^^^^^^^^    ^^^^^^^^^^^^^    ^^^^    ^^^^
//         |  |    16-bit value  3-char ASCII      |       |
//         |  +-- msg_type (lower nibble)           |       +-- XOR checksum
//         +------ device_id (upper nibble)         +-- status flags
// ----------------------------------------------------------------
struct SensorFrame {
    uint8_t  device_id;     // 0-15   -> packed into upper nibble of byte 0
    uint8_t  msg_type;      // 0-15   -> packed into lower nibble of byte 0
    uint16_t sensor_value;  // 0-65535 -> bytes 1-2, big-endian (hi first)
    char     tag[4];        // 3 printable ASCII chars + '\0' -> bytes 3-5
    uint8_t  status;        // bitmask of StatusFlag values -> byte 6
    //                         byte 7: XOR checksum, computed by encode()
};

constexpr uint8_t msg_data  = 0;
constexpr uint8_t msg_alert = 1;
constexpr uint8_t msg_ack   = 2;
constexpr uint8_t msg_ping  = 3;

// ----------------------------------------------------------------
//  ASCII CASE MANIPULATION  (Phase 4)
//
//  In the ASCII table, uppercase and lowercase letters differ by
//  exactly one bit: bit 5 (value 0x20 = 32).
//
//     'A' = 0x41 = 0100 0001   (bit 5 = 0)
//     'a' = 0x61 = 0110 0001   (bit 5 = 1)
//
//  This is true for all 26 letters.  The pattern is intentional.
//
//  The same operators you used in Phase 1 (OR, AND+NOT, XOR) apply
//  here, just on a character byte instead of a status byte.
//
//    OR  0x20  -> sets bit 5   -> forces lowercase
//    AND ~0x20 -> clears bit 5 -> forces uppercase
//    XOR 0x20  -> flips bit 5  -> toggles case
// ----------------------------------------------------------------

// ----------------------------------------------------------------
//  FUNCTION DECLARATIONS
// ----------------------------------------------------------------

// Utilities  (pre-written in frame.cpp)
void    print_hex  (const uint8_t* data, uint8_t length);
void    print_frame(const SensorFrame& f);
uint8_t to_int     (StatusFlag f);

// Phase 1  -- Bit flags
void    set_flag       (uint8_t& status, StatusFlag flag);
bool    check_flag     (uint8_t  status, StatusFlag flag);
void    clear_flag     (uint8_t& status, StatusFlag flag);
void    toggle_flag    (uint8_t& status, StatusFlag flag);
uint8_t count_set_bits (uint8_t  status);   // Step 5 -- moved from stretch

// Phase 2  -- Nibble packing
uint8_t pack_header     (uint8_t device_id, uint8_t msg_type);
uint8_t get_upper_nibble(uint8_t byte_val);
uint8_t get_lower_nibble(uint8_t byte_val);

// Phase 3  -- 16-bit split
void     split_uint16(uint16_t value, uint8_t& hi, uint8_t& lo);
uint16_t join_uint16 (uint8_t hi, uint8_t lo);

// Phase 4  -- ASCII operations + tag
uint8_t to_upper   (uint8_t c);
uint8_t to_lower   (uint8_t c);
void    pack_tag   (const char*    tag, uint8_t* out);
void    unpack_tag (const uint8_t* in,  char*    tag);

// Phase 5  -- Full frame
uint8_t compute_checksum(const uint8_t* data, uint8_t length);
void    encode(const SensorFrame& f, uint8_t* out);   // out must be frame_size bytes
bool    decode(const uint8_t* in,  SensorFrame& f);   // false = bad checksum
