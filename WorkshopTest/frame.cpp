// ================================================================
//  frame.cpp  --  Sensor Telemetry Frame  (SCAFFOLD)
//  Workshop: Binary Data Representation and Manipulation
//
//  Fill in the body of each function.  Do not change return types
//  or parameter lists.  Every stub already compiles and returns a
//  safe default (0 / false / nothing).
// ================================================================

#include "frame.h"
#include <cstdio>

// ================================================================
//  UTILITIES  -- pre-written, do not modify
// ================================================================

uint8_t to_int(StatusFlag f) { return static_cast<uint8_t>(f); }

void print_hex(const uint8_t *data, uint8_t length) {
  for (uint8_t i = 0; i < length; i++) {
    printf("0x%02X  ", data[i]);
  }
  printf("\n");
}

void print_frame(const SensorFrame &f) {
  static const char *MSG_NAMES[] = {"DATA", "ALERT", "ACK", "PING"};
  const char *msg_name = (f.msg_type < 4) ? MSG_NAMES[f.msg_type] : "???";

  printf("  device_id    : %u\n", f.device_id);
  printf("  msg_type     : %u (%s)\n", f.msg_type, msg_name);
  printf("  sensor_value : %u\n", f.sensor_value);
  printf("  tag          : %.3s\n", f.tag);
  printf("  status       : 0x%02X  [", f.status);
  bool any = false;
  for (uint8_t i = 0; i < flag_count; i++) {
    if (check_flag(f.status, flag_table[i].flag)) {
      if (any)
        printf(" | ");
      printf("%s", flag_table[i].name);
      any = true;
    }
  }
  if (!any)
    printf("none");
  printf("]\n");
}

// ================================================================
//  PHASE 1  --  BIT FLAGS
// ================================================================
//
//  A status byte holds up to 8 independent on/off flags.
//  Each flag occupies exactly one bit position.
//
//  Your tool for each operation:
//    Turn a bit ON   ->  OR   ( | )
//    Read a bit      ->  AND  ( & )
//    Turn a bit OFF  ->  AND  ( & ) with a flipped mask ( ~ )
//    Flip a bit      ->  XOR  ( ^ )
//
//  to_int(flag) gives you the uint8_t value of the flag,
//  e.g. to_int(StatusFlag::DATA_READY) == 0x01

// -- Step 1 -------------------------------------------------------
// Turn a flag ON.  All other bits must stay unchanged.
// Which operator turns a bit on without touching the others?
void set_flag(uint8_t &status, StatusFlag flag) {
  // TODO  (Phase 1, Step 1)
}

// -- Step 2 -------------------------------------------------------
// Return true if the flag bit is currently set, false if not.
// AND the status with the flag value. What does a non-zero result mean?
bool check_flag(uint8_t status, StatusFlag flag) {
  // TODO  (Phase 1, Step 2)
  return false;
}

// -- Step 3 -------------------------------------------------------
// Turn a flag OFF.  All other bits must stay unchanged.
// You need a mask where every bit is 1 except the target bit.
// What operator flips all bits in a value?
void clear_flag(uint8_t &status, StatusFlag flag) {
  // TODO  (Phase 1, Step 3)
}

// -- Step 4 -------------------------------------------------------
// Flip a flag: ON->OFF or OFF->ON.
// Which operator produces 1 when inputs differ, 0 when they match?
void toggle_flag(uint8_t &status, StatusFlag flag) {
  // TODO  (Phase 1, Step 4)
}

// -- Step 5 -------------------------------------------------------
// Count how many bits are currently set in status.
// Loop over all 8 bit positions.
// Hint: (status >> i) & 1  tells you whether bit i is on.
uint8_t count_set_bits(uint8_t status) {
  // TODO  (Phase 1, Step 5)
  return 0;
}

// ================================================================
//  PHASE 2  --  NIBBLE PACKING
// ================================================================
//
//  One byte holds two 4-bit values (nibbles).
//  Byte 0 layout:   [ device_id : 4 bits | msg_type : 4 bits ]
//                     bits 7-4 (upper)     bits 3-0 (lower)
//
//  Masks:
//    0xF0  =  1111 0000  (selects upper nibble)
//    0x0F  =  0000 1111  (selects lower nibble)

// -- Step 1 -------------------------------------------------------
// Pack device_id (upper nibble) and msg_type (lower nibble).
// How do you move device_id into the upper 4 bits?
// How do you make sure msg_type only occupies the lower 4 bits?
uint8_t pack_header(uint8_t device_id, uint8_t msg_type) {
  // TODO  (Phase 2, Step 1)
  return 0;
}

// -- Step 2 -------------------------------------------------------
// Extract the upper nibble (bits 7-4).
// How do you shift those bits down into the lower position?
// Which mask ensures no stray bits remain after the shift?
uint8_t get_upper_nibble(uint8_t byte_val) {
  // TODO  (Phase 2, Step 2)
  return 0;
}

// -- Step 3 -------------------------------------------------------
// Extract the lower nibble (bits 3-0).
// No shift needed; they are already in position.
// Which mask isolates only those 4 bits?
uint8_t get_lower_nibble(uint8_t byte_val) {
  // TODO  (Phase 2, Step 3)
  return 0;
}

