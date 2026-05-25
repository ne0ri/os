#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "task.h"
#include "list.h"
#include "schedulers.h"
#include "cpu.h"

//"Голова" списка, глобальная, т.к. функциям add() и schedule() нужно видеть один и тот же список.
struct node *head = NULL;

//Функция добавления задачи в список
void add(char* name, int priority, int burst){
    
    Task *t = malloc(sizeof(Task)); //Выделяем память под задачу

    //Копируем имя задачи
    t->name = malloc(strlen(name) + 1);
    strcpy(t->name, name);

    //Заполняем поля структуры
    t->priority = priority;
    t->burst = burst;
    t->tid = 0; //индентификатор задачи

    insert(&head, t); //вставляем задачу в список
}

//Функция, в которой содержится главная логика алгоритма SJFs
void schedule() {
    if (head == NULL) return;

    // Сортировка пузырьком по приоритету (чем больше число приоритета тем он выше)
    int swapped;
    struct node *ptr;
    struct node *last_ptr = NULL;

    do {
        swapped = 0;
        ptr = head;
        while (ptr->next != last_ptr) {
            if (ptr->task->priority < ptr->next->task->priority) {
                // Меняем местами указатели на задачи, не трогая узлы списка
                Task *temp = ptr->task;
                ptr->task = ptr->next->task;
                ptr->next->task = temp;
                swapped = 1;
            }
            ptr = ptr->next;
        }
        last_ptr = ptr;
    } while (swapped);

    // Выполняем задачи в порядке возрастания burst
    struct node *p = head;
    while (p != NULL) {
        run(p->task, p->task->burst);
        p = p->next;
    }
}