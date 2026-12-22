#ifndef FILE_PARSER_H
#define FILE_PARSER_H

#include <stdint.h>
#include <stdio.h>
#include "stack.h"

#define BUFFER_LEN 1024
#define CAPACITY_MAX 128

int handle_msg(const char* line, DataUnit* value);

// Reads the next message and its mask: 1 on success, 0 at end of file, -1 on bad input
int read_pair(FILE* file, DataUnit* unit);
void print_top_elem(void);
void write_results_to_file(const DataUnit* data_unit, const DataUnit* initial_unit, FILE* output_file);

#endif

