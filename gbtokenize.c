// SPDX-License-Identifier: MIT
/*
 * gbtokenize.c - tokenizer for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include "gbtokenize.h"

/* TODO: add ">>" (TOK_APPEND) support. */

static enum token_type op_type(char c);

struct token *tokenize(const char *cmdline)
{
    static char array[GBS_RL_BUFSIZE];
    static struct token array_tokens[GBS_MAXARGS];
    char *buf = array;
    size_t size;
    int argc = 0;

    assert(cmdline != NULL);

    size = strlen(cmdline);
    if (size >= GBS_RL_BUFSIZE)
        return NULL;

    memcpy(buf, cmdline, size + 1);
    for (size_t i = 0; i < size; i++) {
        if (buf[i] == '\n' || buf[i] == '\t' || buf[i] == '\r')
            buf[i] = ' ';
    }

    while (*buf) {
        if (*buf != ' ' && (buf == array || *(buf - 1) == '\0')) {
            if (argc == GBS_MAXARGS - 1)
                return NULL;

            if (op_type(*buf) == TOK_WORD) {
                array_tokens[argc].text = buf;
                array_tokens[argc++].type = TOK_WORD;
            } else {
                if (op_type(*buf) == TOK_REDIR_OUT && op_type(*(buf+1)) == TOK_REDIR_OUT) {
                    array_tokens[argc].text = ">>";
                    array_tokens[argc++].type = TOK_APPEND;
                    *buf = '\0';
                    *(buf+1) = '\0';
                    buf++;
                    buf++;
                    continue;
                }
                array_tokens[argc].text = buf;
                array_tokens[argc++].type = op_type(*buf);
                *buf = '\0';
            }
        } else if (*buf == ' ') {
            *buf = '\0';
        } else if (op_type(*buf) != TOK_WORD) {
            if (argc == GBS_MAXARGS - 1)
                return NULL;

            if (op_type(*buf) == TOK_REDIR_OUT && op_type(*(buf+1)) == TOK_REDIR_OUT) {
                array_tokens[argc].text = ">>";
                array_tokens[argc++].type = TOK_APPEND;
                *buf = '\0';
                *(buf+1) = '\0';
                buf++;
                buf++;
                continue;
            }

            /* TODO use maximal munch func to check the tok type, returning type and size
             * also cheks first for bigger ops and then smaller ex (first: >> then: >)
             */

            array_tokens[argc].text = buf;
            array_tokens[argc++].type = op_type(*buf);
            *buf = '\0';
        }
        buf++;
    }

    array_tokens[argc].text = NULL;
    array_tokens[argc].type = TOK_END;

    assert(argc >= 0 && argc < GBS_MAXARGS);
    assert(array_tokens[argc].type == TOK_END);
    return array_tokens;
}

static enum token_type op_type(char c)
{
    switch (c) {
        case '<':
            return TOK_REDIR_IN;
        case '>':
            return TOK_REDIR_OUT;
        case '|':
            return TOK_PIPE;
        case '&':
            return TOK_AMP;
        default:
            return TOK_WORD;
    }
}