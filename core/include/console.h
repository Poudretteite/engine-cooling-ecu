#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* REQ-042: text commands "status", "dtc" and "clear", one per line. */

/* Longer than any command, so a cut line never looks like a valid one. */
#define CONSOLE_LINE_SIZE 16u

/* Long enough for every reply. */
#define CONSOLE_REPLY_SIZE 64u

typedef struct {
    char line[CONSOLE_LINE_SIZE]; /* characters received so far */
    uint8_t length;
} console_t;

void console_init(console_t *console);

/*
 * Takes one received character. Returns true at the end of a command, when
 * reply holds the answer. An empty line gives no answer.
 */
bool console_input(console_t *console, char received, char *reply, size_t reply_size);

#endif
