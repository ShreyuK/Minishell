#include "main.h"

// Global variables
extern char* external_commands[];
extern pid_t pid;
extern int status;

// List of builtin commands
char* builtins[] = {
    "echo",    "printf",   "read",    "cd",     "pwd",   "pushd",  "popd",
    "dirs",    "let",      "eval",    "set",    "unset", "export", "declare",
    "typeset", "readonly", "getopts", "source", "exit",  "exec",   "shopt",
    "caller",  "true",     "type",    "hash",   "bind",  "help",   "jobs",
    "fg",      "bg",       NULL};

/**
 * @brief Extract external commands from a file and store them in an array
 * @param external_commands Array to store the extracted external commands
 */
void extract_external_commands(char** external_commands) {
    int fd = open("external_commands.txt", O_RDONLY);
    if (fd == -1) {
        perror("Error opening file");
        return;
    }

    char buffer[2048];
    int bytesRead = read(fd, buffer, sizeof(buffer) - 1);
    buffer[bytesRead] = '\0';
    int cmd_count = 0;

    char* token = strtok(buffer, "\n");
    while (token != NULL) {
        char* ptr = token;
        while (*ptr) {
            if (*ptr == '\r') {
                *ptr = '\0';
                break;
            }
            ptr++;
        }
        external_commands[cmd_count++] = strdup(token);
        token = strtok(NULL, "\n");
    }

    external_commands[cmd_count] = NULL;

    close(fd);
}

/**
 * @brief Extract the command from the user input string
 * @param input_str The user input string
 */
char* get_command(char* input_str) {
    // Allocate memory for the command
    char* cmd = malloc(20 * sizeof(char));
    if (cmd == NULL) {
        perror("Memory allocation failed");
        return NULL;
    }

    char* p = input_str;
    int i = 0;

    // while (*p == ' ' || *p == '\t') p++;

    while (*p != '\0' && *p != ' ' && *p != '\t' && i < 19) {
        cmd[i++] = *p++;
    }

    cmd[i] = '\0';

    return cmd;
}

/**
 * @brief Check if the command is a builtin, external, or not found
 * @param cmd The command to check
 */
int check_command_type(char* cmd) {
    if (cmd == NULL) {
        return NO_COMMAND;
    }

    // Check if command contains a path separator (./ or /)
    if (strchr(cmd, '/') != NULL) {
        // Check if the file exists and is executable
        if (access(cmd, X_OK) == 0) {
            return EXTERNAL;
        } else {
            // File exists but not executable, or doesn't exist
            return NO_COMMAND;
        }
    }

    // Compare with builtin commands
    for (int i = 0; builtins[i] != NULL; i++) {
        if (strcmp(cmd, builtins[i]) == 0) {
            return BUILTIN;
        }
    }

    // Compare with external commands
    for (int i = 0; external_commands[i] != NULL; i++) {
        if (strcmp(cmd, external_commands[i]) == 0) {
            return EXTERNAL;
        }
    }

    return NO_COMMAND;
}

/**
 * @brief Execute external commands, handling pipes if present
 * @param input_str The user input string containing the command and arguments
 */
