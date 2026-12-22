#include <stdio.h>
#include <stdlib.h>

#include "data_processor.h"
#include "io.h"
#include "logger.h"

int main(void) {
    set_log_file("log.txt");

    FILE* in = fopen("data_in.txt", "r");
    FILE* out = fopen("data_out.txt", "w");
    if (!in || !out) {
        log_message(LOG_LEVEL_ERROR, "error: Could not open data_in.txt or data_out.txt.");
        exit(EXIT_FAILURE);
    }

    for (;;) {
        DataUnit unit;
        int result = read_pair(in, &unit);
        if (result == 0) {
            break;
        }
        if (result < 0) {
            log_message(LOG_LEVEL_ERROR, "error: Incorrect input data.");
            continue;
        }

        DataUnit initial = unit;
        if (process_pair(&unit) != 0) {
            log_message(LOG_LEVEL_ERROR, "error: CRC-32 mismatch! Possible data corruption.");
            continue;
        }
        write_results_to_file(&unit, &initial, out);
    }

    fclose(in);
    fclose(out);
    close_log_file();
    return 0;
}
