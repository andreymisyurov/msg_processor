#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "data_processor.h"
#include "io.h"

static int hex_digit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

// Converts hex text to exactly count bytes: 0 on success, -1 on a non-hex character
static int parse_hex(const char* hex, uint8_t* bytes, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        int high = hex_digit(hex[i * 2]);
        if (high < 0) {
            return -1;
        }
        int low = hex_digit(hex[i * 2 + 1]);
        if (low < 0) {
            return -1;
        }
        bytes[i] = (uint8_t)(high << 4 | low);
    }
    return 0;
}

static bool is_line_end(const char* text) {
    return text[strspn(text, "\r\n")] == '\0';
}

static int parse_message(const char* line, Message* msg) {
    uint8_t header[2] = {0};
    uint8_t crc[4] = {0};

    if (0 != strncmp(line, "mess=", 5)) {
        return -1;
    }
    const char* hex = line + 5;

    if (0 != parse_hex(hex, header, 2)) {
        return -1;
    }
    msg->type = header[0];
    msg->length = header[1];
    if (msg->length > PAYLOAD_MAX) {
        return -1;
    }
    hex += 4;

    if (0 != parse_hex(hex, msg->payload, msg->length)) {
        return -1;
    }
    hex += msg->length * 2;

    if (0 != parse_hex(hex, crc, 4) || !is_line_end(hex + 8)) {
        return -1;
    }
    msg->crc32 = (uint32_t)crc[0] << 24 | (uint32_t)crc[1] << 16 |
                 (uint32_t)crc[2] << 8 | crc[3];
    return 0;
}

static int parse_mask(const char* line, uint8_t mask[4]) {
    if (0 != strncmp(line, "mask=", 5)) {
        return -1;
    }
    if (0 != parse_hex(line + 5, mask, 4) || !is_line_end(line + 13)) {
        return -1;
    }
    return 0;
}

int read_pair(FILE* file, DataUnit* unit) {
    char line[BUFFER_LEN];
    DataUnit pair = {0};

    if (!fgets(line, sizeof(line), file)) {
        return 0;
    }
    if (0 != parse_message(line, &pair.msg)) {
        return -1;
    }

    long second_line = ftell(file);
    if (!fgets(line, sizeof(line), file)) {
        return -1;
    }
    if (0 != parse_mask(line, pair.mask)) {
        fseek(file, second_line, SEEK_SET);
        return -1;
    }

    *unit = pair;
    return 1;
}

void write_results_to_file(const DataUnit* data_unit, const DataUnit* initial_unit, FILE* output_file) {
    fprintf(output_file, "Message type: %02X\n", data_unit->msg.type);
    fprintf(output_file, "Initial length: %02X\n", initial_unit->msg.length);
    fprintf(output_file, "Initial CRC-32: %08X\n", initial_unit->msg.crc32);
    fprintf(output_file, "Initial data bytes: ");
    for (int i = 0; i < initial_unit->msg.length; ++i) {
        fprintf(output_file, "%02X ", initial_unit->msg.payload[i]);
    }
    fprintf(output_file, "\nModified length: %02X\n", data_unit->msg.length);
    fprintf(output_file, "Modified CRC-32: %08X\n", data_unit->msg.crc32);
    fprintf(output_file, "Modified data bytes with mask: ");
    for (int i = 0; i < data_unit->msg.length; ++i) {
        fprintf(output_file, "%02X ", data_unit->msg.payload[i]);
    }
    fprintf(output_file, "\n\n");
}
