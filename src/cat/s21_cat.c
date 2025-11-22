#include "s21_cat.h"

int pars(int argc, char* argv[], Cat_opt* flag) {
  const char* short_options = "beEnstTv";

  const struct option long_options[] = {
      {"number-nonblank", no_argument, NULL, 'b'},
      {"number", no_argument, NULL, 'n'},
      {"squeeze-blank", no_argument, NULL, 's'},
      {NULL, 0, NULL, 0}};

  int rez;
  while ((rez = getopt_long(argc, argv, short_options, long_options, NULL)) !=
         -1) {
    switch (rez) {
      case 'b':
        flag->b = 1;
        break;
      case 'e':
        flag->e = 1;
        flag->v = 1;  // -e включает -v
        break;
      case 'E':
        flag->e = 1;  // -E это просто -e без -v
        break;
      case 'n':
        flag->n = 1;
        break;
      case 's':
        flag->s = 1;
        break;
      case 't':
        flag->t = 1;
        flag->v = 1;  // -t включает -v
        break;
      case 'T':
        flag->t = 1;  // -T это просто -t без -v
        break;
      case 'v':
        flag->v = 1;
        break;
    }
  }

  // Разрешение конфликтов флагов
  if (flag->b) {
    flag->n = 0;  // -b отменяет -n
  }
  if (flag->e && flag->E) {
    flag->E = 0;  // -e отменяет -E
  }
  if (flag->t && flag->T) {
    flag->T = 0;  // -t отменяет -T
  }

  return optind;
}

void print_char(char ch, Cat_opt flag) {
  // Обработка табов
  if ((flag.t || flag.T) && ch == '\t') {
    printf("^I");
    return;
  }

  // Обработка концов строк
  if ((flag.e || flag.E) && ch == '\n') {
    printf("$");
  }

  // Обработка непечатаемых символов
  if (flag.v && ch != '\t' && ch != '\n') {
    if (ch < 32) {
      printf("^%c", ch + 64);
    } else if (ch == 127) {
      printf("^?");
    } else {
      putchar(ch);
    }
  } else {
    putchar(ch);
  }
}

void print(Cat_opt flag, FILE* file) {
  int number = 1;
  char ch;
  char last_ch = '\n';
  int empty_count = 0;

  while ((ch = fgetc(file)) != EOF) {
    // Обработка -s
    if (flag.s && ch == '\n' && last_ch == '\n') {
      empty_count++;
      if (empty_count > 1) {
        continue;
      }
    } else {
      empty_count = 0;
    }

    // Нумерация строк
    if (last_ch == '\n') {
      if (flag.b) {
        if (ch != '\n') {
          // Непустая строка - номер
          printf("%6d\t", number++);
        } else {
          // Пустая строка - отступ (только если есть -e/-E)
          if (flag.e || flag.E) {
            printf("      \t");
          }
        }
      } else if (flag.n) {
        printf("%6d\t", number++);
      }
    }

    // Вывод символа
    print_char(ch, flag);
    last_ch = ch;
  }

  if (last_ch != '\n') {
    printf("\n");
  }
}

int main(int argc, char* argv[]) {
  if (argc > 1) {
    Cat_opt flag = {0};  // Обнуляем все флаги
    int pos = pars(argc, argv, &flag);

    // Если файлы не указаны - читаем из stdin
    if (pos == argc) {
      print(flag, stdin);
    } else {
      // Обрабатываем все указанные файлы
      for (int i = pos; i < argc; i++) {
        FILE* file = fopen(argv[i], "r");
        if (file != NULL) {
          print(flag, file);
          fclose(file);
        } else {
          fprintf(stderr, "s21_cat: %s: No such file or directory\n", argv[i]);
        }
      }
    }
  } else {
    // Если нет аргументов - читаем из stdin
    Cat_opt flag = {0};
    print(flag, stdin);
  }

  return 0;
}