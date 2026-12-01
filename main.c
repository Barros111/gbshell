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
#include "wrappers.h"

int interactive;

void sigchld_handler(int s) {
    int old_errno = errno;
    pid_t pid;

    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0) {

    }
    errno = old_errno;
}

void sigint_handler(int s) {

}

void sigtstp_handler(int s) {

}

char *reconstruct(struct pipeline *p) {
    char *buf = malloc(sizeof(char)*GBS_RL_BUFSIZE*2);  //1024 + 128 × 3 = 1408 max
    if (buf == NULL) return NULL;

    for (int i = 0; i < p->ncommands; i++) {
        for (int j = 0; j < GBS_MAXARGS; j++) {
            if (i == 0 && j == 0) {
                strcpy(buf, p->commands[i].args[j]);
            }else strcat(buf, p->commands[i].args[j]);

            strcat(buf, " ");
            if (p->commands[i].args[j+1] == NULL) {
                if (p->commands[i].input != NULL) {
                    strcat(buf, "< ");
                    strcat(buf, p->commands[i].input);
                    strcat(buf, " ");
                }
                if (p->commands[i].output != NULL) {
                    switch (p->commands[i].mode) {
                        case MODE_APPEND:
                            strcat(buf, ">> ");
                            strcat(buf, p->commands[i].output);
                            strcat(buf, " ");
                            break;
                        case MODE_TRUNC:
                            strcat(buf, "> ");
                            strcat(buf, p->commands[i].output);
                            strcat(buf, " ");
                            break;
                        default: break;
                    }
                }
                break;
            }
        }
        if (i+1 < p->ncommands) strcat(buf, " | ");
    }
    if (p->background) strcat(buf, " &");
    return buf;
}

