//
// Created by guilh on 27/11/2026.
//

#ifndef GBSHELL_GBTOKENIZE_H
#define GBSHELL_GBTOKENIZE_H

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128

typedef enum token_type {
    TOK_WORD,
    TOK_PIPE,
    TOK_REDIR_IN,
    TOK_REDIR_OUT,
    TOK_APPEND,
    TOK_AMP,
    TOK_END
}token_type;

typedef struct {
    token_type type;
    char *text;
}token;

token *tokenize(const char *cmdline);

#endif //GBSHELL_GBTOKENIZE_H
