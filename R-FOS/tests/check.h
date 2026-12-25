#ifndef CHECK_H
#define CHECK_H
#include "rfos.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            fprintf(stderr, "%s(%d) failed %s\n", __FILE__, __LINE__, #expr);                      \
            exit(EXIT_FAILURE);                                                                    \
        }                                                                                          \
    } while (0)
#define OK(expr) CHECK((expr) == RF_OK)
#define DONE()                                                                                     \
    do {                                                                                           \
        puts("PASS " __FILE__);                                                                    \
        return 0;                                                                                  \
    } while (0)
#endif
