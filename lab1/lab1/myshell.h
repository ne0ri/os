#ifndef MYSHELL_H
#define MYSHELL_H

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <dirent.h>
#include <limits.h>
#include <errno.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define MAX_CMD_LEN 1024
#define MAX_ARGS 64

// Глобальная переменная для пути к оболочке
extern char *shell_path;

// Функция парсинга командной строки
int parse_command(char *cmd, char **args);

// Проверка, является ли команда внутренней
int is_builtin(char *cmd);

// Выполнение внутренней команды
int exec_builtin(char **args);

// Выполнение внешней программы
void exec_external(char **args);

// Вывод приглашения с текущим путём
void print_prompt();

// Внутренние команды
void cmd_cd(char **args);
void cmd_clr();
void cmd_dir(char **args);
void cmd_environ();
void cmd_echo(char **args);
void cmd_help();
void cmd_pause();

#endif