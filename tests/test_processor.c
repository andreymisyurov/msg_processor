#include <check.h>
#include <stdlib.h>
#include <string.h>

#include "data_processor.h"

START_TEST(crc_of_sample_data) {
    const uint8_t data[] = {0x00, 0x11, 0x22, 0x33, 0x44,
                            0x55, 0x66, 0x77, 0x88, 0x99};

    ck_assert_uint_eq(calculate_crc32(data, sizeof(data)), 0x62B1A5F1);
}
END_TEST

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

START_TEST(padding_keeps_aligned_length) {
    DataUnit unit = {.msg.length = 252};

    add_padding(&unit);

    ck_assert_uint_eq(unit.msg.length, 252);
}
END_TEST

START_TEST(mask_applied_to_even_tetrads) {
    DataUnit unit = {.msg.length = 12, .mask = {0x01, 0x02, 0x03, 0x04}};
    const uint8_t expected[12] = {0x01, 0x02, 0x03, 0x04,
                                  0x00, 0x00, 0x00, 0x00,
                                  0x01, 0x02, 0x03, 0x04};

    apply_mask_to_tetrads(&unit);

    ck_assert_mem_eq(unit.msg.payload, expected, sizeof(expected));
}
END_TEST

static Suite *processor_suite(void) {
    Suite *suite = suite_create("processor");
    TCase *crc = tcase_create("crc32");
    TCase *padding = tcase_create("padding");
    TCase *mask = tcase_create("mask");

    tcase_add_test(crc, crc_of_sample_data);
    suite_add_tcase(suite, crc);

    tcase_add_test(padding, padding_adds_zeros);
    tcase_add_test(padding, padding_keeps_aligned_length);
    suite_add_tcase(suite, padding);

    tcase_add_test(mask, mask_applied_to_even_tetrads);
    suite_add_tcase(suite, mask);
    return suite;
}

int main(void) {
    SRunner *runner = srunner_create(processor_suite());

    srunner_run_all(runner, CK_NORMAL);
    int failed = srunner_ntests_failed(runner);
    srunner_free(runner);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
