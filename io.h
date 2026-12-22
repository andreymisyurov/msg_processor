#ifndef FILE_PARSER_H
#define FILE_PARSER_H

#include <stdio.h>

#include "data_processor.h"

#define BUFFER_LEN 1024

int handle_msg(const char* line, DataUnit* value);

// Reads the next message and its mask: 1 on success, 0 at end of file, -1 on bad input
int read_pair(FILE* file, DataUnit* unit);
void write_results_to_file(const DataUnit* data_unit, const DataUnit* initial_unit, FILE* output_file);

#endif

