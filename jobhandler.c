// SPDX-License-Identifier: MIT
/*
 * gbtokenize.c - tokenizer for gbshell command lines
 *
 * Copyright (c) 2026 Guilherme Barros
 *
 * Author: Guilherme Barros
 */

#include "jobhandler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>

struct job job_table[GBS_MAXJOBS];

int current_job(void) {
    int biggest = 0;

    for (int j = 0; j < GBS_MAXJOBS; j++) {
        if (job_table[j].job_numb > biggest && job_table[j].pgid != 0) {
            biggest = job_table[j].job_numb;
        }
    }

    if (biggest == 0) return -1;
    return biggest;
}

int add_job(int ground, pid_t pgid, char *pipeline, int amount) {
    size_t pipeline_size;
    int biggest = current_job();
    if (biggest == -1) biggest = 0; /*if table is empty this will make 1st jobnumb be 1*/

    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].pgid == 0) {
            job_table[i].job_numb = biggest+1;
            job_table[i].pstate = PSTATE_RUNNING;
            job_table[i].ground = ground;
            job_table[i].pgid = pgid;
            job_table[i].pipeline = pipeline;
            job_table[i].amount = amount;
            return job_table[i].job_numb;
        }
    }

    return -1;
}

int remove_job(int job) {
    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].job_numb == job && job != 0) {
            memset(&job_table[i], 0, sizeof(struct job));
            free(job_table[i].pipeline);
            return job;
        }
    }

    return -1;
}

struct job *get_job(int job) {
    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].job_numb == job && job != 0) {
            return &job_table[i];
        }
    }

    return NULL;
}

void reap_jobs(void) {
    pid_t pid;
    int status;
    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].amount != 0) {
            while ((pid = waitpid(-job_table[i].pgid, &status, WNOHANG | WUNTRACED)) > 0) {
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    job_table[i].amount--;
                }else if (WIFSTOPPED(status)) {
                    job_table[i].pstate = PSTATE_STOPPED;
                }
            }
            if (job_table[i].amount == 0) job_table[i].pstate = PSTATE_DONE;
        }
    }
}

int cmp_jobs(const void *a, const void *b) {
    const struct job *x = a;
    const struct job *y = b;

    return (x->job_numb>y->job_numb) - (x->job_numb<y->job_numb);
}

void print_jobs(void) {
    sigset_t mask, prev_mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);

    sigprocmask(SIG_BLOCK, &mask, &prev_mask);
    struct job job_buffer[GBS_MAXARGS];
    int count = 0;
    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].job_numb != 0) {
            job_buffer[count++] = job_table[i];
        }
    }

    qsort(job_buffer, count, sizeof job_buffer[0], cmp_jobs);
    for (int i = 0; i<count; i++) {
        const char *state;
        switch (job_buffer[i].pstate) {
            case PSTATE_STOPPED:
                state = "Stopped";
                break;
            case PSTATE_RUNNING:
                state = "Running";
                break;
            default:
                state = "Done";
                break;
        }
        printf("[%d]  %s                 %s\n", job_buffer[i].job_numb, state, job_buffer[i].pipeline);

        if (job_buffer[i].pstate == PSTATE_DONE) remove_job(job_buffer[i].job_numb);
    }
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);
}