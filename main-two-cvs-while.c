#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <assert.h>
#include <sys/time.h>
#include <string.h>

// Shared buffer
int buffer[10]; // MAX buffer size
int fill_ptr = 0;
int use_ptr = 0;
int count = 0;
int MAX = 1; // default buffer size

// Synchronization primitives
pthread_cond_t empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t fill = PTHREAD_COND_INITIALIZER;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Configuration
int loops = 1;
int verbose = 0;
int num_full = 0;

// Sleep configuration
typedef struct {
    int before_lock;
    int after_lock;
    int before_check;
    int before_wait;
    int after_wait;
    int before_get;
    int after_get;
} sleep_config_t;

sleep_config_t consumer_sleep = {0, 0, 0, 0, 0, 0, 0};

void put(int value) {
    buffer[fill_ptr] = value;
    fill_ptr = (fill_ptr + 1) % MAX;
    count++;
    num_full++;
}

int get() {
    int tmp = buffer[use_ptr];
    use_ptr = (use_ptr + 1) % MAX;
    count--;
    num_full--;
    return tmp;
}

void *producer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < loops; i++) {
        pthread_mutex_lock(&mutex);
        while (count == MAX) {
            pthread_cond_wait(&empty, &mutex);
        }
        put(i);
        if (verbose) {
            printf("Producer %d: put %d (count=%d)\n", id, i, count);
        }
        pthread_cond_signal(&fill);
        pthread_mutex_unlock(&mutex);
    }
    if (verbose) {
        printf("Producer %d: done\n", id);
    }
    return NULL;
}

void *consumer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < loops; i++) {
        if (consumer_sleep.before_lock) sleep(consumer_sleep.before_lock);
        
        pthread_mutex_lock(&mutex);
        
        if (consumer_sleep.after_lock) sleep(consumer_sleep.after_lock);
        if (consumer_sleep.before_check) sleep(consumer_sleep.before_check);
        
        while (count == 0) {
            if (consumer_sleep.before_wait) sleep(consumer_sleep.before_wait);
            pthread_cond_wait(&fill, &mutex);
            if (consumer_sleep.after_wait) sleep(consumer_sleep.after_wait);
        }
        
        if (consumer_sleep.before_get) sleep(consumer_sleep.before_get);
        int tmp = get();
        if (consumer_sleep.after_get) sleep(consumer_sleep.after_get);
        
        if (verbose) {
            printf("Consumer %d: got %d (count=%d)\n", id, tmp, count);
        }
        
        pthread_cond_signal(&empty);
        pthread_mutex_unlock(&mutex);
    }
    if (verbose) {
        printf("Consumer %d: done\n", id);
    }
    return NULL;
}

void parse_sleep_string(char *str, sleep_config_t *config) {
    if (str == NULL) return;
    int values[7] = {0};
    int count = 0;
    char *token = strtok(str, ",");
    while (token != NULL && count < 7) {
        values[count++] = atoi(token);
        token = strtok(NULL, ",");
    }
    config->before_lock = values[0];
    config->after_lock = values[1];
    config->before_check = values[2];
    config->before_wait = values[3];
    config->after_wait = values[4];
    config->before_get = values[5];
    config->after_get = values[6];
}

int main(int argc, char *argv[]) {
    int num_producers = 1;
    int num_consumers = 1;
    
    // Parse command line arguments
    int opt;
    while ((opt = getopt(argc, argv, "p:c:m:l:vC:")) != -1) {
        switch (opt) {
            case 'p':
                num_producers = atoi(optarg);
                break;
            case 'c':
                num_consumers = atoi(optarg);
                break;
            case 'm':
                MAX = atoi(optarg);
                if (MAX > 10) MAX = 10;
                break;
            case 'l':
                loops = atoi(optarg);
                break;
            case 'v':
                verbose = 1;
                break;
            case 'C':
                parse_sleep_string(optarg, &consumer_sleep);
                break;
            default:
                fprintf(stderr, "Usage: %s [-p producers] [-c consumers] [-m buffer_size] [-l loops] [-v] [-C sleep_config]\n", argv[0]);
                exit(1);
        }
    }
    
    printf("Running with %d producer(s), %d consumer(s), buffer size %d, %d loops\n",
           num_producers, num_consumers, MAX, loops);
    
    pthread_t prod_threads[num_producers];
    pthread_t cons_threads[num_consumers];
    int prod_ids[num_producers];
    int cons_ids[num_consumers];
    
    struct timeval start, end;
    gettimeofday(&start, NULL);
    
    // Create producer threads
    for (int i = 0; i < num_producers; i++) {
        prod_ids[i] = i;
        pthread_create(&prod_threads[i], NULL, producer, &prod_ids[i]);
    }
    
    // Create consumer threads
    for (int i = 0; i < num_consumers; i++) {
        cons_ids[i] = i;
        pthread_create(&cons_threads[i], NULL, consumer, &cons_ids[i]);
    }
    
    // Join all threads
    for (int i = 0; i < num_producers; i++) {
        pthread_join(prod_threads[i], NULL);
    }
    for (int i = 0; i < num_consumers; i++) {
        pthread_join(cons_threads[i], NULL);
    }
    
    gettimeofday(&end, NULL);
    long seconds = end.tv_sec - start.tv_sec;
    long micros = end.tv_usec - start.tv_usec;
    double elapsed = seconds + micros / 1e6;
    
    printf("Elapsed time: %.3f seconds\n", elapsed);
    printf("Final num_full: %d\n", num_full);
    
    return 0;
}