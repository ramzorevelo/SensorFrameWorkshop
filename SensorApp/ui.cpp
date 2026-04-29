// ================================================================
//  ui.cpp  --  Windows Console Display Layer  (BUFFERED VERSION)
//  Workshop: Binary Data Representation and Manipulation
//
//  Uses a CHAR_INFO back-buffer for fast, flicker-free rendering.
//  All drawing functions write into the buffer; draw_all() sends
//  the whole buffer to the console with one API call.
//  No third-party libraries required (<windows.h> + <conio.h>).
// ================================================================

#include "ui.h"
#include <conio.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <windows.h>
#ifdef ERROR
#undef ERROR
#endif

static constexpr int CON_W = 110;
static constexpr int CON_H = 28;

static constexpr int P1_X = 0;
static constexpr int P1_W = 28;
static constexpr int DIV1 = 28;
static constexpr int P2_X = 29;
static constexpr int P2_W = 40;
static constexpr int DIV2 = 69;
static constexpr int P3_X = 70;
static constexpr int P3_W = 40;

static constexpr int ROW_TITLE = 0;
static constexpr int ROW_SEP1 = 1;
static constexpr int ROW_PANELS = 2;
static constexpr int ROW_SEP2 = 17;
static constexpr int ROW_LOG_HDR = 18;
static constexpr int ROW_LOG_SEP = 19;
static constexpr int ROW_LOG = 20; 
static constexpr int ROW_HELP_SEP = 24;
static constexpr int ROW_HELP = 25;
static constexpr int ROW_PANELS_END = ROW_SEP2;


static constexpr WORD CLR_NORMAL = 7;
static constexpr WORD CLR_DIM = 8;
static constexpr WORD CLR_BRIGHT = 15;
static constexpr WORD CLR_YELLOW = 14;
static constexpr WORD CLR_CYAN = 11;
static constexpr WORD CLR_GREEN = 10;
static constexpr WORD CLR_RED = 12;
static constexpr WORD CLR_MAGENTA = 13;
static constexpr WORD CLR_BLUE = 9;


static HANDLE hcon;
static CHAR_INFO g_screen[CON_H][CON_W];
static COORD g_bufSize = {CON_W, CON_H};
static COORD g_bufCoord = {0, 0};
static SMALL_RECT g_writeRegion = {0, 0, CON_W - 1, CON_H - 1};

static WORD g_currentAttr = CLR_NORMAL;
static int g_cursorX = 0;
static int g_cursorY = 0;

static void v_goto(int x, int y) {
  g_cursorX = x;
  g_cursorY = y;
}

static void v_set_color(WORD attr) { g_currentAttr = attr; }

static void v_putc(char c) {
  if (g_cursorX >= 0 && g_cursorX < CON_W && g_cursorY >= 0 &&
      g_cursorY < CON_H) {
    g_screen[g_cursorY][g_cursorX].Char.AsciiChar = c;
    g_screen[g_cursorY][g_cursorX].Attributes = g_currentAttr;
  }
  g_cursorX++;
}

static void v_fputs(const char *s, int max_chars = -1) {
  if (!s)
    return;
  int i = 0;
  while (s[i] && (max_chars < 0 || i < max_chars)) {
    v_putc(s[i]);
    i++;
  }
}

