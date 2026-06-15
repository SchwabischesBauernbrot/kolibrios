#include <stdio.h>
#include <sys/ksys.h>

#define NUM_THREADS 5
#define ITERATIONS  10

volatile int n = 1;

// Функция, которую выполняет каждый поток
void thread_writer()
{
    ksys_thread_t t;
    _ksys_thread_info(&t, -1);

    for (int i = 0; i < ITERATIONS; i++) {

        printf("[thread %ld] %d: ", t.pid, i + 1);
        puts("idk something...\n");
        _ksys_thread_yield();
    }

    n++;
}

int main()
{
    printf("=== Start console multithread test ===\n");

    // Создание потоков
    for (long i = 0; i < NUM_THREADS; i++) {
        if (_ksys_create_thread(thread_writer, 32 * 1024)==-1) {
            perror("can't crate thread\n");
            return 1;
        }
    }

    while (n < NUM_THREADS) {
        _ksys_thread_yield();
    }

    printf("=== Done ===\n");
    return 0;
}