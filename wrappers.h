/* SPDX-License-Identifier: MIT */
/*
 * gbtokenize.h - tokenizer interface for gbshell
 *
 * Copyright (c) 2026 Guilherme Barros
 */

#ifndef GBSHELL_WRAPPERS_H
#define GBSHELL_WRAPPERS_H

#include <signal.h>

#define SA_NOFLAG 0

typedef void handler_t(int);

handler_t *Signal(int signum, handler_t *handler, int flags);

#endif //GBSHELL_WRAPPERS_H
