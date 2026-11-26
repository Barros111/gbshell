#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <wait.h>
#include <stdbool.h>

#define GBS_RL_BUFSIZE 1024
#define GBS_MAXARGS 128
#define BUILTIN_DONE 1
#define NOT_BUILTIN 0

int parser(const char *cmdline, char **argv) {
    assert(cmdline != NULL);
    assert(argv != NULL);
    static char array[GBS_RL_BUFSIZE];
    char *buf= array;
    size_t size = strlen(cmdline);

    if (size >= GBS_RL_BUFSIZE) return -1;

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
                argv[argc] = NULL;
                return -1;
            }
            argv[argc++] = buf;
        }else if (*buf == ' '){
            *buf = '\0';
        }
        buf++;
    }

    argv[argc] = NULL;

    assert(argc >= 0 && argc < GBS_MAXARGS);
    assert(argv[argc] == NULL);
    return argc;
}

int builtin_cmd(char **argv) {
    assert(argv != NULL);
    if (argv[0] != NULL && !strcmp("cd", argv[0])) {
        if (argv[1] == NULL) {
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
        if (chdir(argv[1]) == -1) {
            perror("gbsh -> cd");
            return BUILTIN_DONE;
        }
        printf("cded to this fucker: %s.\n", argv[1]);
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

        if (parser(line , args) == -1) {
            fprintf(stderr, "gbsh: syntax error.\n");
            continue;
        }

        int builtin_result = builtin_cmd(args);
        if (builtin_result == NOT_BUILTIN) {
            char const *command = args[0];
            int status;
            if ((pid = fork()) < 0) {
               perror("gbsh -> fork");
            }else if (pid == 0) {
                execvp(command, args);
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

        if (args[0] != NULL && !strcmp("exit", args[0])) break;
    }
    free(line);

    exit(EXIT_SUCCESS);
}