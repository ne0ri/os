#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "myshell.h"

char *shell_path = NULL;

// Вывод приглашения
void print_prompt() {
    printf("myshell> ");
    fflush(stdout);
}

// Разбор строки на аргументы 
int parse_command(char *cmd, char **args) {
    char *token;
    int i = 0;
    token = strtok(cmd, " \t\n");
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i++] = token;
        token = strtok(NULL, " \t\n");
    }
    args[i] = NULL;
    return i;
}

// Проверка, является ли команда внутренней
int is_builtin(char *cmd) {
    return (strcmp(cmd, "cd") == 0 || strcmp(cmd, "clr") == 0 ||
            strcmp(cmd, "dir") == 0 || strcmp(cmd, "environ") == 0 ||
            strcmp(cmd, "echo") == 0 || strcmp(cmd, "help") == 0 ||
            strcmp(cmd, "pause") == 0 || strcmp(cmd, "quit") == 0);
}

// Выполнение внешней программы 
void exec_external(char **args) {
    pid_t pid = fork();
    if (pid == 0) {
        // Дочерний процесс: устанавливаем parent
        setenv("parent", shell_path, 1);
        execvp(args[0], args);
        perror("execvp");
        exit(1);
    } else if (pid > 0) {
        wait(NULL); // синхронное выполнение
    } else {
        perror("fork");
    }
}

// Основной цикл обработки команд
void process_input(FILE *input_stream, int interactive) {
    char line[MAX_CMD_LEN];
    char *args[MAX_ARGS];

    while (1) {
        if (interactive) print_prompt();

        if (fgets(line, sizeof(line), input_stream) == NULL) {
            break; 
        }

        line[strcspn(line, "\n")] = '\0'; // убираем \n

        int argc = parse_command(line, args);
        if (argc == 0) continue;

        if (is_builtin(args[0])) {
            exec_builtin(args);
        } else {
            exec_external(args);
        }
    }
}

int main(int argc, char *argv[]) {
    // Получаем полный путь к myshell 
    char realpath_buf[PATH_MAX];
    if (realpath(argv[0], realpath_buf) == NULL) {
        // Если realpath не работает, используем argv[0] как есть
        snprintf(realpath_buf, PATH_MAX, "%s", argv[0]);
    }
    shell_path = strdup(realpath_buf);
    setenv("shell", shell_path, 1);

    // Пакетный или интерактивный режим 
    if (argc == 2) {
        FILE *batch = fopen(argv[1], "r");
        if (!batch) {
            fprintf(stderr, "myshell: cannot open '%s'\n", argv[1]);
            return 1;
        }
        process_input(batch, 0);
        fclose(batch);
    } else {
        process_input(stdin, 1);
    }

    free(shell_path);
    return 0;
}