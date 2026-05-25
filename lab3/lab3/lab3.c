#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define PAGE_SIZE 256      /* Размер страницы в байтах  */
#define NUM_PAGES 256      /* Всего виртуальных страниц  */
#define NUM_FRAMES 256     /* Всего физических фреймов (столько же, сколько страниц) */
#define TLB_SIZE 16        /* Количество записей в буфере ассоциативной трансляции */

/* Физическая память: 256 фреймов, каждый по 256 байт */
static unsigned char phys_mem[NUM_FRAMES][PAGE_SIZE];

/* Структура записи таблицы страниц */
typedef struct {
    int present;   /* 1, если страница находится в физической памяти, иначе 0 */
    int pfn;       /* Номер физического фрейма (если present == 1) */
} page_table_entry;
static page_table_entry page_table[NUM_PAGES];   /* Таблица страниц */

/* Структура записи TLB */
typedef struct {
    int valid;    /* 1, если запись содержит корректную трансляцию */
    int vpn;      /* Виртуальный номер страницы */
    int pfn;      /* Соответствующий номер физического фрейма */
} tlb_entry;
static tlb_entry tlb[TLB_SIZE];   /* Буфер TLB (полностью ассоциативный) */
static int tlb_next;               /* Индекс для замещения по стратегии FIFO */

/* Список свободных физических фреймов */
static int free_frames[NUM_FRAMES];
static int free_count;             /* Количество свободных фреймов */

/* Статистика */
static int total_addresses = 0;    /* Всего обработанных адресов */
static int page_faults = 0;        /* Количество ошибок страниц */
static int tlb_hits = 0;           /* Количество попаданий в TLB */

/* Файл подкачки (BACKING STORE) */
static FILE *backing_store = NULL;


/* Инициализация списка свободных фреймов: все фреймы сначала свободны */
void init_free_frames(void) {
    for (int i = 0; i < NUM_FRAMES; i++) {
        free_frames[i] = i;
    }
    free_count = NUM_FRAMES;
}

/* Инициализация таблицы страниц: все страницы изначально не в памяти */
void init_page_table(void) {
    for (int i = 0; i < NUM_PAGES; i++) {
        page_table[i].present = 0;
        page_table[i].pfn = -1;   /* -1 означает "нет фрейма" */
    }
}

/* Инициализация TLB: все записи помечаются как недействительные */
void init_tlb(void) {
    for (int i = 0; i < TLB_SIZE; i++) {
        tlb[i].valid = 0;
    }
    tlb_next = 0;                 /* Начинаем замещение с первого элемента */
}

/* Поиск VPN в TLB.
   Возвращает 1, если найдено, и записывает номер фрейма в *pfn.
   Возвращает 0, если не найдено. */
int tlb_lookup(int vpn, int *pfn) {
    for (int i = 0; i < TLB_SIZE; i++) {
        if (tlb[i].valid && tlb[i].vpn == vpn) {
            *pfn = tlb[i].pfn;
            return 1;   /* Попадание в TLB */
        }
    }
    return 0;           /* Промах в TLB */
}

/* Вставка новой трансляции (vpn, pfn) в TLB.
   Используется стратегия замещения FIFO (первым пришёл - первым ушёл). */
void tlb_insert(int vpn, int pfn) {
    tlb[tlb_next].valid = 1;
    tlb[tlb_next].vpn = vpn;
    tlb[tlb_next].pfn = pfn;
    tlb_next = (tlb_next + 1) % TLB_SIZE;   /* Циклический сдвиг */
}

/* Вызывается, когда нужная страница отсутствует в физической памяти.
   Загружает страницу из файла подкачки в свободный фрейм,
   обновляет таблицу страниц и возвращает номер фрейма через *pfn. */
