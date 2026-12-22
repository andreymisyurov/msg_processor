#ifndef PROCESSOR_H
#define PROCESSOR_H

#include <stdbool.h>
#include <stdint.h>

#define PAYLOAD_MAX 252

typedef struct Message {
    uint8_t type;
    uint8_t length;
    uint8_t payload[PAYLOAD_MAX];
    uint32_t crc32;
} Message;

typedef struct DataUnit {
    Message msg;
    uint8_t mask[4];
} DataUnit;

uint32_t calculate_crc32(const uint8_t *data, unsigned length);
bool cmp_crc32(const DataUnit* data_unit);
void add_padding(DataUnit* data_unit);
void apply_mask_to_tetrads(DataUnit* data_unit);

// Validates and transforms one pair in place: 0 on success, -1 on CRC mismatch
int process_pair(DataUnit* data_unit);

#endif
