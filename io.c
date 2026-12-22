#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>

#include "data_processor.h"
#include "io.h"

#define MESSAGE_REGEX "^mess=([0-9A-Fa-f]+)"
#define MASK_REGEX "^mask=([0-9A-Fa-f]{8})"

static uint8_t hex_to_uint8(const char* hex_str) {
    return (uint8_t)strtol(hex_str, NULL, 16);
}

static int parse_message(const char* line, Message* msg) {
    regex_t regex;
    regmatch_t pmatch[2];
    regcomp(&regex, MESSAGE_REGEX, REG_EXTENDED);
    int no_match = regexec(&regex, line, 2, pmatch, 0);
    regfree(&regex);
    if (no_match) {
        return -1;
    }

    const char* hex = line + pmatch[1].rm_so;
    sscanf(hex, "%2hhx%2hhx", &msg->type, &msg->length);
    if (msg->length > PAYLOAD_MAX) {
        return -1;
    }
    hex += 4;

    for (int i = 0; i < msg->length; ++i, hex += 2) {
        msg->payload[i] = hex_to_uint8((char[]){ hex[0], hex[1], '\0' });
    }

    msg->crc32 = 0;
    for (int i = 0; i < 8; ++i, ++hex) {
        msg->crc32 = (msg->crc32 << 4) | hex_to_uint8((char[]){ *hex, '\0' });
    }
    return 0;
}

static int parse_mask(const char* line, uint8_t mask[4]) {
    regex_t regex;
    regmatch_t pmatch[2];
    regcomp(&regex, MASK_REGEX, REG_EXTENDED);
    int no_match = regexec(&regex, line, 2, pmatch, 0);
    regfree(&regex);
    if (no_match) {
        return -1;
    }

    const char* hex = line + pmatch[1].rm_so;
    for (int i = 0; i < 4; ++i, hex += 2) {
        mask[i] = hex_to_uint8((char[]){ hex[0], hex[1], '\0' });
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