void handle_page_fault(int vpn, int *pfn) {
    /* Берём первый свободный фрейм из списка */
    if (free_count == 0) {
        fprintf(stderr, "Нет свободных фреймов\n");
        exit(1);
    }
    int frame = free_frames[--free_count];
    
    /* Читаем страницу с номером vpn из файла BACKING_STORE.bin.
       Страницы нумеруются с 0, каждая имеет размер PAGE_SIZE байт. */
    if (backing_store == NULL) {
        fprintf(stderr, "Файл подкачки не открыт\n");
        exit(1);
    }
    fseek(backing_store, vpn * PAGE_SIZE, SEEK_SET);
    size_t bytes_read = fread(phys_mem[frame], 1, PAGE_SIZE, backing_store);
    if (bytes_read != PAGE_SIZE) {
        fprintf(stderr, "Предупреждение: прочитано только %zu байт из %d для страницы %d\n",
                bytes_read, PAGE_SIZE, vpn);
    }
    
    /* Обновляем таблицу страниц: теперь страница присутствует и связана с этим фреймом */
    page_table[vpn].present = 1;
    page_table[vpn].pfn = frame;
    
    *pfn = frame;
    page_faults++;   /* Увеличиваем счётчик ошибок страниц */
}

/* Преобразует виртуальный адрес (16 бит) в физический адрес и считывает байт.
   Возвращает физический адрес через *phys_addr и значение байта (знаковое) через *value. */
void translate_address(uint16_t virt_addr, int *phys_addr, signed char *value) {
    /* Выделяем номер виртуальной страницы (старшие 8 бит) и смещение (младшие 8 бит) */
    int vpn = (virt_addr >> 8) & 0xFF;
    int offset = virt_addr & 0xFF;
    int pfn;
    
    /* Шпроверяем TLB */
    if (tlb_lookup(vpn, &pfn)) {
        tlb_hits++;   /* Попадание в TLB - трансляция найдена быстро */
    } else {
        /*  промах в TLB – обращаемся к таблице страниц */
        if (page_table[vpn].present) {
            /* Страница уже в памяти: берём номер фрейма из таблицы страниц */
            pfn = page_table[vpn].pfn;
        } else {
            /*  ошибка страницы - нужно загрузить страницу с диска */
            handle_page_fault(vpn, &pfn);
        }
        /* Заносим полученную трансляцию в TLB для будущих обращений */
        tlb_insert(vpn, pfn);
    }
    
    /* Формируем физический адрес */
    *phys_addr = pfn * PAGE_SIZE + offset;
    /* Читаем байт из физической памяти по этому адресу и приводим к знаковому типу */
    *value = (signed char) phys_mem[pfn][offset];
}

int main(int argc, char *argv[]) {
    /* Проверка аргументов командной строки */
    if (argc != 2) {
        fprintf(stderr, "Использование: %s addresses.txt\n", argv[0]);
        return 1;
    }
    
    /* Открываем файл с виртуальными адресами (текстовый, числа через пробел/перевод строки) */
    FILE *addr_file = fopen(argv[1], "r");
    if (!addr_file) {
        perror("Не удалось открыть файл адресов");
        return 1;
    }
    
    /* Открываем файл подкачки */
    backing_store = fopen("BACKING_STORE.bin", "rb");
    if (!backing_store) {
        perror("Не удалось открыть BACKING_STORE.bin");
        fclose(addr_file);
        return 1;
    }
    
    /* Инициализируем все структуры */
    init_free_frames();
    init_page_table();
    init_tlb();
    
    /* Читаем каждое 32-битное целое из файла адресов,
       но используем только младшие 16 бит (как требует спецификация) */
    uint32_t raw_addr;
    while (fscanf(addr_file, "%u", &raw_addr) == 1) {
        uint16_t virt_addr = raw_addr & 0xFFFF;
        int phys_addr;
        signed char value;
        
        translate_address(virt_addr, &phys_addr, &value);
        
        /* Выводим результат в формате, аналогичном correct.txt */
        printf("Virtual address: %u Physical address: %d Value: %d\n",
               virt_addr, phys_addr, (int)value);
        
        total_addresses++;
    }
    
    /* Вычисляем и выводим статистику */
    double page_fault_rate = (double)page_faults / total_addresses * 100.0;
    double tlb_hit_rate = (double)tlb_hits / total_addresses * 100.0;
    printf("Page fault rate: %.3f%%\n", page_fault_rate);
    printf("TLB hit rate: %.3f%%\n", tlb_hit_rate);
    
    /* Закрываем файлы */
    fclose(addr_file);
    fclose(backing_store);
    return 0;
}