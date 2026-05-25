#include <pthread.h>               
#include <stdlib.h>
#include <stdio.h>
#include <semaphore.h>             
#include "threadpool.h"

#define QUEUE_SIZE 10              // ёмкость очереди
#define NUM_THREADS 3              // количество рабочих потоков

typedef struct {
    void (*function)(void *);      // функция, которую выполнит поток
    void *arg;                     // её аргумент
} task_t;

static task_t queue[QUEUE_SIZE];   // статическая очередь (циклический буфер)
static int head = 0;               // позиция чтения
static int tail = 0;               // позиция записи
static int count = 0;              // текущее число задач в очереди

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;  // защита очереди
static sem_t work_available;       // семафор: количество задач (0 = нет задач, >0 = есть)
static volatile int shutdown_flag = 0;   // флаг остановки пула
static pthread_t workers[NUM_THREADS];   // массив потоков

// Добавить задачу в очередь (вызывается под мьютексом)
static void enqueue(task_t t) {
    queue[tail] = t;
    tail = (tail + 1) % QUEUE_SIZE;
    count++;
}

// Извлечь задачу из очереди (вызывается под мьютексом)
static task_t dequeue(void) {
    task_t t = queue[head];
    head = (head + 1) % QUEUE_SIZE;
    count--;
    return t;
}

// Функция рабочего потока
void *worker(void *arg) {
    (void)arg;
    while (1) {
        sem_wait(&work_available);          // ждём, пока семафор >0 (есть задачи)
        pthread_mutex_lock(&mutex);         // берём мьютекс для работы с очередью

        if (shutdown_flag && count == 0) {  // если пул завершается и очередь пуста
            pthread_mutex_unlock(&mutex);
            break;                          // выход из потока
        }

        task_t task = dequeue();            // забираем задачу
        pthread_mutex_unlock(&mutex);       // отпускаем мьютекс (не блокируем других)

        task.function(task.arg);            // ВЫПОЛНЯЕМ ЗАДАЧУ (вне мьютекса)
    }
    return NULL;
}

// Инициализация пула
void pool_init(void) {
    sem_init(&work_available, 0, 0);        // семафор = 0 (задач пока нет)
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&workers[i], NULL, worker, NULL);
    }
}

// Отправить задачу в пул
int pool_submit(void (*somefunction)(void *p), void *p) {
    task_t new_task = {somefunction, p};
    pthread_mutex_lock(&mutex);

    if (count == QUEUE_SIZE) {              // очередь переполнена
        pthread_mutex_unlock(&mutex);
        return 1;                           // ошибка (задача не принята)
    }

    enqueue(new_task);                      // добавили задачу в очередь
    pthread_mutex_unlock(&mutex);
    sem_post(&work_available);              // увеличили семафор -> будим один поток
    return 0;                               // успех
}

// Останов пула (ждём завершения всех задач и потоков)
void pool_shutdown(void) {
    pthread_mutex_lock(&mutex);
    shutdown_flag = 1;                      // включаем флаг "пора выходить"
    pthread_mutex_unlock(&mutex);

    for (int i = 0; i < NUM_THREADS; i++) {
        sem_post(&work_available);          // дополнительно будим каждый поток
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(workers[i], NULL);     // ждём, пока все потоки завершатся
    }

    sem_destroy(&work_available);
    pthread_mutex_destroy(&mutex);
}

// Эта функция объявлена в threadpool.h, но в нашем коде не используется.
// Оставлена для совместимости.
void execute(void (*somefunction)(void *p), void *p) {
    somefunction(p);
}