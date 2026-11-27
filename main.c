// SPDX-License-Identifier: MIT
/*
 * gbtokenize.c - tokenizer for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <wait.h>
#include "gbtokenize.h"
#include "gbparse.h"
#include <stdbool.h>

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128
#define BUILTIN_DONE 1
#define NOT_BUILTIN 0

int builtin_cmd(char **args) {
    assert(args != NULL);
    if (args[0] != NULL && !strcmp("cd", args[0])) {
        if (args[1] == NULL) {
            const char *path = getenv("HOME");
            if (path == NULL) {
                fprintf(stderr, "gbsh: $HOME went to shit.\n"); return BUILTIN_DONE;
            }
            if (chdir(path) == 0) {
                printf("cded to this fucker: %s.\n", path);
                return BUILTIN_DONE;
            }
            perror("gbsh -> cd");
            return BUILTIN_DONE;
        }
        if (chdir(args[1]) == -1) {
            perror("gbsh -> cd");
            return BUILTIN_DONE;
        }
        printf("cded to this fucker: %s.\n", args[1]);
        return BUILTIN_DONE;
    }

    return NOT_BUILTIN;
}

int main(int argc, char **argv) {
    char wdbuffer[GBS_RL_BUFSIZE];
    char *args[GBS_MAXARGS];
    char *line = NULL;
    size_t len = 0;
    ssize_t nread;
    pid_t pid;
    int wexitstatus;

    while (true) {
        getcwd(wdbuffer, GBS_RL_BUFSIZE);
        printf("*gbsh %s:%s> ", getenv("USER"), wdbuffer);
        fflush(stdout);
        if ((nread = getline(&line, &len, stdin)) == -1) {
            printf("\n");
            break;
        }

        struct pipeline *pipeline = parse(tokenize(line));

        if (pipeline == NULL) {
            fprintf(stderr, "gbsh: syntax error.\n");
            continue;
        }
        if (pipeline->ncommands == 0) continue;

        if (pipeline->ncommands > 1 || pipeline->commands[0].input != NULL || pipeline->commands[0].output != NULL) {
            printf("gbsh: pipelines and redirections not supported yet.\n");
            continue;
        }

        int builtin_result = builtin_cmd(pipeline->commands[0].args);
        if (builtin_result == NOT_BUILTIN) {
            char const *command = pipeline->commands[0].args[0];
            int status;
            if ((pid = fork()) < 0) {
               perror("gbsh -> fork");
            }else if (pid == 0) {
                execvp(command, pipeline->commands[0].args);
                if (errno == ENOENT)
                    fprintf(stderr, "Command '%s' not found.\n", command);
                else
                    perror(command);
                _exit(pid);
            }else {
                int w = waitpid(pid, &status, WUNTRACED);
                if (w == -1) {
                    perror("gbsh -> waitpid");
                }

                if (WIFEXITED(status)) {
                    wexitstatus = WEXITSTATUS(status);
                }else if (WIFSIGNALED(status)) {
                    printf("Terminated by signal %d\n", WTERMSIG(status));
                }
                continue;
            }
        }

        if (pipeline->commands[0].args[0] != NULL && !strcmp("exit", pipeline->commands[0].args[0])) break;
    }
    free(line);

    exit(EXIT_SUCCESS);
}