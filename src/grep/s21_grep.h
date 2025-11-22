#ifndef S21_GREP_H
#define S21_GREP_H

#include <getopt.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PATTERNS 100
#define MAX_FILES 100
#define MAX_LINE 4096

typedef struct {
  int e;  // pattern
  int i;  // ignore case
  int v;  // invert match
  int c;  // count
  int l;  // files with matches
  int n;  // line numbers
  int h;  // no filename
  int s;  // suppress errors
  int f;  // file with patterns
  int o;  // only matching
} grep_flags;

void parse_flags(int argc, char* argv[], grep_flags* flags, char* patterns[],
                 int* pattern_count, char* files[], int* file_count);
void read_patterns_from_file(const char* filename, char* patterns[],
                             int* pattern_count);
void process_files(grep_flags flags, char* patterns[], int pattern_count,
                   char* files[], int file_count);
int match_line(char* line, grep_flags flags, regex_t* regexs, int regex_count);

#endif