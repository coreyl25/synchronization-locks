#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// Test-and-set lock (fixed implementation for problem 2)
typedef struct {
    volatile int flag;
} lock_t;

// Simulated atomic test-and-set instruction
pthread_mutex_t tas_mutex = PTHREAD_MUTEX_INITIALIZER;

int test_and_set(volatile int *ptr, int new_value) {
    pthread_mutex_lock(&tas_mutex);
    int old = *ptr;
    *ptr = new_value;
    pthread_mutex_unlock(&tas_mutex);
    return old;
}

void lock_init(lock_t *lock) {
    lock->flag = 0;
}

void lock_acquire(lock_t *lock) {
    while (test_and_set(&lock->flag, 1) == 1) {
        ;
    }
}

void lock_release(lock_t *lock) {
    lock->flag = 0;
}

// Shared data
int counter = 0;
lock_t my_lock;
int iterations = 1000;
int verbose = 0;
int spin_count = 0;

void *worker(void *arg) {
    int thread_id = *(int *)arg;
    int local_spins = 0;
    
    for (int i = 0; i < iterations; i++) {
        // Count spins while acquiring lock
        while (test_and_set(&my_lock.flag, 1) == 1) {
            local_spins++;
        }
        
        // Critical section
        int temp = counter;
        if (verbose && i % 100 == 0) {
            printf("Thread %d: counter = %d, spins = %d\n", thread_id, temp, local_spins);
        }
        
        // Simulation
        for (volatile int j = 0; j < 100; j++);
        
        counter = temp + 1;
        
        lock_release(&my_lock);
    }
    
    pthread_mutex_lock(&tas_mutex);
    spin_count += local_spins;
    pthread_mutex_unlock(&tas_mutex);
    
    if (verbose) {
        printf("Thread %d done (total spins: %d)\n", thread_id, local_spins);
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
    
    printf("Testing CORRECT test-and-set lock\n");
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
    printf("Total spin operations: %d\n", spin_count);
    printf("Average spins per lock acquisition: %.2f\n", 
           (double)spin_count / (num_threads * iterations));
    
    if (counter == num_threads * iterations) {
        printf("SUCCESS: Counter is correct!\n");
    } else {
        printf("FAILURE: Counter is incorrect!\n");
        printf("Lost updates: %d\n", (num_threads * iterations) - counter);
    }
    
    return 0;
}