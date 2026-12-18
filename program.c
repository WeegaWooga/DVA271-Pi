#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <i2c/smbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>

atomic_bool running = true;

int data = 0;
pthread_mutex_t lock;

int pthread_create(pthread_t *restrict thread, const pthread_attr_t *restrict attr, void *(*start_routine)(void *), void *restrict arg);

int pthread_join(pthread_t thread, void **retval);

void *thread_function(void *arg) 
{
    /*
    int *n = arg;
    if (n == NULL)
    {
        printf("Hello from thread!\n");
    }
    else
    {
        printf("%d\n", *n);
    }
    */

    int *id = arg;
    //int rand_int = 1 + (rand() % 10);
    printf("Hello from Id: %d\n", *id);
    sleep(1+(rand()%10));
    printf("Goodbye from Id: %d\n", *id);

    return NULL;
} 

void *ping_thread_function(void *arg) 
{
    while (1) {
        printf("Ping thread...\n");
        sleep(1);
    }
    return NULL;
}

int pthread_cancel(pthread_t thread);

//void upp_2(void);
//void upp_1(void);

void upp_1(void)
{
    
    //pthread_t thread;
    pthread_t threads[10];
    pthread_t ping_thread;
    int ids[10];

    pthread_create(&ping_thread, NULL, ping_thread_function, NULL);

    for (int i = 0; i < 10; i++)
    {  
        ids[i] = i+1;
        pthread_create(&threads[i], NULL, thread_function, &ids[i]);
    }

    for (int i = 0; i < 10; i++)
    {
        pthread_join(threads[i], NULL);
    }

    pthread_cancel(ping_thread);
    pthread_join(ping_thread, NULL);
    /*
    int arg = 3;
    pthread_create(&thread, NULL, thread_function, NULL);
    pthread_join(thread, NULL);

    //pthread_create(&thread, NULL, thread_function, NULL);
    //sleep(0.0001);

    pthread_create(&thread, NULL, thread_function, &arg);
    pthread_join(thread, NULL);
    */
}

void *update_data(void *arg)
{
    while(running)
    {
        printf("Printing new data\n");

        pthread_mutex_lock(&lock);
        data = (1+rand()%10);
        sleep(1+rand()%10);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *read_data(void *arg)
{
    while(running)
    {
        pthread_mutex_lock(&lock);
        printf("data: %d\n", data);
        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}


void upp_2(void)
{
    pthread_mutex_init(&lock, NULL);

    pthread_t producent;
    pthread_t konsument;
    
    pthread_create(&producent, NULL, update_data, NULL);
    pthread_create(&konsument, NULL, read_data, NULL);
    
    sleep(30);

    //pthread_cancel(producent);
    //pthread_cancel(konsument);
    running = false;

    pthread_join(producent, NULL);
    pthread_join(konsument, NULL);
    
    pthread_mutex_destroy(&lock);
    printf("Finished upp 2\n");
}

// upp3
//a)
#define NS_PER_S 1000000000L
#define PERIOD_NS 10000000L // 10 ms
#define N 1000

long latency[N];

/* Lägg till ns nanosekunder till t */
void add_ns(struct timespec *t, long ns) {
    t->tv_nsec += ns;
    while (t->tv_nsec >= NS_PER_S) {
        t->tv_nsec -= NS_PER_S;
        t->tv_sec++;
    }
}

/* Returnerar a - b i nanosekunder */
long diff_ns(const struct timespec *a, const struct timespec *b) {
    return (a->tv_sec - b->tv_sec) * NS_PER_S + (a->tv_nsec - b->tv_nsec);
}

void *relative_wait(void *arg)
{
    struct timespec next, now;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (int i = 0; i < 1000; i++) {
        add_ns(&next, PERIOD_NS);
        usleep(10000);
        clock_gettime(CLOCK_MONOTONIC, &now);
        latency[i] = diff_ns(&now, &next);
    }
    return NULL;
}

void *absolute_wait(void *arg)
{
    struct timespec next, now;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (int i = 0; i < N; i++) {
        add_ns(&next, PERIOD_NS);
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        clock_gettime(CLOCK_MONOTONIC, &now);
        latency[i] = diff_ns(&now, &next);
    }
    return NULL;
}


void upp_3(void)
{
    pthread_t thread;
    
    pthread_attr_t attr;
    struct sched_param param = { .sched_priority = 80 };

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    pthread_attr_setschedparam(&attr, &param);

    int err = pthread_create(&thread, &attr, relative_wait, NULL);
    if (err != 0) {
        printf("pthread_create: %s\n", strerror(err));
    }
    pthread_attr_destroy(&attr);
    
    // ändra nedan mellan absolute_wait och relative_wait beroende på vilken man vill köra
    pthread_create(&thread, &attr, absolute_wait, NULL);
    pthread_join(thread, NULL);

    long sum = 0;
    long min = latency[0], max = latency[0];

    for (int i = 0; i < N; i++)
    {
        if (latency[i] < min)
        {
            min = latency[i];
        }
        if (latency[i] > max)
        {
            max = latency[i];
        }
        sum += latency[i];
    }
    printf("Medel: %.1f us\n", sum/(double)N/1000.0);
    printf("Min: %.1f us\n", min/1000.0);
    printf("Max %.1f us\n", max/1000.0); // dela med tusen för att göra om från nanoskeunder till mikrosekunder
}

int main(void)
{
    srand(time(NULL));
    //upp_2();
    //upp_1();
    upp_3();
    
    return 0;
}


