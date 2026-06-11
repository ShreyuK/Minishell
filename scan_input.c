#include "main.h"

// Global variables
extern char prompt_str[];
extern char input_str[];
char* external_commands[200];
static int default_prompt = 1;
pid_t pid = 0;
int status;
Job* job_list = NULL;

/**
 * @brief Display the shell prompt
 */
static void handle_prompt() {
    char cwd_str[100];

    if (default_prompt) {
        printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt_str);
        if (getcwd(cwd_str, 100) != NULL) {
            printf(":" ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "$ ", cwd_str);
        }
    } else {
        printf("%s", prompt_str);
    }
}

/**
 * @brief Signal handler for SIGINT, SIGTSTP, and SIGCHLD
 * @param signum The signal number received
 */
void signal_handler(int signum) {
    if (signum == SIGINT) {
        if (pid == 0) {
            printf("\n");
            handle_prompt();
            fflush(stdout);
        }
    }
    if (signum == SIGTSTP) {
        if (pid == 0) {
            printf("\n");
            handle_prompt();
            fflush(stdout);
        } else {
            add_job(pid, input_str);
            printf("\n[%d]  Stopped\t\t%s\n", get_job_count() - 1, input_str);
            fflush(stdout);
        }
    }
    if (signum == SIGCHLD) {
        int status;
        pid_t terminated_pid;

        while ((terminated_pid = waitpid(-1, &status, WNOHANG)) > 0) {
            remove_job_by_pid(terminated_pid);
        }
    }
}

/**
 * @brief Main loop to scan user input and execute commands
 * @param prompt The prompt string to display
 * @param input_str Buffer to store user input
 */
void scan_input(char* prompt, char* input_str) {
    extract_external_commands(external_commands);

    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);

    while (1) {
        handle_prompt();

        if (fgets(input_str, 25, stdin) == NULL) {
            printf("\n");
            exit(0);
        }

        // Remove trailing newline
        input_str[strcspn(input_str, "\n")] = '\0';

        // Check for empty input
        if (input_str[0] == '\0') {
            continue;
        }

        // Check if input starts with "PS1="
        if (strncmp(input_str, "PS1=", 4) == 0) {
            // If there are no spaces after "PS1=", change the prompt
            if (strchr(input_str, ' ') == NULL) {
                // Copy everything after "PS1=" to prompt
                strcpy(prompt, input_str + 4);
                default_prompt = 0;
            } else {
                printf("Error: Invalid Prompt\n");
            }
            continue;
        }

        // Extract the command from the input string
        char* cmd = get_command(input_str);

        // Check the type of command (builtin, external, or not found)
        int ret = check_command_type(cmd);

        if (ret == BUILTIN) {
            execute_internal_commands(input_str);
        } else if (ret == EXTERNAL) {
            pid = fork();

            if (pid == -1) {
                perror("Fork failed");
                pid = 0;
            } else if (pid == 0) {
                // Child process - execute the external command
                signal(SIGINT, SIG_DFL);
                signal(SIGTSTP, SIG_DFL);
                signal(SIGCHLD, SIG_DFL);

                execute_external_commands(input_str);

            } else {
                // Parent process - wait for child to complete
                waitpid(pid, &status, WUNTRACED);
                pid = 0;
            }
        } else {
            printf("Command '%s' not found\n", cmd);
        }

        free(cmd);
    }
}
