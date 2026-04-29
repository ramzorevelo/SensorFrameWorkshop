// ================================================================
//  logger.cpp  --  Binary Frame Logger
// ================================================================

#include "logger.h"
#include <cstdio>

bool log_frame(const char* path, const uint8_t* raw) {
    FILE* f = fopen(path, "ab");
    if (!f) {
        printf("[logger] error: could not open '%s' for writing\n", path);
        return false;
    }
    fwrite(raw, 1, frame_size, f);
    fclose(f);
    return true;
}

int replay_log(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        printf("[logger] no log file found at '%s'\n", path);
        return -1;
    }

    uint8_t     raw[frame_size];
    SensorFrame frame;
    int count = 0;
    int bad   = 0;

    while (fread(raw, 1, frame_size, f) == frame_size) {
        count++;
        printf("--- Frame %d ---\n", count);
        if (decode(raw, frame)) {
            print_frame(frame);
        } else {
            printf("  [checksum failed -- frame is corrupted]\n");
            printf("  raw bytes: ");
            print_hex(raw, frame_size);
            bad++;
        }
        printf("\n");
    }

    fclose(f);
    printf("%d frame(s) read", count);
    if (bad > 0) printf(", %d with bad checksum", bad);
    printf("\n");
    return count;
}

int frame_count(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fclose(f);
    return static_cast<int>(size / frame_size);
}
