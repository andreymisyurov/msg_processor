#include <check.h>
#include <stdlib.h>
#include <string.h>

#include "data_processor.h"

// CRC of the sample payload matches the known value
START_TEST(crc_of_sample_data) {
    const uint8_t data[] = {0x00, 0x11, 0x22, 0x33, 0x44,
                            0x55, 0x66, 0x77, 0x88, 0x99};

    ck_assert_uint_eq(calculate_crc32(data, sizeof(data)), 0x62B1A5F1);
}
END_TEST

// Payload is padded with zeros up to a multiple of 4
START_TEST(padding_adds_zeros) {
    DataUnit unit = {.msg.length = 10};
    memset(unit.msg.payload, 0xFF, sizeof(unit.msg.payload));

    add_padding(&unit);

    ck_assert_uint_eq(unit.msg.length, 12);
    ck_assert_uint_eq(unit.msg.payload[9], 0xFF);
    ck_assert_uint_eq(unit.msg.payload[10], 0x00);
    ck_assert_uint_eq(unit.msg.payload[11], 0x00);
    ck_assert_uint_eq(unit.msg.payload[12], 0xFF);
}
END_TEST

// Payload that is already aligned is not padded
START_TEST(padding_keeps_aligned_length) {
    DataUnit unit = {.msg.length = 252};

    add_padding(&unit);

    ck_assert_uint_eq(unit.msg.length, 252);
}
END_TEST

// Mask is applied in file byte order, odd tetrads stay unchanged
START_TEST(mask_applied_to_even_tetrads) {
    DataUnit unit = {.msg.length = 12, .mask = {0x01, 0x02, 0x03, 0x04}};
    const uint8_t expected[12] = {0x01, 0x02, 0x03, 0x04,
                                  0x00, 0x00, 0x00, 0x00,
                                  0x01, 0x02, 0x03, 0x04};

    apply_mask_to_tetrads(&unit);

    ck_assert_mem_eq(unit.msg.payload, expected, sizeof(expected));
}
END_TEST

static const DataUnit sample = {
    .msg = {.type = 0x01,
            .length = 10,
            .payload = {0x00, 0x11, 0x22, 0x33, 0x44,
                        0x55, 0x66, 0x77, 0x88, 0x99},
            .crc32 = 0x62B1A5F1},
    .mask = {0xFF, 0xFF, 0xFF, 0xFF},
};

// Valid pair is padded, masked and gets a new CRC
START_TEST(process_valid_pair) {
    DataUnit unit = sample;
    const uint8_t expected[12] = {0xFF, 0xEE, 0xDD, 0xCC,
                                  0x44, 0x55, 0x66, 0x77,
                                  0x77, 0x66, 0xFF, 0xFF};

    ck_assert_int_eq(process_pair(&unit), 0);

    ck_assert_uint_eq(unit.msg.length, 12);
    ck_assert_mem_eq(unit.msg.payload, expected, sizeof(expected));
    ck_assert_uint_eq(unit.msg.crc32, 0xECC94674);
}
END_TEST

// Pair with a wrong CRC is rejected and left unchanged
START_TEST(process_rejects_bad_crc) {
    DataUnit unit = sample;
    unit.msg.crc32 ^= 1;
    const DataUnit before = unit;

    ck_assert_int_eq(process_pair(&unit), -1);

    ck_assert_mem_eq(&unit, &before, sizeof(unit));
}
END_TEST

static Suite *processor_suite(void) {
    Suite *suite = suite_create("processor");
    TCase *crc = tcase_create("crc32");
    TCase *padding = tcase_create("padding");
    TCase *mask = tcase_create("mask");
    TCase *process = tcase_create("process_pair");

    tcase_add_test(crc, crc_of_sample_data);
    suite_add_tcase(suite, crc);

    tcase_add_test(padding, padding_adds_zeros);
    tcase_add_test(padding, padding_keeps_aligned_length);
    suite_add_tcase(suite, padding);

    tcase_add_test(mask, mask_applied_to_even_tetrads);
    suite_add_tcase(suite, mask);

    tcase_add_test(process, process_valid_pair);
    tcase_add_test(process, process_rejects_bad_crc);
    suite_add_tcase(suite, process);
    return suite;
}

int main(void) {
    SRunner *runner = srunner_create(processor_suite());

    srunner_run_all(runner, CK_NORMAL);
    int failed = srunner_ntests_failed(runner);
    srunner_free(runner);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
