/* SPDX-License-Identifier: MIT */
/*
 * gbparse.h - parser interface for gbshell
 *
 * Copyright (c) 2026 Guilherme Pinto Barros
 */

#ifndef GBSHELL_GBPARSE_H
#define GBSHELL_GBPARSE_H

#include <stdbool.h>
#include "gbtokenize.h"

enum mode {
    MODE_NONE,
    MODE_TRUNC,
    MODE_APPEND
};

struct command {
    char *args[GBS_MAXARGS];
    char *input;
    char *output;
    enum mode mode;
};

struct pipeline {
    int ncommands;
    bool background;
    struct command commands[GBS_MAXARGS];
};

struct pipeline *parse(const struct token *token);

#endif //GBSHELL_GBPARSE_H