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
#include <string.h>
struct job job_table[GBS_MAXJOBS];

int add_job(int ground, pid_t pgid, char *pipeline, int amount) {
    size_t pipeline_size;
    int biggest = 0;

    for (int j = 0; j < GBS_MAXJOBS; j++) {
        if (job_table[j].job_numb > biggest && job_table[j].pgid != 0) {
            biggest = job_table[j].job_numb;
        }
    }

    for (int i = 0; i < GBS_MAXJOBS; i++) {
        if (job_table[i].pgid == 0) {
            job_table[i].job_numb = biggest+1;
            job_table[i].pstate = PSTATE_RUNNING;
            job_table[i].ground = ground;
            job_table[i].pgid = pgid;
            pipeline_size = strlen(pipeline);
            memcpy(job_table[i].pipeline, pipeline, pipeline_size+1);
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