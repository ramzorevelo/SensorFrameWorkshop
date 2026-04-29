// ================================================================
//  main.cpp  --  Student Test Harness  (SCAFFOLD)
//  Workshop: Binary Data Representation and Manipulation
//
//  HOW TO USE:
//    1. Complete the functions for a phase in frame.cpp.
//    2. Set the matching bool below to true.
//    3. Build (Ctrl+Shift+B) and Run (Ctrl+F5).
//    4. Verify your output matches the expected output in the comments.
//    5. Move to the next phase.
//
//  Each bool activates that phase's test block.
//  Set them one at a time -- do not skip ahead.
// ================================================================

#include "frame.h"
#include <cstdio>

// ----------------------------------------------------------------
//  PHASE ACTIVATION  -- change false -> true as you complete each phase
// ----------------------------------------------------------------
static const bool run_phase1 = false;
static const bool run_challenge1 = false; // unlock after Phase 1
static const bool run_phase2 = false;
static const bool run_challenge2 = false; // unlock after Phase 2
static const bool run_phase3 = false;
static const bool run_phase4 = false;
static const bool run_phase5 = false;
static const bool run_corrupt_test = false; // unlock after Phase 5

int main() {

  // ============================================================
  //  STARTUP  (pre-written -- run this first)
  //
  //  Expected output:
  //    [startup] empty frame:
  //    0x00  0x00  0x00  0x00  0x00  0x00  0x00  0x00
  // ============================================================
  uint8_t raw[frame_size] = {0};
  printf("[startup] empty frame:\n");
  print_hex(raw, frame_size);
  printf("\n");

  // ============================================================
  //  PHASE 1  --  BIT FLAGS
  //
  //  Expected output:
  //    === Phase 1: Bit Flags ===
  //    Initial status:             0x00
  //    Set DATA_READY:             0x01
  //    Set BATTERY_LOW:            0x03
  //    Check DATA_READY (want 1):  1
  //    Check ERROR (want 0):       0
  //    Clear DATA_READY:           0x02
  //    Toggle BATTERY_LOW:         0x00
  //    count_set_bits(0x03):       2
  //    count_set_bits(0x00):       0
  //    count_set_bits(0xFF):       8
  // ============================================================
  if (run_phase1) {
    printf("=== Phase 1: Bit Flags ===\n");

    uint8_t status = 0x00;
    printf("Initial status:             0x%02X\n", status);

    set_flag(status, StatusFlag::DATA_READY);
    printf("Set DATA_READY:             0x%02X\n", status);

    set_flag(status, StatusFlag::BATTERY_LOW);
    printf("Set BATTERY_LOW:            0x%02X\n", status);

    printf("Check DATA_READY (want 1):  %d\n",
           check_flag(status, StatusFlag::DATA_READY));
    printf("Check ERROR (want 0):       %d\n",
           check_flag(status, StatusFlag::ERROR));

    clear_flag(status, StatusFlag::DATA_READY);
    printf("Clear DATA_READY:           0x%02X\n", status);

    toggle_flag(status, StatusFlag::BATTERY_LOW);
    printf("Toggle BATTERY_LOW:         0x%02X\n", status);

    printf("count_set_bits(0x03):       %d\n", count_set_bits(0x03));
    printf("count_set_bits(0x00):       %d\n", count_set_bits(0x00));
    printf("count_set_bits(0xFF):       %d\n", count_set_bits(0xFF));

    printf("\n");
  }

  // ============================================================
  //  CHALLENGE 1  --  OPERATOR PRECEDENCE
  //
  //  The if-statement below compiles without errors or warnings
  //  but always takes the WRONG branch.
  //
  //  s = 0x05 (bits 0 and 2 set -- bit 1 is NOT set)
  //  Expected: "BATTERY_LOW is clear"
  //  Actual:   "BATTERY_LOW is set"   <-- always prints, shouldn't
  //
  //  Fix the condition.  Then explain to your neighbour what went wrong.
  //  Hint: what is the precedence of == vs &?
  // ============================================================
  if (run_challenge1) {
    uint8_t s = 0x05;
    printf("--- Challenge 1 ---\n");
    if (s & (1 << 1) == 0)              // <-- bug on this line
      printf("BATTERY_LOW is clear\n"); // should print, doesn't
    else
      printf("BATTERY_LOW is set\n"); // always prints, shouldn't
    printf("\n");
  }

  // ============================================================
  //  PHASE 2  --  NIBBLE PACKING
  //
  //  Expected output:
  //    === Phase 2: Header Byte ===
  //    pack_header(5, 2):    0x52
  //    get_upper_nibble:     5
  //    get_lower_nibble:     2
  // ============================================================
  if (run_phase2) {
    printf("=== Phase 2: Header Byte ===\n");

    uint8_t header = pack_header(5, 2);
    printf("pack_header(5, 2):    0x%02X\n", header);
    printf("get_upper_nibble:     %d\n", get_upper_nibble(header));
    printf("get_lower_nibble:     %d\n", get_lower_nibble(header));

    printf("\n");
  }

  // ============================================================
  //  CHALLENGE 2  --  DIRTY BITS
  //
  //  header = 0x52  (device_id=5, msg_type=2).
  //  We want to update device_id to 9, keeping msg_type=2.
  //
  //  Expected after correct update: 0x92
  //  Actual with |= only:           0xD2   (old bits bleed through)
  //
  //  After seeing the wrong result, write the correct fix below it:
  //  clear the upper nibble first, then OR the new value in.
  // ============================================================
  if (run_challenge2) {
    uint8_t h = pack_header(5, 2); // 0x52
    printf("--- Challenge 2 ---\n");
    printf("Starting header:          0x%02X\n", h);

    uint8_t new_id = 9;
    h |= static_cast<uint8_t>(new_id << 4);
    printf("After bad update (|=):    0x%02X  (expected 0x92)\n", h);

    // Fix: clear upper nibble first, then OR
    h = pack_header(5, 2);
    h = static_cast<uint8_t>((h & 0x0F) | (new_id << 4));
    printf("After good update:        0x%02X  (expected 0x92)\n", h);

    printf("\n");
  }

  // ============================================================
  //  PHASE 3  --  16-BIT SPLIT
  //
  //  Expected output:
  //    === Phase 3: 16-bit Split ===
  //    sensor_value = 1234 (0x04D2)
  //    split -> hi: 0x04   lo: 0xD2
  //    join  -> 1234
  //    Round-trip: PASS
  // ============================================================
  if (run_phase3) {
    printf("=== Phase 3: 16-bit Split ===\n");

    uint16_t sensor_value = 1234;
    printf("sensor_value = %d (0x%04X)\n", sensor_value, sensor_value);

    uint8_t hi = 0, lo = 0;
    split_uint16(sensor_value, hi, lo);
    printf("split -> hi: 0x%02X   lo: 0x%02X\n", hi, lo);

    uint16_t rejoined = join_uint16(hi, lo);
    printf("join -> %d\n", rejoined);
    printf("Round-trip: %s\n", (rejoined == sensor_value) ? "PASS" : "FAIL");

    printf("\n");
  }

  // ============================================================
  //  PHASE 4  --  ASCII OPERATIONS + TAG
  //
  //  BEFORE WRITING CODE: decode this mystery sequence by hand
  //  using your ASCII table.  Write the characters in the blanks.
  //
  //    0x43  0x70  0x45  ->  ___  ___  ___
  //    0x53  0x45  0x4E  ->  ___  ___  ___
  //
  //
  //  Expected output:
  //    === Phase 4: ASCII Operations ===
  //    Mystery 1:  CpE
  //    Mystery 2:  SEN
  //    to_upper('a' = 0x61): 0x41 = 'A'  (cleared bit 5)
  //    to_lower('Z' = 0x5A): 0x7A = 'z'  (set bit 5)
  //    XOR 0x20 toggles: 0x73 ^ 0x20 = 0x53  ('s' -> 'S')
  //    pack_tag("SEN"):   0x53  0x45  0x4E
  //    unpack_tag:        SEN
  // ============================================================
  if (run_phase4) {
    printf("=== Phase 4: ASCII Operations ===\n");

    // Mystery decode
    uint8_t m1[] = {0x43, 0x70, 0x45};
    uint8_t m2[] = {0x53, 0x45, 0x4E};
    char t1[4] = {0}, t2[4] = {0};
    unpack_tag(m1, t1);
    unpack_tag(m2, t2);
    printf("Mystery 1:  %s\n", t1);
    printf("Mystery 2:  %s\n", t2);

    // to_upper / to_lower
    uint8_t a = 'a'; // 0x61
    uint8_t Z = 'Z'; // 0x5A
    uint8_t s = 's'; // 0x73
    printf("to_upper('a' = 0x%02X): 0x%02X = '%c'  (cleared bit 5)\n", a,
           to_upper(a), to_upper(a));
    printf("to_lower('Z' = 0x%02X): 0x%02X = '%c'  (set bit 5)\n", Z,
           to_lower(Z), to_lower(Z));
    printf("XOR 0x20 toggles: 0x%02X ^ 0x20 = 0x%02X  ('%c' -> '%c')\n", s,
           s ^ 0x20, (char)s, (char)(s ^ 0x20));

    // pack / unpack tag
    uint8_t tag_bytes[3] = {0};
    pack_tag("SEN", tag_bytes);
    printf("pack_tag(\"SEN\"):   ");
    print_hex(tag_bytes, 3);

    char tag_out[4] = {0};
    unpack_tag(tag_bytes, tag_out);
    printf("unpack_tag:        %s\n", tag_out);

    printf("\n");
  }

  // ============================================================
  //  PHASE 5  --  FULL FRAME
  //
  //  Expected output:
  //    === Phase 5: Full Frame ===
  //    Encoded:
  //    0x52  0x04  0xD2  0x53  0x45  0x4E  0x03  0xDF
  //
  //    XOR all 8 bytes: 0x00  (PASS)
  //    WHY: checksum ^ (byte0^...^byte6) = 0 because x^x = 0
  //
  //    Decoded:
  //      device_id    : 5
  //      msg_type     : 2 (DATA)
  //      sensor_value : 1234
  //      tag          : SEN
  //      status       : 0x03  [DATA_READY | BATTERY_LOW]
  //    Round-trip: PASS
  // ============================================================
  if (run_phase5) {
    printf("=== Phase 5: Full Frame ===\n");

    SensorFrame f;
    f.device_id = 5;
    f.msg_type = 2;
    f.sensor_value = 1234;
    f.tag[0] = 'S';
    f.tag[1] = 'E';
    f.tag[2] = 'N';
    f.tag[3] = '\0';
    f.status = 0x00;
    set_flag(f.status, StatusFlag::DATA_READY);
    set_flag(f.status, StatusFlag::BATTERY_LOW);

    uint8_t encoded[frame_size] = {0};
    encode(f, encoded);
    printf("Encoded:\n");
    print_hex(encoded, frame_size);
    printf("\n");

    // XOR all 8 bytes -- a valid frame always gives 0x00.
    // WHY: checksum = b0^b1^...^b6
    //      b0^b1^...^b6^checksum = 0x00  (each value cancels itself)
    uint8_t xor_verify = 0x00;
    for (int i = 0; i < frame_size; i++)
      xor_verify ^= encoded[i];
    printf("XOR all 8 bytes: 0x%02X  (%s)\n", xor_verify,
           (xor_verify == 0x00) ? "PASS" : "FAIL");
    printf("WHY: checksum ^ (b0^...^b6) = 0  because x ^ x = 0\n");
    printf("\n");

    SensorFrame decoded = {};
    bool ok = decode(encoded, decoded);
    printf("Decoded:\n");
    print_frame(decoded);
    printf("\n");

    bool match = ok && decoded.device_id == f.device_id &&
                 decoded.msg_type == f.msg_type &&
                 decoded.sensor_value == f.sensor_value &&
                 decoded.tag[0] == f.tag[0] && decoded.tag[1] == f.tag[1] &&
                 decoded.tag[2] == f.tag[2] && decoded.status == f.status;
    printf("Round-trip: %s\n", match ? "PASS" : "FAIL");
    printf("\n");
  }

  // ============================================================
  //  CORRUPT FRAME TEST
  //  Unlock after Phase 5.  Your checksum should catch this.
  //
  //  We use XOR to corrupt exactly one bit -- the same operator
  //  the checksum uses to detect it.
  //
  //  Expected output:
  //    === Corrupt Frame Test ===
  //    Original byte 2: 0xD2
  //    Corrupted byte 2 (XOR 0xFF): 0x2D
  //    decode result: FAIL  (checksum caught the corruption -- good)
  // ============================================================
  if (run_corrupt_test) {
    printf("=== Corrupt Frame Test ===\n");

    // Re-encode the Phase 5 frame
    SensorFrame f;
    f.device_id = 5;
    f.msg_type = 2;
    f.sensor_value = 1234;
    f.tag[0] = 'S';
    f.tag[1] = 'E';
    f.tag[2] = 'N';
    f.tag[3] = '\0';
    f.status = 0x00;
    set_flag(f.status, StatusFlag::DATA_READY);
    set_flag(f.status, StatusFlag::BATTERY_LOW);

    uint8_t corrupted[frame_size] = {0};
    encode(f, corrupted);

    // Flip all bits in byte 2 (sensor lo) using XOR
    printf("Original byte 2:              0x%02X\n", corrupted[2]);
    corrupted[2] ^= 0xFF;
    printf("Corrupted byte 2 (XOR 0xFF):  0x%02X\n", corrupted[2]);

    SensorFrame bad = {};
    bool caught = !decode(corrupted, bad);
    printf("decode result: %s  (checksum caught the corruption -- %s)\n",
           caught ? "FAIL" : "PASS",
           caught ? "good" : "BUG -- checksum missed it");

    printf("\n");
  }

  return 0;
}
