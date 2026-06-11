#include "main.h"

/**
 * @brief Add a new job to the list
 * @param pid The PID of the job
 * @param cmd The command of the job
 * @return SUCCESS if the job was added, FAILURE otherwise
 */
int add_job(int pid, char cmd[]) {
    Job* newJob = malloc(sizeof(Job));
    if (newJob == NULL)
        return FAILURE;

    newJob->pid = pid;
    strcpy(newJob->cmd, cmd);
    newJob->next = job_list;
    job_list = newJob;

    return SUCCESS;
}

/**
 * @brief Remove the first job from the list
 * @return SUCCESS if the job was removed, FAILURE otherwise
 */
int remove_first_job() {
    if (job_list == NULL)
        return FAILURE;

    Job* temp = job_list;
    job_list = job_list->next;
    free(temp);

    return SUCCESS;
}

/**
 * @brief Remove a job from the list by its PID
 * @param pid The PID of the job to remove
 * @return SUCCESS if the job was removed, FAILURE otherwise
 */
int remove_job_by_pid(int pid) {
    if (job_list == NULL)
        return FAILURE;

    if (job_list->pid == pid) {
        return remove_first_job();
    }

    return FAILURE;
}

/**
 * @brief Print all jobs in the list
 */
void print_jobs() {
    Job* curr = job_list;
    int i = 1;
    while (curr) {
        printf("[%d]  Stopped \t\t %s\n", i++, curr->cmd);
        curr = curr->next;
    }
}

/**
 * @brief Get the last stopped job
 * @return A pointer to the last stopped job, or NULL if none exists
 */
Job* get_last_stopped_job() {
    return job_list;
}

/**
 * @brief Get the number of jobs in the list
 * @return The number of jobs in the list
 */
int get_job_count() {
    int count = 1;
    Job* curr = job_list;
    while (curr) {
        count++;
        curr = curr->next;
    }
    return count;
}