void run_child(struct command *c, int in_fd, int out_fd)  {
    int fd;

    if (in_fd != STDIN_FILENO) {
        if (dup2(in_fd, STDIN_FILENO) == -1) {
            perror("gbsh -> dup2");
            _exit(1);
        }
        close(in_fd);
    }
    if (out_fd != STDOUT_FILENO) {
        if (dup2(out_fd, STDOUT_FILENO) == -1) {
            perror("gbsh -> dup2");
            _exit(1);
        }
        close(out_fd);
    }

    if (c->output != NULL) {
        switch (c->mode) {
            case MODE_APPEND:
                fd = open(c->output, O_WRONLY | O_CREAT | O_APPEND, 0666);
                break;
            case MODE_TRUNC:
                fd = open(c->output, O_WRONLY | O_CREAT | O_TRUNC, 0666);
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

    if(c->input != NULL) {
        fd = open(c->input, O_RDONLY);

        if (fd == -1) {
            perror("gbsh -> open");
            _exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }

    execvp(c->args[0], c->args);
    if (errno == ENOENT)
        fprintf(stderr, "Command '%s' not found.\n", c->args[0]);
    else
        perror(c->args[0]);
    _exit(EXIT_FAILURE);
}

int exec_pipeline(struct pipeline *pipeline) {
    int pipeline_pids[GBS_MAXARGS];
    int fd[2];
    int parent_save = STDIN_FILENO;
    sigset_t mask, prev_mask;
    pid_t pid = -1;

    sigset_t tcmask, tc_prev;
    sigemptyset(&tcmask);
    sigaddset(&tcmask, SIGTTOU);

    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigprocmask(SIG_BLOCK, &mask, &prev_mask);

    for (int i=0; i<pipeline->ncommands; i++) {
        bool has_next = i < pipeline->ncommands - 1;
        if (has_next) {
            if (pipe2(fd, O_CLOEXEC) < 0) {
                perror("gbsh -> pipe");
                if (parent_save != STDIN_FILENO) close(parent_save);
                pid = -1;
                break;
            }
        }

        struct command *command = &pipeline->commands[i];

        if ((pid = fork()) < 0) {
            perror("gbsh -> fork");
            if (parent_save != STDIN_FILENO) close(parent_save);
            if (has_next) {
                close(fd[1]);
                close(fd[0]);
            }
            break;
        }

        if (pid > 0){
            pipeline_pids[i] = pid;
            if (interactive) {
                if (i == 0) {
                    setpgid(pid, pid);
                    if (!pipeline->background) {
                        if (tcsetpgrp(STDIN_FILENO, pid) == -1) {
                            perror("gbsh -> tcsetpgrp");
                        }
                    }
                }else {
                    setpgid(pid, pipeline_pids[0]);
                }
            }

            if (parent_save != STDIN_FILENO) {
                close(parent_save);
            }

            if (has_next) {
                close(fd[1]);
                parent_save = fd[0];
            }

        }else if (pid == 0) {
            if (interactive) {
                if (i == 0) {
                    setpgid(0, 0);
                }else {
                    setpgid(0, pipeline_pids[0]);
                }
            }
            int out_fd = STDOUT_FILENO;
            if (has_next) {
                out_fd = fd[1];
            }
            sigprocmask(SIG_SETMASK, &prev_mask, NULL);
            run_child(command, parent_save, out_fd);

            _exit(127);
        }
    }

    if (pipeline->background) {
        sigprocmask(SIG_SETMASK, &prev_mask, NULL);
        printf("[] %d\n", pid);
        return 0;
    }

    int w;
    int status;
    int last_status = COMMAND_EXEC_ERR;
    for (int i = 0; i< pipeline->ncommands; i++) {
        while ((w = waitpid(pipeline_pids[i], &status, 0)) != -1) {
            if (w == pid) {
                if (WIFEXITED(status)) {
                    last_status = WEXITSTATUS(status);
                }else if (WIFSIGNALED(status)) {
                    printf("\n*** Terminated by signal %d ***\n", WTERMSIG(status));
                    last_status = 128+WTERMSIG(status);
                }
            }
        }
    }
    sigprocmask(SIG_BLOCK, &tcmask, &tc_prev);
    if (interactive) {
        if (tcsetpgrp(STDIN_FILENO, getpgid(0)) == -1) {
            perror("gbsh -> tcsetpgrp");
        }
        sigprocmask(SIG_SETMASK, &tc_prev, NULL);
    }
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);
    return last_status;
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
    char *line = NULL;
    size_t len = 0;
    ssize_t nread;
    Signal(SIGINT, sigint_handler, SA_NOFLAG);
    Signal(SIGCHLD, sigchld_handler, SA_RESTART);
    Signal(SIGTSTP, sigtstp_handler, SA_NOFLAG);
    interactive = isatty(STDIN_FILENO);

    while (true) {
        if (interactive == 1) {
            getcwd(wdbuffer, GBS_RL_BUFSIZE);
            printf(C_WHITE "*" C_PINK "gbsh" C_WHITE " %s:%s> " C_RESET,
            getenv("USER"), wdbuffer);
            fflush(stdout);
        }

        if ((nread = getline(&line, &len, stdin)) == -1) {
            if (feof(stdin)) {
                printf("\n");
                break;
            }
            if (errno == EINTR) {
                clearerr(stdin);
                printf("\n");
                continue;
            }
            perror("gbsh -> getline");
        }

        struct pipeline *pipeline = parse(tokenize(line));

        if (pipeline == NULL) {
            fprintf(stderr, "gbsh: syntax error.\n");
            continue;
        }
        if (pipeline->ncommands == 0) continue;

        if (pipeline->commands[0].args[0] != NULL && !strcmp("exit", pipeline->commands[0].args[0])) break;
        int builtin_result = builtin_cmd(pipeline->commands[0].args);
        if (builtin_result == NOT_BUILTIN) {
            exec_pipeline(pipeline);
        }
    }
    free(line);

    exit(EXIT_SUCCESS);
}
