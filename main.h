#ifndef MAIN_H
#define MAIN_H

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdio_ext.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUILTIN 1
#define EXTERNAL 2
#define NO_COMMAND 3

#define ANSI_COLOR_RED "\x1b[31;1m"
#define ANSI_COLOR_GREEN "\x1b[32;1m"
#define ANSI_COLOR_YELLOW "\x1b[33;1m"
#define ANSI_COLOR_BLUE "\x1b[34;1m"
#define ANSI_COLOR_MAGENTA "\x1b[35;1m"
#define ANSI_COLOR_CYAN "\x1b[36;1m"
#define ANSI_COLOR_RESET "\x1b[0m"

typedef struct job {
    int pid;
    char cmd[100];
    struct job* next;
} Job;

extern Job* job_list;

#define SUCCESS 0
#define FAILURE -1

void scan_input(char* prompt, char* input_string);
char* get_command(char* input_string);

// void copy_change(char* prompt, char* input_string);

int check_command_type(char* command);
// void echo(char* input_string, int status);
void execute_internal_commands(char* input_string);
void execute_external_commands(char* input_string);
void signal_handler(int sig_num);
void extract_external_commands(char** external_commands);

// Job management functions
int add_job(int pid, char cmd[]);
int remove_first_job(void);
int remove_job_by_pid(int pid);
void print_jobs(void);
Job* get_last_stopped_job(void);
int get_job_count(void);

#endif