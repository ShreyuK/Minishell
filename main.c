/**
 * Title: Minishell
 * Name: Shreyas Manoj Kotian
 * Date: 11/06/2024
 * Description: A simple shell implementation in C that allows users to execute
 * commands and navigate the file system.
 */

#include "main.h"

char prompt_str[] = "Minishell";
char input_str[25];

int main() {
    system("clear");

    scan_input(prompt_str, input_str);

    return 0;
}