#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// flag-based lock (incorrect version for problem 1)
typedef struct {
    volatile int flag;
} lock_t;

void lock_init(lock_t *lock) {
    lock->flag = 0;
}

void lock_acquire(lock_t *lock) {
    // Broken implementation from flag.s in article
    while (lock->flag == 1) {
        ;
    }
    lock->flag = 1;
}

void lock_release(lock_t *lock) {
    lock->flag = 0;
}

// Shared data
int counter = 0;
lock_t my_lock;
int iterations = 1000;
int verbose = 0;

void *worker(void *arg) {
    int thread_id = *(int *)arg;
    
    for (int i = 0; i < iterations; i++) {
        lock_acquire(&my_lock);
        
        // Critical section
        int temp = counter;
        if (verbose && i % 100 == 0) {
            printf("Thread %d: counter = %d\n", thread_id, temp);
        }
        
        // Simulation 
        for (volatile int j = 0; j < 100; j++);
        
        counter = temp + 1;
        
        lock_release(&my_lock);
    }
    
    if (verbose) {
        printf("Thread %d done\n", thread_id);
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    int num_threads = 2;
    int opt;
    
    while ((opt = getopt(argc, argv, "t:i:v")) != -1) {
        switch (opt) {
            case 't':
                num_threads = atoi(optarg);
                break;
            case 'i':
                iterations = atoi(optarg);
                break;
            case 'v':
                verbose = 1;
                break;
            default:
                fprintf(stderr, "Usage: %s [-t threads] [-i iterations] [-v]\n", argv[0]);
                exit(1);
        }
    }
    
    printf("Testing BROKEN flag-based lock\n");
    printf("Running with %d threads, %d iterations each\n", num_threads, iterations);
    printf("Expected final counter value: %d\n", num_threads * iterations);
    
    lock_init(&my_lock);
    
    pthread_t threads[num_threads];
    int thread_ids[num_threads];
    
    // Create threads
    for (int i = 0; i < num_threads; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, worker, &thread_ids[i]);
    }
    
    // Join threads
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("\nFinal counter value: %d\n", counter);
    
    if (counter == num_threads * iterations) {
        printf("SUCCESS: Counter is correct (got lucky this run!)\n");
    } else {
        printf("FAILURE: Counter is incorrect! Race condition occurred.\n");
        printf("Lost updates: %d\n", (num_threads * iterations) - counter);
    }
    
    return 0;
}