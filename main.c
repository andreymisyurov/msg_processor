#include <stdio.h>
#include <stdlib.h>

#include "data_processor.h"
#include "io.h"
#include "logger.h"

// Saves the error to the output file and duplicates it to the log
static void report_error(FILE* out, const char* text) {
    fprintf(out, "Error: %s\n\n", text);
    log_message(LOG_LEVEL_ERROR, "%s", text);
}

int main(void) {
    set_log_file("log.txt");

    FILE* out = fopen("data_out.txt", "w");
    if (!out) {
        log_message(LOG_LEVEL_ERROR, "could not open data_out.txt");
        close_log_file();
        return EXIT_FAILURE;
    }

    FILE* in = fopen("data_in.txt", "r");
    if (!in) {
        report_error(out, "could not open data_in.txt");
        fclose(out);
        close_log_file();
        return EXIT_FAILURE;
    }

    DataUnit unit;
    
    for (int result = read_pair(in, &unit); result != 0; result = read_pair(in, &unit)) {
        if (result < 0) {
            report_error(out, "malformed message or mask");
            continue;
        }

        DataUnit initial = unit;
        if (process_pair(&unit) != 0) {
            report_error(out, "CRC-32 mismatch");
            continue;
        }
        write_results_to_file(&unit, &initial, out);
    }

    fclose(in);
    fclose(out);
    close_log_file();
    return EXIT_SUCCESS;
}
