// SPDX-License-Identifier: MIT
/*
 * gbtokenize.c - tokenizer for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#include <stdio.h>
#include "wrappers.h"

handler_t *Signal(int signum, handler_t *handler, int flags)
{
    struct sigaction action, old_action;

    action.sa_handler = handler;
    sigemptyset(&action.sa_mask);
    if (flags != 0) action.sa_flags = flags;

    if (sigaction(signum, &action, &old_action) < 0) {
        perror("gbsh → sigaction");
        return SIG_ERR;
    }
    return old_action.sa_handler;
}