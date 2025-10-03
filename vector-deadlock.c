#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <assert.h>
#include <sys/time.h>

// Vector structure
typedef struct {
    int *data;
    int size;
    pthread_mutex_t lock;
} vector_t;

// Configuration
int loops = 1;
int num_threads = 2;
int verbose = 0;
int enable_deadlock = 0;

vector_t *vectors[10];
int num_vectors = 2;

void vector_init(vector_t *v, int size) {
    v->data = malloc(size * sizeof(int));
    v->size = size;
    for (int i = 0; i < size; i++) {
        v->data[i] = 0;
    }
    pthread_mutex_init(&v->lock, NULL);
}

void vector_free(vector_t *v) {
    free(v->data);
}

// Deadlock version
void vector_add(vector_t *dest, vector_t *src) {
    pthread_mutex_lock(&dest->lock);
    if (verbose) {
        printf("Thread %ld: locked dest (%p)\n", pthread_self(), (void*)dest);
    }
    
    if (enable_deadlock) {
        usleep(1);
    }
    
    pthread_mutex_lock(&src->lock);
    if (verbose) {
        printf("Thread %ld: locked src (%p)\n", pthread_self(), (void*)src);
    }
    
    assert(dest->size == src->size);
    for (int i = 0; i < dest->size; i++) {
        dest->data[i] += src->data[i];
    }
    
    pthread_mutex_unlock(&src->lock);
    pthread_mutex_unlock(&dest->lock);
    
    if (verbose) {
        printf("Thread %ld: unlocked both locks\n", pthread_self());
    }
}

typedef struct {
    int thread_id;
    vector_t *v1;
    vector_t *v2;
} thread_arg_t;

void *worker(void *arg) {
    thread_arg_t *targ = (thread_arg_t *)arg;
    
    if (verbose) {
        printf("Thread %d starting: v1=%p, v2=%p\n", 
               targ->thread_id, (void*)targ->v1, (void*)targ->v2);
    }
    
    for (int i = 0; i < loops; i++) {
        vector_add(targ->v1, targ->v2);
        if (verbose && i % 100 == 0) {
            printf("Thread %d: completed %d iterations\n", targ->thread_id, i);
        }
    }
    
    if (verbose) {
        printf("Thread %d done\n", targ->thread_id);
    }
    
    return NULL;
}

int main(int argc, char *argv[]) {
    int opt;
    
    while ((opt = getopt(argc, argv, "n:l:vd")) != -1) {
        switch (opt) {
            case 'n':
                num_threads = atoi(optarg);
                break;
            case 'l':
                loops = atoi(optarg);
                break;
            case 'v':
                verbose = 1;
                break;
            case 'd':
                enable_deadlock = 1;
                break;
            default:
                fprintf(stderr, "Usage: %s [-n threads] [-l loops] [-v] [-d]\n", argv[0]);
                exit(1);
        }
    }
    
    printf("Running with %d threads, %d loops\n", num_threads, loops);
    if (enable_deadlock) {
        printf("Deadlock mode ENABLED (adds delays)\n");
    }
    
    // Initialize two vectors
    vectors[0] = malloc(sizeof(vector_t));
    vectors[1] = malloc(sizeof(vector_t));
    vector_init(vectors[0], 1000);
    vector_init(vectors[1], 1000);
    
    // Initialize data
    for (int i = 0; i < 1000; i++) {
        vectors[0]->data[i] = 1;
        vectors[1]->data[i] = 2;
    }
    
    pthread_t threads[num_threads];
    thread_arg_t args[num_threads];
    
    struct timeval start, end;
    gettimeofday(&start, NULL);
    
    // Create threads
    // Odd threads: add v1 to v0
    // Even threads: add v0 to v1
    for (int i = 0; i < num_threads; i++) {
        args[i].thread_id = i;
        if (i % 2 == 0) {
            args[i].v1 = vectors[0];
            args[i].v2 = vectors[1];
        } else {
            args[i].v1 = vectors[1];
            args[i].v2 = vectors[0];
        }
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }
    
    // Join all threads
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    gettimeofday(&end, NULL);
    long seconds = end.tv_sec - start.tv_sec;
    long micros = end.tv_usec - start.tv_usec;
    double elapsed = seconds + micros / 1e6;
    
    printf("Completed successfully in %.3f seconds\n", elapsed);
    printf("Final vector[0][0] = %d\n", vectors[0]->data[0]);
    printf("Final vector[1][0] = %d\n", vectors[1]->data[0]);
    
    // Cleanup
    vector_free(vectors[0]);
    vector_free(vectors[1]);
    free(vectors[0]);
    free(vectors[1]);
    
    return 0;
}