#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "myshell.h"

// cd - смена каталога / вывод текущего
void cmd_cd(char **args) {
    if (args[1] == NULL) {
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
        }
    } else {
        if (chdir(args[1]) != 0) {
            perror("cd");
        } else {
            setenv("PWD", args[1], 1);
        }
    }
}

// clr - очистка экрана 
void cmd_clr() {
    printf("\033[2J\033[1;1H");
}

// dir - вывод содержимого каталога 
void cmd_dir(char **args) {
    char *dir = args[1] ? args[1] : ".";
    DIR *d = opendir(dir);
    if (!d) {
        perror("dir");
        return;
    }
    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            printf("%s\n", entry->d_name);
        }
    }
    closedir(d);
}

// environ - вывод всех переменных среды 
void cmd_environ() {
    extern char **environ;
    for (char **env = environ; *env != NULL; env++) {
        printf("%s\n", *env);
    }
}

// echo - вывод комментария 
void cmd_echo(char **args) {
    if (args[1] == NULL) {
        printf("\n");
        return;
    }
    for (int i = 1; args[i] != NULL; i++) {
        printf("%s", args[i]);
        if (args[i + 1] != NULL) printf(" ");
    }
    printf("\n");
}

// help - вывод руководства 
void cmd_help() {
    printf("myshell - простая командная оболочка\n");
    printf("ВНУТРЕННИЕ КОМАНДЫ:\n");
    printf("  cd [dir]       - смена каталога / вывод текущего\n");
    printf("  clr            - очистка экрана\n");
    printf("  dir [dir]      - вывод содержимого каталога\n");
    printf("  environ        - вывод всех переменных окружения\n");
    printf("  echo [text]    - вывод текста\n");
    printf("  help           - вывод этой справки\n");
    printf("  pause          - ожидание нажатия Enter\n");
    printf("  quit           - выход из оболочки\n");
    printf("\nВНЕШНИЕ ПРОГРАММЫ:\n");
    printf("  Любая другая команда запускается как дочерний процесс\n");
    printf("  с переменной окружения parent=путь/к/myshell\n");
    printf("\nЗАПУСК:\n");
    printf("  ./myshell            - интерактивный режим\n");
    printf("  ./myshell batchfile  - выполнить команды из файла\n");
}

// pause - приостановка до Enter 
void cmd_pause() {
    printf("Press Enter to continue");
    fflush(stdout);
    while (getchar() != '\n');
}

// Выполнение внутренней команды
int exec_builtin(char **args) {
    if (strcmp(args[0], "quit") == 0) {
        exit(0);
    } else if (strcmp(args[0], "cd") == 0) {
        cmd_cd(args);
    } else if (strcmp(args[0], "clr") == 0) {
        cmd_clr();
    } else if (strcmp(args[0], "dir") == 0) {
        cmd_dir(args);
    } else if (strcmp(args[0], "environ") == 0) {
        cmd_environ();
    } else if (strcmp(args[0], "echo") == 0) {
        cmd_echo(args);
    } else if (strcmp(args[0], "help") == 0) {
        cmd_help();
    } else if (strcmp(args[0], "pause") == 0) {
        cmd_pause();
    } else {
        return 0;
    }
    return 1;
}