void execute_external_commands(char* input_str) {
    int pipe_count = 0;

    char* args[20];
    int arg_count = 0;

    // Copy of input_str
    char temp[100];
    strcpy(temp, input_str);

    // Parse arguments
    char* token = strtok(temp, " \t");
    while (token != NULL) {
        if (strcmp(token, "|") == 0) {
            pipe_count++;
        }
        args[arg_count++] = token;
        token = strtok(NULL, " \t");
    }
    args[arg_count] = NULL;

    if (pipe_count == 0) {
        // Child process

        // Execute the command
        execvp(args[0], args);

        // If execvp returns, there was an error
        perror("Execution failed");
        exit(1);
    } else {
        int cmd_count = pipe_count + 1;

        // Replace pipe tokens with NULL to separate commands
        for (int i = 0; i < arg_count; i++) {
            if (strcmp(args[i], "|") == 0) {
                args[i] = NULL;
            }
        }

        int prev_pipe_fd = -1;
        int pipe_fd[2];

        for (int i = 0; i < cmd_count; i++) {
            // Create pipe for all except the last command
            if (i < cmd_count - 1) {
                if (pipe(pipe_fd) == -1) {
                    perror("Pipe creation failed");
                    exit(1);
                }
            }

            pid_t pid = fork();

            if (pid == -1) {
                perror("Fork failed");
                exit(1);
            }

            if (pid == 0) {
                // Child process

                // Redirect input from previous pipe if exists
                if (prev_pipe_fd != -1) {
                    dup2(prev_pipe_fd, STDIN_FILENO);
                    close(prev_pipe_fd);
                }

                // Redirect output to current pipe if not the last command
                if (i < cmd_count - 1) {
                    dup2(pipe_fd[1], STDOUT_FILENO);
                    close(pipe_fd[0]);
                    close(pipe_fd[1]);
                }

                // Find the start of the current command
                int start = 0;
                for (int j = 0; j < i; j++) {
                    while (args[start] != NULL) start++;
                    start++;
                }

                // Execute the command
                execvp(args[start], &args[start]);

                // If execvp returns, there was an error
                perror("Command execution failed");
                exit(1);
            }

            // Parent process
            // Close previous pipe's read end if it exists
            if (prev_pipe_fd != -1) {
                close(prev_pipe_fd);
            }

            // Close the write end of current pipe and save the read end for
            // next iteration
            if (i < cmd_count - 1) {
                close(pipe_fd[1]);
                prev_pipe_fd = pipe_fd[0];
            }
        }

        // Close the last pipe's read end
        if (prev_pipe_fd != -1) {
            close(prev_pipe_fd);
        }

        // Wait for all child processes to complete
        for (int i = 0; i < cmd_count; i++) {
            wait(NULL);
        }

        exit(0);
    }
}

/**
 * @brief Execute builtin commands based on user input
 * @param input_string The user input string containing the command and
 * arguments
 */
void execute_internal_commands(char* input_string) {
        if (strcmp(input_string, "exit") == 0) {
        if (get_last_stopped_job()) {
            printf("There are stopped jobs.\n");
        } else {
            exit(0);
        }

    }

    else if (strncmp(input_string, "cd", 2) == 0) {
        const char* path = input_string + 3;
        if (path[0] == '\0') {
            path = getenv("HOME");
        }
        if (chdir(path) != 0) {
            perror("cd");
        }
    }

    else if (strcmp(input_string, "pwd") == 0) {
        char cwd_str[200];
        if (getcwd(cwd_str, sizeof(cwd_str))) {
            printf("%s\n", cwd_str);
        }
    }

    else if (strcmp(input_string, "echo $$") == 0) {
        printf("%d\n", getpid());
    }

    else if (strcmp(input_string, "echo $?") == 0) {
        // printf("%d\n", WEXITSTATUS(status));

        if (WIFEXITED(status)) {
            printf("%d\n", WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("%d\n", 128 + WTERMSIG(status));  // Bash behavior
        } else if (WIFSTOPPED(status)) {
            printf("%d\n", 128 + WSTOPSIG(status));  // For stopped processes
        } else {
            printf("0\n");
        }
        status = 0;
    }

    else if (strcmp(input_string, "echo $SHELL") == 0) {
        printf("%s\n", getenv("SHELL"));
    }

    else if (strcmp(input_string, "jobs") == 0) {
        // print_list(head);
        print_jobs();
    }

    else if (strcmp(input_string, "fg") == 0) {
        Job* job = get_last_stopped_job();
        if (job) {
            printf("%s\n", job->cmd);

            // Send SIGCONT to resume the job
            kill(job->pid, SIGCONT);

            // Wait for the job to complete or stop again
            int job_status;
            waitpid(job->pid, &job_status, WUNTRACED);

            // Job completed, remove from list
            remove_first_job();

        } else {
            printf("fg: No stopped jobs\n");
        }

    }

    else if (strcmp(input_string, "bg") == 0) {
        Job* job = get_last_stopped_job();
        if (job) {
            printf("%s &\n", job->cmd);

            // Send SIGCONT to resume the job in background
            kill(job->pid, SIGCONT);

        } else {
            printf("bg: No stopped jobs\n");
        }
    }
}