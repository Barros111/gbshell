// SPDX-License-Identifier: MIT
/*
 * gbparse.c - parser for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#include <stdio.h>
#include <string.h>
#include "gbparse.h"

struct pipeline *parse(const struct token *token) {
    static struct pipeline pipeline;
    int command_count = 1;
    int argc = 0;

    if (token == NULL) {
        return NULL;
    }

    memset(&pipeline, 0, sizeof pipeline); /*this fucker sets 134 152 bytes to zero every call of parse*/
    if (token->type == TOK_END) return &pipeline;
    pipeline.ncommands = command_count;

    while (token->type != TOK_END) {
        if (token->type == TOK_WORD) {
            pipeline.commands[pipeline.ncommands-1].args[argc++] = token->text;

        }else if (token->type == TOK_PIPE) {
            if (pipeline.commands[pipeline.ncommands-1].args[0] == NULL || command_count == GBS_MAXARGS) return NULL;
            pipeline.commands[pipeline.ncommands-1].args[argc] = NULL;
            pipeline.ncommands = ++command_count;
            argc = 0;

        }else if (token->type == TOK_AMP) {
            if ((token+1)->type != TOK_END) return NULL;
            pipeline.background = true;

        }else {
            if ((token+1)->type != TOK_WORD) return NULL;
            switch (token->type) {
                case TOK_REDIR_OUT:
                    pipeline.commands[pipeline.ncommands-1].mode = MODE_TRUNC;
                    pipeline.commands[pipeline.ncommands-1].output = (token+1)->text;
                    break;
                case TOK_APPEND:
                    pipeline.commands[pipeline.ncommands-1].mode = MODE_APPEND;
                    pipeline.commands[pipeline.ncommands-1].output = (token+1)->text;
                    break;
                case TOK_REDIR_IN:
                    pipeline.commands[pipeline.ncommands-1].input = (token+1)->text;
                    break;
                default: return NULL;
            }
            token++;
        }
        token++;
    }

    if (argc == 0) return NULL;

    pipeline.commands[pipeline.ncommands-1].args[argc] = NULL;
    return &pipeline;
}