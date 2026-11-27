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
#include <fcntl.h>
#include "gbparse.h"
#include <stdbool.h>

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128
#define BUILTIN_DONE 1
#define NOT_BUILTIN 0
#define COMMAND_EXEC_ERR (-1)
#define C_PINK "\033[38;2;255;182;193m"
#define C_RESET "\033[0m"
#define C_WHITE "\033[1;97m"


int command_exec(struct pipeline *pipeline) {
    for (int i=0; i<pipeline->ncommands; i++) {
        char **args = pipeline->commands[i].args;
        char *output = pipeline->commands[i].output;
        char *input = pipeline->commands[i].input;
        enum mode mode = pipeline->commands[i].mode;
        pid_t pid;
        int wexitstatus;
        int fd;

        char const *command = args[0];
        int status;
        if ((pid = fork()) < 0) {
            perror("gbsh -> fork");
        }else if (pid == 0) {
            if (output != NULL) {
                switch (mode) {
                    case MODE_APPEND:
                        fd = open(output, O_WRONLY | O_CREAT | O_APPEND, 0666);
                        break;
                    case MODE_TRUNC:
                        fd = open(output, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                        break;
                    default: _exit(127);
                }

                if (fd == -1) {
                    perror("gbsh -> open");
                    _exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            if(input != NULL) {
                fd = open(input, O_RDONLY);

                if (fd == -1) {
                    perror("gbsh -> open");
                    _exit(1);
                }

                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            execvp(command, args);
            if (errno == ENOENT)
                fprintf(stderr, "Command '%s' not found.\n", command);
            else
                perror(command);
            _exit(127);
        }else {
            int w = waitpid(pid, &status, 0);
            if (w == -1) {
                perror("gbsh -> waitpid");
                return COMMAND_EXEC_ERR;
            }

            if (WIFEXITED(status)) {
                wexitstatus = WEXITSTATUS(status);
                return wexitstatus;
            }else if (WIFSIGNALED(status)) {
                printf("Terminated by signal %d\n", WTERMSIG(status));
                return 128+WTERMSIG(status);
            }
        }
    }
    return COMMAND_EXEC_ERR;
}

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
        printf(C_WHITE "*" C_PINK "gbsh" C_WHITE " %s:%s> " C_RESET,
       getenv("USER"), wdbuffer);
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

        int builtin_result = builtin_cmd(pipeline->commands[0].args);
        if (builtin_result == NOT_BUILTIN) {
            command_exec(pipeline);
        }

        if (pipeline->commands[0].args[0] != NULL && !strcmp("exit", pipeline->commands[0].args[0])) break;
    }
    free(line);

    exit(EXIT_SUCCESS);
}