static void v_printf(int max_chars, const char *fmt, ...) {
  char buf[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  v_fputs(buf, max_chars);
}

static void pat(int x, int y, WORD color, int width, const char *fmt, ...) {
  v_goto(x, y);
  v_set_color(color);

  char buf[256] = {};
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  int len = static_cast<int>(strlen(buf));

  if (width > 0) {
    int to_print = len < width ? len : width;
    v_fputs(buf, to_print);

    for (int i = len; i < width; i++)
      v_putc(' ');
  } else {
    v_fputs(buf); 
  }
}

static void draw_hline(int row) {
  v_goto(0, row);
  v_set_color(CLR_DIM);
  for (int i = 0; i < CON_W; i++)
    v_putc('-');
}

static void draw_dividers(int row) {
  pat(DIV1, row, CLR_DIM, 1, "|");
  pat(DIV2, row, CLR_DIM, 1, "|");
}

static void byte_cell(WORD color, uint8_t val) {
  v_set_color(CLR_DIM);
  v_putc('[');
  v_set_color(color);
  v_printf(2, "%02X", val);
  v_set_color(CLR_DIM);
  v_putc(']');
}

static const char *SPARK_CHARS[9] = {".", ".", "_", "_", "-",
                                     "=", "+", "*", "#"};

static void draw_sparkline(int x, int y, const uint16_t *hist, uint8_t len,
                           uint16_t lo, uint16_t hi) {
  v_goto(x, y);
  v_set_color(CLR_CYAN);
  uint16_t range = (hi > lo) ? static_cast<uint16_t>(hi - lo) : 1;
  constexpr int MAX_COLS = 24;
  for (int i = 0; i < MAX_COLS; i++) {
    if (i < len) {
      int idx =
          static_cast<int>((static_cast<float>(hist[i] - lo) / range) * 8.0f);
      if (idx < 0)
        idx = 0;
      if (idx > 8)
        idx = 8;
      v_fputs(SPARK_CHARS[idx]);
    } else {
      v_putc(' ');
    }
  }
}

static void flag_row(int panel_x, int panel_w, int row, const char *name,
                     bool on) {
  pat(panel_x, row, CLR_DIM, 22, "  %-20s", name);
  pat(panel_x + 22, row, on ? CLR_GREEN : CLR_DIM, panel_w - 22,
      on ? "ON " : "-- ");
}


static void draw_panel1(const DisplayState &ds) {
  const SensorFrame &f = ds.pre;
  static const char *MNAMES[] = {"DATA", "ALERT", "ACK", "PING"};
  const char *mn = (f.msg_type < 4) ? MNAMES[f.msg_type] : "???";

  int r = ROW_PANELS;

  pat(P1_X, r++, CLR_YELLOW, P1_W, "  SENSOR STATE");
  pat(P1_X, r++, CLR_DIM, P1_W, "");

  pat(P1_X, r, CLR_DIM, 16, "  device_id   :");
  pat(P1_X + 16, r++, CLR_CYAN, P1_W - 16, " %u", f.device_id);

  pat(P1_X, r, CLR_DIM, 16, "  msg_type    :");
  pat(P1_X + 16, r++, CLR_CYAN, P1_W - 16, " %u (%s)", f.msg_type, mn);

  pat(P1_X, r, CLR_DIM, 16, "  sensor_val  :");
  pat(P1_X + 16, r++, CLR_CYAN, P1_W - 16, " %u", f.sensor_value);

  pat(P1_X, r, CLR_DIM, 16, "  tag         :");
  pat(P1_X + 16, r++, CLR_CYAN, P1_W - 16, " %.3s", f.tag);

  pat(P1_X, r, CLR_DIM, 16, "  status      :");
  pat(P1_X + 16, r++, CLR_YELLOW, P1_W - 16, " 0x%02X", f.status);

  pat(P1_X, r++, CLR_DIM, P1_W, "");

  static const struct {
    StatusFlag flag;
    const char *name;
  } FL[] = {
      {StatusFlag::DATA_READY, "DATA_READY"},
      {StatusFlag::BATTERY_LOW, "BATTERY_LOW"},
      {StatusFlag::THRESHOLD_EXCEEDED, "THRESHOLD_EXC"},
      {StatusFlag::CALIBRATING, "CALIBRATING"},
      {StatusFlag::ERROR, "ERROR"},
  };
  for (auto &fi : FL)
    flag_row(P1_X, P1_W, r++, fi.name,
             (f.status & static_cast<uint8_t>(fi.flag)) != 0);

  pat(P1_X, r++, CLR_DIM, P1_W, "  trend:");
  draw_sparkline(P1_X + 2, r++, ds.history, ds.history_len, 200, 900);

  while (r < ROW_PANELS_END)
    pat(P1_X, r++, CLR_DIM, P1_W, "");
}

static void draw_panel2(const DisplayState &ds) {
  const uint8_t *b = ds.raw;
  bool ok = ds.checksum_ok;

  WORD c_hdr = CLR_MAGENTA;
  WORD c_val = CLR_CYAN;
  WORD c_tag = CLR_GREEN;
  WORD c_stat = CLR_YELLOW;
  WORD c_csum = ok ? CLR_BLUE : CLR_RED;

  int r = ROW_PANELS;

  pat(P2_X, r++, CLR_YELLOW, P2_W, "  WIRE  (8 bytes)");

  // raw byte row
  v_goto(P2_X + 2, r++);
  byte_cell(c_hdr, b[0]);
  byte_cell(c_val, b[1]);
  byte_cell(c_val, b[2]);
  byte_cell(c_tag, b[3]);
  byte_cell(c_tag, b[4]);
  byte_cell(c_tag, b[5]);
  byte_cell(c_stat, b[6]);
  byte_cell(c_csum, b[7]);

  pat(P2_X + 2 + 32, r - 1, CLR_DIM, P2_W - 34, "");

  pat(P2_X, r++, CLR_DIM, P2_W, "");

  // byte breakdown
  uint8_t upper = (b[0] >> 4) & 0x0F;
  uint8_t lower = b[0] & 0x0F;

  // b0
  pat(P2_X, r, CLR_DIM, 10, "  b0  hdr");
  v_goto(P2_X + 10, r);
  byte_cell(c_hdr, b[0]);
  v_printf(-1, "  dev=%u  msg=%u", upper, lower);
  pat(P2_X + 10 + 4 + 14, r, CLR_DIM, P2_W - (10 + 4 + 14), "");
  r++;

  // b1-2
  pat(P2_X, r, CLR_DIM, 10, "  b1-2 val");
  v_goto(P2_X + 10, r);
  byte_cell(c_val, b[1]);
  byte_cell(c_val, b[2]);
  uint16_t sv =
      static_cast<uint16_t>((static_cast<uint16_t>(b[1]) << 8) | b[2]);
  v_printf(-1, "  %u (0x%04X)", sv, sv);
  pat(P2_X + 10 + 8 + 16, r, CLR_DIM, P2_W - (10 + 8 + 16), "");
  r++;

  // b3-5
  pat(P2_X, r, CLR_DIM, 10, "  b3-5 tag");
  v_goto(P2_X + 10, r);
  byte_cell(c_tag, b[3]);
  byte_cell(c_tag, b[4]);
  byte_cell(c_tag, b[5]);
  char tag_str[4] = {(char)b[3], (char)b[4], (char)b[5], '\0'};
  v_printf(-1, "  \"%s\"", tag_str);
  int remaining = P2_W - (g_cursorX - P2_X);
  pat(g_cursorX, r, CLR_DIM, remaining, "");
  r++;

  // b6
  pat(P2_X, r, CLR_DIM, 10, "  b6  stat");
  v_goto(P2_X + 10, r);
  byte_cell(c_stat, b[6]);
  v_printf(-1, "  status flags");
  pat(P2_X + 10 + 4 + 14, r, CLR_DIM, P2_W - (10 + 4 + 14), "");
  r++;

  // b7
  pat(P2_X, r, CLR_DIM, 10, "  b7  csum");
  v_goto(P2_X + 10, r);
  byte_cell(c_csum, b[7]);
  pat(P2_X + 14, r, c_csum, 20, ok ? "  VALID" : "  BAD -- mismatch");
  r++;

  pat(P2_X, r++, CLR_DIM, P2_W, "");

  if (ds.is_corrupt_inject) {
    pat(P2_X, r++, CLR_RED, P2_W, "  *** CORRUPT INJECT ***");
    pat(P2_X, r++, CLR_RED, P2_W, "  b2 XOR'd with 0xFF");
    pat(P2_X, r++, CLR_RED, P2_W, "  (same operator as checksum)");
  } else {
    pat(P2_X, r++, CLR_DIM, P2_W, "");
    pat(P2_X, r++, CLR_DIM, P2_W, "");
    pat(P2_X, r++, CLR_DIM, P2_W, "");
  }

  while (r < ROW_PANELS_END)
    pat(P2_X, r++, CLR_DIM, P2_W, "");
}


static void draw_panel3(const DisplayState &ds) {
  static const char *MNAMES[] = {"DATA", "ALERT", "ACK", "PING"};
  int r = ROW_PANELS;

  pat(P3_X, r++, CLR_YELLOW, P3_W, "  DECODED");
  pat(P3_X, r++, CLR_DIM, P3_W, "");

  if (!ds.checksum_ok) {
    pat(P3_X, r++, CLR_DIM, P3_W, "");
    pat(P3_X, r++, CLR_RED, P3_W, "  CHECKSUM FAILED");
    pat(P3_X, r++, CLR_RED, P3_W, "  decode() returned false");
    pat(P3_X, r++, CLR_RED, P3_W, "  frame rejected");
    pat(P3_X, r++, CLR_DIM, P3_W, "");
    pat(P3_X, r++, CLR_NORMAL, P3_W, "  This is correct.");
    pat(P3_X, r++, CLR_NORMAL, P3_W, "  Your checksum caught it.");
    while (r < ROW_PANELS_END)
      pat(P3_X, r++, CLR_DIM, P3_W, "");
    return;
  }

  const SensorFrame &f = ds.post;
  const char *mn = (f.msg_type < 4) ? MNAMES[f.msg_type] : "???";

  pat(P3_X, r, CLR_DIM, 16, "  device_id   :");
  pat(P3_X + 16, r++, CLR_CYAN, P3_W - 16, " %u", f.device_id);

  pat(P3_X, r, CLR_DIM, 16, "  msg_type    :");
  pat(P3_X + 16, r++, CLR_CYAN, P3_W - 16, " %u (%s)", f.msg_type, mn);

  pat(P3_X, r, CLR_DIM, 16, "  sensor_val  :");
  pat(P3_X + 16, r++, CLR_CYAN, P3_W - 16, " %u", f.sensor_value);

  pat(P3_X, r, CLR_DIM, 16, "  tag         :");
  pat(P3_X + 16, r++, CLR_CYAN, P3_W - 16, " %.3s", f.tag);

  pat(P3_X, r, CLR_DIM, 16, "  status      :");
  pat(P3_X + 16, r++, CLR_YELLOW, P3_W - 16, " 0x%02X", f.status);

  pat(P3_X, r++, CLR_DIM, P3_W, "");

  static const struct {
    StatusFlag flag;
    const char *name;
  } FL[] = {
      {StatusFlag::DATA_READY, "DATA_READY"},
      {StatusFlag::BATTERY_LOW, "BATTERY_LOW"},
      {StatusFlag::THRESHOLD_EXCEEDED, "THRESHOLD_EXC"},
      {StatusFlag::CALIBRATING, "CALIBRATING"},
      {StatusFlag::ERROR, "ERROR"},
  };
  for (auto &fi : FL)
    flag_row(P3_X, P3_W, r++, fi.name,
             (f.status & static_cast<uint8_t>(fi.flag)) != 0);

  pat(P3_X, r++, CLR_DIM, P3_W, "");
  pat(P3_X, r++, CLR_GREEN, P3_W, "  CHECKSUM: PASS");

  while (r < ROW_PANELS_END)
    pat(P3_X, r++, CLR_DIM, P3_W, "");
}


static void draw_title(const DisplayState &ds, int draw_ms) {
  v_goto(0, ROW_TITLE);
  v_set_color(CLR_YELLOW);
  v_fputs("  SENSOR FRAME MONITOR");
  v_set_color(CLR_DIM);
  v_fputs("   tick: ");
  v_set_color(CLR_CYAN);
  v_printf(6, "%-6u", ds.tick);
  v_set_color(CLR_DIM);
  v_fputs("   speed: ");
  v_set_color(CLR_CYAN);
  v_printf(6, "%4d ms", ds.speed_ms);
  v_set_color(CLR_DIM);
  v_fputs("   draw: ");
  v_set_color(CLR_CYAN);
  v_printf(4, "%3d ms", draw_ms);
  v_set_color(CLR_DIM);
  v_fputs("   status: ");
  if (ds.paused) {
    v_set_color(CLR_YELLOW);
    v_fputs("PAUSED ");
  } else {
    v_set_color(CLR_GREEN);
    v_fputs("running");
  }

  for (int i = g_cursorX; i < CON_W; i++)
    v_putc(' ');
}


static void draw_log(const DisplayState &ds) {
  int start = (ds.log_count > 4) ? ds.log_count - 4 : 0;
  for (int i = 0; i < 4; i++) {
    int row = ROW_LOG + i;
    int idx = start + i;
    if (idx >= ds.log_count) {
      pat(0, row, CLR_DIM, CON_W, "");
      continue;
    }

    const LogEntry &e = ds.log[idx];
    WORD tag_col = e.checksum_ok ? CLR_GREEN : CLR_RED;
    const char *tag = e.was_corrupt_inject ? "[INJECT] "
                      : e.checksum_ok      ? "[VALID]  "
                                           : "[CORRUPT]";

    v_goto(0, row);
    v_set_color(tag_col);
    v_fputs(tag);
    v_putc(' ');

    for (int b = 0; b < frame_size; b++) {
      WORD bc = CLR_NORMAL;
      if (b == 0)
        bc = CLR_MAGENTA;
      else if (b <= 2)
        bc = CLR_CYAN;
      else if (b <= 5)
        bc = CLR_GREEN;
      else if (b == 6)
        bc = CLR_YELLOW;
      else if (b == 7)
        bc = e.checksum_ok ? CLR_BLUE : CLR_RED;
      v_set_color(bc);
      v_printf(2, "%02X", e.raw[b]);
      v_set_color(CLR_DIM);
      if (b < frame_size - 1)
        v_putc(' ');
    }
    pat(g_cursorX, row, CLR_DIM, CON_W - g_cursorX, "");
  }
}


static void draw_help() {
  pat(0, ROW_HELP, CLR_DIM, CON_W,
      "  [SPACE] pause/resume   [C] corrupt inject   [+/-] speed   [Q] quit");
}

static void draw_all(const DisplayState &ds) {
  for (int y = 0; y < CON_H; y++) {
    for (int x = 0; x < CON_W; x++) {
      g_screen[y][x].Char.AsciiChar = ' ';
      g_screen[y][x].Attributes = CLR_NORMAL;
    }
  }

  ULONGLONG t0 = GetTickCount64();

  draw_title(ds, 0); 
  draw_hline(ROW_SEP1);

  draw_panel1(ds);
  draw_panel2(ds);
  draw_panel3(ds);

  for (int r = ROW_PANELS; r < ROW_PANELS_END; r++)
    draw_dividers(r);

  draw_hline(ROW_SEP2);

  pat(0, ROW_LOG_HDR, CLR_YELLOW, CON_W, "  FRAME LOG");
  draw_hline(ROW_LOG_SEP);
  draw_log(ds);
  draw_hline(ROW_HELP_SEP);
  draw_help();

  ULONGLONG t1 = GetTickCount64();
  int draw_ms = static_cast<int>(t1 - t0);

  draw_title(ds, draw_ms);

  WriteConsoleOutputA(hcon, (CHAR_INFO *)g_screen, g_bufSize, g_bufCoord,
                      &g_writeRegion);

  v_goto(0, ROW_HELP + 1);
}


static CONSOLE_SCREEN_BUFFER_INFO g_old_csbi;
static CONSOLE_CURSOR_INFO g_old_cci;

static void setup_console() {
  hcon = GetStdHandle(STD_OUTPUT_HANDLE);
  GetConsoleScreenBufferInfo(hcon, &g_old_csbi);
  GetConsoleCursorInfo(hcon, &g_old_cci);

  SetConsoleOutputCP(CP_UTF8);

  COORD buf = {static_cast<SHORT>(CON_W), static_cast<SHORT>(CON_H + 4)};
  SetConsoleScreenBufferSize(hcon, buf);
  SMALL_RECT win = {0, 0, static_cast<SHORT>(CON_W - 1),
                    static_cast<SHORT>(CON_H - 1)};
  SetConsoleWindowInfo(hcon, TRUE, &win);

  SetConsoleTitleA("Sensor Frame Monitor  --  Binary Workshop");

  CONSOLE_CURSOR_INFO cci = {1, FALSE};
  SetConsoleCursorInfo(hcon, &cci);

  DWORD written;
  COORD home = {0, 0};
  DWORD cells = static_cast<DWORD>(CON_W * (CON_H + 4));
  FillConsoleOutputCharacterA(hcon, ' ', cells, home, &written);
  FillConsoleOutputAttribute(hcon, CLR_NORMAL, cells, home, &written);
}

static void restore_console() {
  SetConsoleTextAttribute(hcon, g_old_csbi.wAttributes);
  SetConsoleCursorInfo(hcon, &g_old_cci);
  // Move to a clean line and print exit message
  COORD c = {0, static_cast<SHORT>(ROW_HELP + 1)};
  SetConsoleCursorPosition(hcon, c);
  printf("\n  Monitor closed.  Log saved to sensor_log.bin\n\n");
}


void ui_run(DisplayState &state, void (*on_tick)(DisplayState &),
            void (*on_corrupt)(DisplayState &)) {
  setup_console();

  ULONGLONG last_tick = GetTickCount64();
  bool running = true;

  while (running) {
    while (_kbhit()) {
      int ch = _getch();
      if (ch == 0 || ch == 0xE0) {
        _getch();
        continue;
      }

      switch (ch) {
      case 'q':
      case 'Q':
        running = false;
        break;
      case ' ':
        state.paused = !state.paused;
        if (!state.paused)
          last_tick = GetTickCount64();
        break;
      case 'c':
      case 'C':
        if (on_corrupt)
          on_corrupt(state);
        break;
      case '+':
      case '=':
        state.speed_ms = (state.speed_ms - 50 < 50) ? 50 : state.speed_ms - 50;
        break;
      case '-':
        state.speed_ms =
            (state.speed_ms + 50 > 2000) ? 2000 : state.speed_ms + 50;
        break;
      default:
        break;
      }
    }

    ULONGLONG now = GetTickCount64();
    if (!state.paused &&
        (now - last_tick) >= static_cast<ULONGLONG>(state.speed_ms)) {
      if (on_tick)
        on_tick(state);
      last_tick = now;
    }

    draw_all(state);

    Sleep(1);
  }

  restore_console();
}