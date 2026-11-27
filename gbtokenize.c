//
// Created by guilh on 27/11/2026.
//
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include "gbtokenize.h"

//TODO add ">>" (TOK_APPEND) compatibility.

static token_type op_type(char token);

token *tokenize(const char *cmdline) {
    assert(cmdline != NULL);
    static char array[GBS_RL_BUFSIZE];
    char *buf= array;
    size_t size = strlen(cmdline);

    static token array_tokens[GBS_MAXARGS];

    if (size >= GBS_RL_BUFSIZE) return NULL;

    memcpy(buf, cmdline, size+1);
    for (size_t i = 0; i<size; i++) {
        if (buf[i] == '\n' || buf[i] == '\t' ||buf[i] == '\r') {
            buf[i] = ' ';
        }
    }


    int argc = 0;
    while (*buf) {
        if (*buf != ' ' && (buf == array || *(buf-1) == '\0')) {
            if (argc == GBS_MAXARGS-1) {
                return NULL;
            }
            if (op_type(*buf) == TOK_WORD) {
                array_tokens[argc].text = buf;
                array_tokens[argc++].type = TOK_WORD;
            }else {
                array_tokens[argc].text = buf;
                array_tokens[argc++].type = op_type(*buf);
                *buf = '\0';
            }
        }else if (*buf == ' '){
            *buf = '\0';
        }else if (op_type(*buf) != TOK_WORD) {
            if (argc == GBS_MAXARGS-1) {
                return NULL;
            }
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

static token_type op_type(const char token) {
    switch (token) {
        case '<': return TOK_REDIR_IN;
        case '>': return TOK_REDIR_OUT;
        case '|': return TOK_PIPE;
        case '&': return TOK_AMP;
        default:  return TOK_WORD;
    }
}