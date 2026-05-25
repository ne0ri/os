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

//Функция, в которой содержится главная логика алгоритма FCFS
void schedule(){
    //Разворачиваем список, после добавления он изменился.. т.е был 1 - 2 - 3, стал 3 - 2 - 1 
    struct node *prev = NULL, *cur = head, *next = NULL;
    while(cur != NULL){
        next = cur->next; //запоминаем следующий элемент
        cur->next = prev; //разворачиваем ссылку
        prev = cur; //сдвигаем предыдущий
        cur = next; //сдвигаем текущий
    }
    head = prev;

    //Выполняем задачи по очереди
    struct node *p = head;
    while (p != NULL) {
        run(p->task, p->task->burst);
        p = p->next;
    }

}