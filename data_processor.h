#ifndef PROCESSOR_H
#define PROCESSOR_H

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

// CRC-32: polynomial 0x04C11DB7, initial value 0xFFFFFFFF, MSB first, inverted result
uint32_t calculate_crc32(const uint8_t *data, unsigned length);
void add_padding(DataUnit* data_unit);

// Tetrads are counted from 0: the mask is applied to tetrads 0, 2, 4...
void apply_mask_to_tetrads(DataUnit* data_unit);

// Validates and transforms one pair in place: 0 on success, -1 on CRC mismatch
int process_pair(DataUnit* data_unit);

#endif
