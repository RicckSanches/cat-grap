#ifndef S21_CAT_H
#define S21_CAT_H

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  int b;  // number-nonblank
  int e;  // show ends
  int n;  // number
  int s;  // squeeze-blank
  int t;  // show tabs
  int v;  // show nonprinting
  int E;  // show ends (GNU)
  int T;  // show tabs (GNU)
} Cat_opt;

int pars(int argc, char* argv[], Cat_opt* flag);
void print(Cat_opt flag, FILE* file);
void print_char(char ch, Cat_opt flag);

#endif