#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#define NUM_SHOPS 5
#define NUM_BUYERS 3

// Глобальные данные
int shops[NUM_SHOPS];
pthread_mutex_t shop_mutexes[NUM_SHOPS];
volatile int running = 1; 

// Поток покупателя
void* buyer_thread(void* arg) {
    int demand = *(int*)arg;
    printf("Покупатель запущен с потребностью: %d\n", demand);

    while (demand > 0 && running) {
        int shop_found = 0;

        for (int i = 0; i < NUM_SHOPS; i++) {
            if (pthread_mutex_trylock(&shop_mutexes[i]) == 0) {
                if (shops[i] > 0) {
                    int taken = (shops[i] > demand) ? demand : shops[i];
                    shops[i] -= taken;
                    demand -= taken;

                    printf("Покупатель купил %d товаров в магазине %d. Осталось: %d\n",
                           taken, i, demand);

                    pthread_mutex_unlock(&shop_mutexes[i]);
                    shop_found = 1;
                    break;
                } else {
                    pthread_mutex_unlock(&shop_mutexes[i]);
                }
            }
        }

        if (!shop_found) {
            usleep(100000); // 0.1 сек
            continue;
        }

        if (demand > 0) {
            sleep(2); 
        }
    }

    printf("Покупатель завершился. Остаток потребности: %d\n", demand);
    return NULL;
}

// Поток погрузчика
void* loader_thread(void* arg) {
    while (running) {
        int shop_index = rand() % NUM_SHOPS;
        pthread_mutex_lock(&shop_mutexes[shop_index]);
        shops[shop_index] += 500;
        printf("Погрузчик добавил 500 товаров в магазин %d. Теперь: %d\n",
               shop_index, shops[shop_index]);
        pthread_mutex_unlock(&shop_mutexes[shop_index]);

        sleep(1);
    }

    return NULL;
}

int main() {
    srand(time(NULL));

    pthread_t buyer_threads[NUM_BUYERS];
    pthread_t loader_thread_id;
    for (int i = 0; i < NUM_SHOPS; i++) {
        shops[i] = 400 + rand() % 201; 
        pthread_mutex_init(&shop_mutexes[i], NULL);
    }

    int demands[NUM_BUYERS];
    for (int i = 0; i < NUM_BUYERS; i++) {
        demands[i] = 9000 + rand() % 2001; // от 9000 до 11000
        pthread_create(&buyer_threads[i], NULL, buyer_thread, &demands[i]);
    }
    pthread_create(&loader_thread_id, NULL, loader_thread, NULL);
    for (int i = 0; i < NUM_BUYERS; i++) {
        pthread_join(buyer_threads[i], NULL);
    }
    running = 0;
    pthread_join(loader_thread_id, NULL);
    printf("\n--- Все покупатели завершили работу ---\n");
    printf("Финальное состояние магазинов:\n");
    for (int i = 0; i < NUM_SHOPS; i++) {
        printf("Магазин %d: %d товаров\n", i, shops[i]);
        pthread_mutex_destroy(&shop_mutexes[i]);
    }

    return 0;
}
