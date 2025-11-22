#include "s21_grep.h"

void read_patterns_from_file(const char* filename, char* patterns[],
                             int* pattern_count) {
  FILE* file = fopen(filename, "r");
  if (file) {
    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, file) && *pattern_count < MAX_PATTERNS) {
      line[strcspn(line, "\n")] = '\0';
      if (strlen(line) > 0) {
        patterns[(*pattern_count)++] = strdup(line);
      }
    }
    fclose(file);
  }
}

void parse_flags(int argc, char* argv[], grep_flags* flags, char* patterns[],
                 int* pattern_count, char* files[], int* file_count) {
  int rez;

  // Обрабатываем все аргументы вручную для поддержки комбинированных флагов
  for (int i = 1; i < argc; i++) {
    if (argv[i][0] == '-' && argv[i][1] != '\0') {
      // Обрабатываем комбинированные флаги (-ivn и т.д.)
      for (size_t j = 1; j < strlen(argv[i]); j++) {
        switch (argv[i][j]) {
          case 'e':
            flags->e = 1;
            if (j + 1 < strlen(argv[i])) {
              // -ePATTERN (без пробела)
              patterns[(*pattern_count)++] = strdup(argv[i] + j + 1);
              j = strlen(argv[i]);  // выходим из цикла
            } else if (i + 1 < argc) {
              // -e PATTERN (с пробелом)
              patterns[(*pattern_count)++] = strdup(argv[++i]);
              j = strlen(argv[i]);  // выходим из цикла
            }
            break;
          case 'f':
            flags->f = 1;
            if (j + 1 < strlen(argv[i])) {
              // -fFILE (без пробела)
              read_patterns_from_file(argv[i] + j + 1, patterns, pattern_count);
              j = strlen(argv[i]);
            } else if (i + 1 < argc) {
              // -f FILE (с пробелом)
              read_patterns_from_file(argv[++i], patterns, pattern_count);
              j = strlen(argv[i]);
            }
            break;
          case 'i':
            flags->i = 1;
            break;
          case 'v':
            flags->v = 1;
            break;
          case 'c':
            flags->c = 1;
            break;
          case 'l':
            flags->l = 1;
            break;
          case 'n':
            flags->n = 1;
            break;
          case 'h':
            flags->h = 1;
            break;
          case 's':
            flags->s = 1;
            break;
          case 'o':
            flags->o = 1;
            break;
          default:
            break;
        }
      }
    } else {
      // Это не флаг - добавляем в файлы или шаблоны
      if (*pattern_count == 0 && !flags->e && !flags->f) {
        // Первый не-флаг - шаблон
        patterns[(*pattern_count)++] = strdup(argv[i]);
      } else {
        // Остальные - файлы
        if (*file_count < MAX_FILES) {
          files[(*file_count)++] = argv[i];
        }
      }
    }
  }
}

int match_line(char* line, grep_flags flags, regex_t* regexs, int regex_count) {
  int match = 0;

  for (int i = 0; i < regex_count; i++) {
    int result = regexec(&regexs[i], line, 0, NULL, 0);
    if (result == 0) {
      match = 1;
      break;
    }
  }

  return (flags.v) ? !match : match;
}

void print_match(char* line, grep_flags flags, regex_t* regexs, int regex_count,
                 const char* filename, int line_number, int multiple_files) {
  if (flags.o && !flags.v) {
    // Режим -o: выводим все совпадающие части от всех паттернов
    int header_printed = 0;

    // Для каждого паттерна
    for (int i = 0; i < regex_count; i++) {
      char* search_ptr = line;
      regmatch_t match;

      // Ищем все совпадения этого паттерна в строке
      while (regexec(&regexs[i], search_ptr, 1, &match, 0) == 0 &&
             match.rm_so != -1) {
        // Выводим заголовок только один раз для строки
        if (!header_printed) {
          if (multiple_files && !flags.h) printf("%s:", filename);
          if (flags.n) printf("%d:", line_number);
          header_printed = 1;
        }

        // Выводим совпадение
        printf("%.*s\n", (int)(match.rm_eo - match.rm_so),
               search_ptr + match.rm_so);

        // Перемещаемся дальше по строке для поиска следующих совпадений
        search_ptr += match.rm_eo;
      }
    }
  } else {
    // Обычный вывод всей строки
    if (multiple_files && !flags.h) printf("%s:", filename);
    if (flags.n) printf("%d:", line_number);
    printf("%s", line);
    if (line[strlen(line) - 1] != '\n') printf("\n");
  }
}

void process_files(grep_flags flags, char* patterns[], int pattern_count,
                   char* files[], int file_count) {
  if (pattern_count == 0) return;

  // Компилируем все регулярные выражения
  int regflags = REG_EXTENDED;
  if (flags.i) regflags |= REG_ICASE;

  regex_t regexs[pattern_count];
  int regex_count = 0;

  for (int i = 0; i < pattern_count; i++) {
    if (regcomp(&regexs[regex_count], patterns[i], regflags) == 0) {
      regex_count++;
    } else if (!flags.s) {
      fprintf(stderr, "Invalid pattern: %s\n", patterns[i]);
    }
  }

  if (regex_count == 0) return;

  int multiple_files = (file_count > 1);

  // Обрабатываем файлы
  for (int i = 0; i < file_count; i++) {
    FILE* file = fopen(files[i], "r");
    if (!file) {
      if (!flags.s)
        fprintf(stderr, "%s: No such file or directory\n", files[i]);
      continue;
    }

    char line[MAX_LINE];
    int line_number = 0;
    int match_count = 0;
    int file_has_match = 0;

    while (fgets(line, MAX_LINE, file)) {
      line_number++;

      if (match_line(line, flags, regexs, regex_count)) {
        match_count++;
        file_has_match = 1;

        if (flags.l) {
          // -l: только имена файлов
          break;
        }

        if (!flags.c) {
          print_match(line, flags, regexs, regex_count, files[i], line_number,
                      multiple_files);
        }
      }
    }

    // Вывод для флагов -c и -l
    if (flags.c) {
      if (multiple_files && !flags.h) printf("%s:", files[i]);
      printf("%d\n", match_count);
    }

    if (flags.l && file_has_match) {
      printf("%s\n", files[i]);
    }

    fclose(file);
  }

  // Освобождаем регулярные выражения
  for (int i = 0; i < regex_count; i++) {
    regfree(&regexs[i]);
  }
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s [OPTIONS] PATTERN [FILE...]\n", argv[0]);
    return 1;
  }

  grep_flags flags = {0};
  char* patterns[MAX_PATTERNS] = {0};
  char* files[MAX_FILES] = {0};
  int pattern_count = 0;
  int file_count = 0;

  parse_flags(argc, argv, &flags, patterns, &pattern_count, files, &file_count);

  if (pattern_count == 0) {
    if (!flags.s) fprintf(stderr, "No pattern specified\n");
    return 1;
  }

  // Если нет файлов - используем stdin
  if (file_count == 0) {
    char* stdin_files[] = {"(standard input)"};
    process_files(flags, patterns, pattern_count, stdin_files, 1);
  } else {
    process_files(flags, patterns, pattern_count, files, file_count);
  }

  // Освобождаем память шаблонов
  for (int i = 0; i < pattern_count; i++) {
    free(patterns[i]);
  }

  return 0;
}