// ================================================================
//  PHASE 3  --  16-BIT SPLIT
// ================================================================
//
//  A uint16_t has 16 bits.  The frame has one byte per slot, so
//  the value must be split across two bytes (big-endian: high first).
//
//  Example: 0x04D2
//    high byte  =  bits 15-8  =  0x04
//    low  byte  =  bits  7-0  =  0xD2
//
//  Useful mask: 0xFF = 0000 0000 1111 1111 (keeps only the low byte)

// -- Step 1 -------------------------------------------------------
// Split a 16-bit value into its high byte and low byte.
// How do you isolate the top 8 bits?  The bottom 8 bits?
void split_uint16(uint16_t value, uint8_t &hi, uint8_t &lo) {
  // TODO  (Phase 3, Step 1)
}

// -- Step 2 -------------------------------------------------------
// Reassemble high and low bytes into a 16-bit value.
//
// +---------------------------------------------------------------+
// |  CHALLENGE 3 -- there is a platform bug hiding here.          |
// |                                                               |
// +---------------------------------------------------------------+
//
// How do you move hi into the upper byte of a 16-bit result?
//
// HINT: what TYPE must hi be before you shift it left by 8?
//       Try: static_cast<uint16_t>(hi) << 8
//       Without the cast, uint8_t << 8 is undefined behaviour.
uint16_t join_uint16(uint8_t hi, uint8_t lo) {
  // TODO  (Phase 3, Step 2)
  return 0;
}

// ================================================================
//  PHASE 4  --  ASCII OPERATIONS + TAG
// ================================================================
//
//  Every printable character has a numeric code (0x20-0x7E).
//  In ASCII, bit 5 (0x20) is the only difference between an
//  uppercase and its lowercase counterpart.
//
//     'A' = 0x41 = 0100 0001   bit 5 = 0
//     'a' = 0x61 = 0110 0001   bit 5 = 1
//
//  You already know the operators that set, clear, and flip bits
//  from Phase 1.  Here they are again, on a character byte:
//
//     OR  with 0x20  -> sets bit 5   -> forces lowercase
//     AND with ~0x20 -> clears bit 5 -> forces uppercase
//     XOR with 0x20  -> flips bit 5  -> toggles case

// -- Step 1 -------------------------------------------------------
// Force a printable ASCII byte to uppercase.
// Which operator clears a single bit?  What mask clears bit 5?
// Only modify alphabetic bytes (0x41-0x5A uppercase, 0x61-0x7A lowercase).
// For non-alphabetic bytes, return the value unchanged.
uint8_t to_upper(uint8_t c) {
  // TODO  (Phase 4, Step 1)
  return c;
}

// -- Step 2 -------------------------------------------------------
// Force a printable ASCII byte to lowercase.
// Which operator sets a single bit?  What mask sets bit 5?
// Only modify alphabetic bytes.
uint8_t to_lower(uint8_t c) {
  // TODO  (Phase 4, Step 2)
  return c;
}

// -- Step 3 -------------------------------------------------------
// Copy 3 characters from tag[] into out[0..2] as raw bytes.
// A char and a uint8_t hold exactly the same bits.
// Assign each character with a static_cast<uint8_t>.
void pack_tag(const char *tag, uint8_t *out) {
  // TODO  (Phase 4, Step 3)
}

// -- Step 4 -------------------------------------------------------
// Copy 3 bytes from in[0..2] back into tag[0..2] as chars.
// Remember: tag[3] must be '\0' so printf can safely print it.
void unpack_tag(const uint8_t *in, char *tag) {
  // TODO  (Phase 4, Step 4)
}

// ================================================================
//  PHASE 5  --  FULL FRAME
// ================================================================
//
//  All five operations from Phases 1-4 come together here.
//  encode() fills all 8 bytes.  decode() reverses it.
//  Byte 7 is an XOR checksum: XOR bytes 0-6 together.
//  Verification: XOR all 8 bytes -> must equal 0x00.
//
//
//  This means you can verify a frame by XORing all 8 bytes 

// -- Step 1 -------------------------------------------------------
// XOR all 'length' bytes starting at data[0].
// Start with accumulator = 0x00 and XOR each byte into it.
uint8_t compute_checksum(const uint8_t *data, uint8_t length) {
  // TODO  (Phase 5, Step 1)
  return 0;
}

// -- Step 2 -------------------------------------------------------
// Encode a SensorFrame into frame_size bytes in out[].
// Call the functions you already wrote, one per field.
// The checksum goes last (it covers bytes 0-6).
//
// Byte layout:
//   out[0]       = pack_header(...)
//   out[1],out[2] = split_uint16(...)   -- pass &out[1] to write there
//   out[3..5]    = pack_tag(...)        -- pass &out[3] to write there
//   out[6]       = status
//   out[7]       = compute_checksum(out, 7)
//
// NOTE: &out[1] means "address of element 1": a pointer into
//       the array starting at that position.
void encode(const SensorFrame &f, uint8_t *out) {
  // TODO  (Phase 5, Step 2)
}

// -- Step 3 -------------------------------------------------------
// Decode frame_size bytes from in[] back into a SensorFrame.
//
// --- Step A: verify checksum ---
//   XOR bytes 0-6 and compare to in[7].
//   If they do not match, return false immediately.
//
// --- Step B: unpack each field ---
//   Call get_upper_nibble / get_lower_nibble for the header.
//   Call join_uint16 for the sensor value.
//   Call unpack_tag for the ASCII tag.
//   Copy in[6] into status directly.
//
// --- Step C: return true ---
bool decode(const uint8_t *in, SensorFrame &f) {
  // TODO  (Phase 5, Step 3)
  return false;
}
