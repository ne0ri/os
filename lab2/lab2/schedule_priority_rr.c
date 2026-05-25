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

void schedule() {
    if (head == NULL) return;

    //Внешний цикл: обрабатываем приоритеты от 10 до 1
    for (int p = 10; p >= 1; p--) {
        int still_active = 1;

        //Внутренний цикл: симуляция RR внутри одной группы приоритета
        while (still_active) {
            still_active = 0;
            struct node *curr = head;

            while (curr != NULL) {
                // Берем только задачи текущего приоритета, которые еще не завершены
                if (curr->task->priority == p && curr->task->burst > 0) {
                    int slice = (curr->task->burst < QUANTUM) ? curr->task->burst : QUANTUM;

                    run(curr->task, slice);
                    curr->task->burst -= slice;

                    // Если задача еще требует ЦП, значит группа еще активна
                    if (curr->task->burst > 0) {
                        still_active = 1;
                    }
                }
                curr = curr->next;
            }
        }
    }
}