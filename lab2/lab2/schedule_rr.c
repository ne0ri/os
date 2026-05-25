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

void schedule(){
    if(head == NULL) return;

    //Разворачиваем список, после добавления он изменился.. т.е был 1 - 2 - 3, стал 3 - 2 - 1 
    struct node *prev = NULL, *cur = head, *next = NULL;
    while(cur != NULL){
        next = cur->next; //запоминаем следующий элемент
        cur->next = prev; //разворачиваем ссылку
        prev = cur; //сдвигаем предыдущий
        cur = next; //сдвигаем текущий
    }
    head = prev;

    //Главный цикл RR: работает, пока в списке есть задачи
    while (head != NULL) {
        Task *current = head->task;

        // Определяем, сколько времени дать задаче в этом кванте
        int slice = (current->burst < QUANTUM) ? current->burst : QUANTUM;

        // Выполняем задачу
        run(current, slice);

        // Уменьшаем оставшееся время
        current->burst -= slice;

        if (current->burst == 0) {
            // Задача завершилась - удаляем из начала списка
            head = head->next;
            // Память не освобождаем для простоты (как в остальном фреймворке)
        } else {
            //Задача не завершилась -  перемещаем её в конец очереди
            struct node *temp = head;
            head = head->next;      // убираем из головы
            
            temp->next = NULL;      // замыкаем её как последний элемент
            
            // Ищем конец списка и прикрепляем задачу туда
            struct node *tail = head;
            while (tail->next != NULL) {
                tail = tail->next;
            }
            tail->next = temp;
        }
    }
}