#include <check.h>
#include <stdlib.h>
#include <string.h>

#include "data_processor.h"
#include "io.h"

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
    DataUnit before;
    memcpy(&before, &unit, sizeof(before));

    ck_assert_int_eq(process_pair(&unit), -1);

    ck_assert_mem_eq(&unit, &before, sizeof(unit));
}
END_TEST

#define MESS_1 "mess=01041111111185486D6F\n"
#define MESS_2 "mess=020422222222475CA0E5\n"
#define MASK "mask=01020304\n"

static FILE *file_with(const char *text) {
    FILE *file = tmpfile();
    ck_assert_ptr_nonnull(file);
    fputs(text, file);
    rewind(file);
    return file;
}

// Pairs are read in file order, then end of file is reported
START_TEST(read_pairs_in_order) {
    FILE *file = file_with(MESS_1 MASK MESS_2 MASK);
    const uint8_t mask[4] = {0x01, 0x02, 0x03, 0x04};
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), 1);
    ck_assert_uint_eq(unit.msg.type, 0x01);
    ck_assert_mem_eq(unit.mask, mask, sizeof(mask));
    ck_assert_int_eq(read_pair(file, &unit), 1);
    ck_assert_uint_eq(unit.msg.type, 0x02);
    ck_assert_int_eq(read_pair(file, &unit), 0);
    fclose(file);
}
END_TEST

// Empty file is just the end of file, not an error
START_TEST(read_empty_file) {
    FILE *file = file_with("");
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), 0);
    fclose(file);
}
END_TEST

// Message without a mask is an error, but the next pair is still read
START_TEST(read_recovers_after_missing_mask) {
    FILE *file = file_with(MESS_1 MESS_2 MASK);
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), -1);
    ck_assert_int_eq(read_pair(file, &unit), 1);
    ck_assert_uint_eq(unit.msg.type, 0x02);
    fclose(file);
}
END_TEST

// Extra mask is an error, unit is left unchanged and the next pair is still read
START_TEST(read_rejects_extra_mask) {
    FILE *file = file_with(MESS_1 MASK MASK MESS_2 MASK);
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), 1);
    DataUnit before;
    memcpy(&before, &unit, sizeof(before));
    ck_assert_int_eq(read_pair(file, &unit), -1);
    ck_assert_mem_eq(&unit, &before, sizeof(unit));
    ck_assert_int_eq(read_pair(file, &unit), 1);
    ck_assert_uint_eq(unit.msg.type, 0x02);
    fclose(file);
}
END_TEST

// Last message without a mask is an error, then end of file
START_TEST(read_last_message_without_mask) {
    FILE *file = file_with(MESS_1);
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), -1);
    ck_assert_int_eq(read_pair(file, &unit), 0);
    fclose(file);
}
END_TEST

// Payload of 252 bytes is accepted, 253...255 are rejected
START_TEST(read_checks_max_length) {
    for (unsigned length = 252; length <= 255; ++length) {
        FILE *file = tmpfile();
        DataUnit unit;

        fprintf(file, "mess=01%02X", length);
        for (unsigned i = 0; i < length; ++i) {
            fputs("00", file);
        }
        fputs("00000000\n" MASK, file);
        rewind(file);

        ck_assert_int_eq(read_pair(file, &unit), length == 252 ? 1 : -1);
        fclose(file);
    }
}
END_TEST

static const char *const malformed[] = {
    "mess=01\n" MASK,                       // no length, payload and CRC
    "mess=01051111111185486D6F\n" MASK,     // length is greater than payload
    "mess=01031111111185486D6F\n" MASK,     // length is less than payload
    "mess=01041111111185486D6FAA\n" MASK,   // extra byte after CRC
    "mess=01041111111185486D6FZZ\n" MASK,   // not hex after CRC
    "mess=0104111G111185486D6F\n" MASK,     // not hex inside payload
    MESS_1 "mask=010203040\n",              // mask is longer than 32 bits
    MESS_1 "mask=0102\n",                   // mask is shorter than 32 bits
};

// Lowercase hex is the same data as uppercase
START_TEST(read_accepts_lowercase_hex) {
    FILE *file = file_with("mess=01041111111185486d6f\n" "mask=0a0b0c0d\n");
    const uint8_t mask[4] = {0x0A, 0x0B, 0x0C, 0x0D};
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), 1);
    ck_assert_uint_eq(unit.msg.crc32, 0x85486D6F);
    ck_assert_mem_eq(unit.mask, mask, sizeof(mask));
    fclose(file);
}
END_TEST

// Malformed lines are rejected
START_TEST(read_rejects_malformed) {
    FILE *file = file_with(malformed[_i]);
    DataUnit unit;

    ck_assert_int_eq(read_pair(file, &unit), -1);
    fclose(file);
}
END_TEST

// Fields go in the order required by the task, a blank line ends the block
START_TEST(write_fields_in_order) {
    const char *expected =
        "Message type: 01\n"
        "Initial length: 0A\n"
        "Initial data bytes: 00 11 22 33 44 55 66 77 88 99 \n"
        "Initial CRC-32: 62B1A5F1\n"
        "Modified length: 0C\n"
        "Modified data bytes with mask: FF EE DD CC 44 55 66 77 77 66 FF FF \n"
        "Modified CRC-32: ECC94674\n"
        "\n";
    char text[1024] = {0};
    DataUnit unit = sample;
    FILE *file = tmpfile();

    ck_assert_ptr_nonnull(file);
    ck_assert_int_eq(process_pair(&unit), 0);
    write_results_to_file(&unit, &sample, file);
    rewind(file);
    fread(text, 1, sizeof(text) - 1, file);

    ck_assert_str_eq(text, expected);
    fclose(file);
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

static Suite *io_suite(void) {
    Suite *suite = suite_create("io");
    TCase *read = tcase_create("read_pair");

    tcase_add_test(read, read_pairs_in_order);
    tcase_add_test(read, read_empty_file);
    tcase_add_test(read, read_recovers_after_missing_mask);
    tcase_add_test(read, read_rejects_extra_mask);
    tcase_add_test(read, read_last_message_without_mask);
    tcase_add_test(read, read_checks_max_length);
    tcase_add_test(read, read_accepts_lowercase_hex);
    tcase_add_loop_test(read, read_rejects_malformed, 0, sizeof(malformed) / sizeof(malformed[0]));
    suite_add_tcase(suite, read);

    TCase *write = tcase_create("write_results");
    tcase_add_test(write, write_fields_in_order);
    suite_add_tcase(suite, write);
    return suite;
}

int main(void) {
    SRunner *runner = srunner_create(processor_suite());
    srunner_add_suite(runner, io_suite());

    srunner_run_all(runner, CK_NORMAL);
    int failed = srunner_ntests_failed(runner);
    srunner_free(runner);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
