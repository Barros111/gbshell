// SPDX-License-Identifier: MIT
/*
 * gbtokenize.c - tokenizer for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#ifndef GBSHELL_GBTOKENIZE_H
#define GBSHELL_GBTOKENIZE_H

#define GBS_RL_BUFSIZE	1024
#define GBS_MAXARGS	128

enum token_type {
	TOK_WORD,
	TOK_PIPE,
	TOK_REDIR_IN,
	TOK_REDIR_OUT,
	TOK_APPEND,
	TOK_AMP,
	TOK_END,
};

struct token {
	enum token_type type;
	char *text;
};

struct token *tokenize(const char *cmdline);

#endif /* GBSHELL_GBTOKENIZE_H */