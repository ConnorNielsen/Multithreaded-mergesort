#include <stdlib.h>
#include <sys/time.h> /* for gettimeofday system call */
#include <stdio.h>
#include "lab.h"

static void insertion_sort(int *A, int p, int r) {
    for (int i = p + 1; i <= r; i++) {
        int key = A[i];
        int j = i - 1;
        while (j >= p && A[j] > key) {
            A[j + 1] = A[j];
            j--;
        }
        A[j + 1] = key;
    }
}


void mergesort_s(int *A, int p, int r) {
    if ((r - p + 1) <= INSERTION_SORT_THRESHOLD) {
        insertion_sort(A, p, r);
        return;
    }
    int q = (p + r) / 2;
    mergesort_s(A, p, q);
    mergesort_s(A, q+1, r);
    merge_s(A, p, q, r);
    return;
}

void merge_s(int A[], int p, int q, int r) {
    int *B = malloc((size_t)(r - p + 1) * sizeof(int));
    int left = p;
    int right = q+1;
    int i = 0;
    while (left <= q && right <= r) {
        if (A[left] <= A[right]) {
            B[i] = A[left];
            left++;
            i++;
        } else {
            B[i] = A[right];
            right++;
            i++;
        }
    }
    while (left <= q) {
        B[i] = A[left];
        left++;
        i++;
    }
    while (right <= r) {
        B[i] = A[right];
        right++;
        i++;
    }
    left = p;
    i=0;
    while (left <= r) {
        A[left] = B[i];
        left++;
        i++;
    }
    free (B);
}

typedef struct {
    int start;
    int end;
} SortedArray;

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t cond;
    SortedArray **buffer;
    int i;
    int f_index;
    int finished;
} M_Monitor;

typedef struct {
    struct parallel_args *pa;
    M_Monitor *monitor;
} thread_arg;


static int merged(M_Monitor *monitor) {
    if (monitor->i != 1) return 0;
    if (monitor->buffer[0]->start != 0 || monitor->buffer[0]->end != monitor->f_index) return 0;
    return 1;
}

void mergesort_mt(int *A, int n, int num_thread) {
    if (num_thread > n) num_thread = n;
    if (num_thread > MAX_THREADS) num_thread = MAX_THREADS;

    //initialize monitor
    M_Monitor *monitor = malloc(sizeof(M_Monitor));
    pthread_mutex_init(&monitor->lock, NULL);
    pthread_cond_init(&monitor->cond, NULL);
    monitor->buffer = malloc((size_t)num_thread * sizeof(SortedArray *));
    monitor->i = 0;
    monitor->f_index = n-1;
    monitor->finished = 0;
    
    //initialize parallel_args and create thread_arg
    int s = 0;
    int e = 0;
    int chunk = n / num_thread;
    int rem = n % num_thread;
    struct parallel_args *p_args = malloc((size_t)num_thread * sizeof(struct parallel_args));
    thread_arg *t_args = malloc((size_t)num_thread * sizeof(thread_arg));
    pthread_t *threads = malloc((size_t)num_thread * sizeof(pthread_t));
    //int count = 0;

    for (int i = 0; i < num_thread; i++) {
        //count++;
        e = s + chunk;
        if (i == num_thread - 1) e += rem;
        if (e >= n) e = n-1;
        p_args[i].A = A;
        p_args[i].start = s;
        p_args[i].end = e;
        p_args[i].tid = NULL;

        t_args[i].monitor = monitor;
        t_args[i].pa = &p_args[i];

        pthread_create(&threads[i], NULL, parallel_mergesort, (void *)&t_args[i]);

        s = e+1;
    }

    //cleanup
    pthread_mutex_lock(&monitor->lock);
    while (!merged(monitor)) pthread_cond_wait(&monitor->cond, &monitor->lock);
    monitor->finished = 1;
    pthread_cond_broadcast(&monitor->cond);
    pthread_mutex_unlock(&monitor->lock);

    //wait
    for (int i = 0; i < num_thread; i++) {
        pthread_join(threads[i], NULL);
    }

    //free everything
    free(p_args);
    free(threads);
    free(t_args);
    free(monitor->buffer);
    pthread_mutex_destroy(&monitor->lock);
    pthread_cond_destroy(&monitor->cond);
    free(monitor);
    //fprintf(stderr, "count: %d\n", count);
}

double getMilliSeconds() {
    struct timeval now;
    gettimeofday(&now, (struct timezone *)0);
    double curr_time = (double)now.tv_sec * 1000.0 + (double)now.tv_usec / 1000.0;
    return curr_time;
}

static int can_merge_two(M_Monitor *monitor) {
    for (int i = 0; i < monitor->i-1; i++) {
        for (int j = i+1; j < monitor->i; j++) {
            SortedArray *a = monitor->buffer[i];
            SortedArray *b = monitor->buffer[j];
            if (a->end+1 == b->start || b->end+1 == a->start) return 1;
        }
    }
    return 0;
}

static void get_two_contiguous_arrays_from_buffer(M_Monitor *monitor, SortedArray **ap, SortedArray **bp) {
    int found = 0;
    int i = 0;
    int j = 0;
    for (i=0; i < monitor->i-1; i++) {
        for (j=i+1; j < monitor->i; j++) {
            SortedArray *a = monitor->buffer[i];
            SortedArray *b = monitor->buffer[j];
            if (a->end+1 == b->start) {
                *ap = a;
                *bp = b;
                found = 1;
                break;
            }
            if (b->end+1 == a->start) { //swap order so a has lower index
                *bp = a;
                *ap = b;
                found = 1;
                break;
            }
        }
        if (found) break;
    }

    monitor->buffer[j] = monitor->buffer[--monitor->i];
    monitor->buffer[monitor->i] = NULL;

    monitor->buffer[i] = monitor->buffer[--monitor->i];
    monitor->buffer[monitor->i] = NULL;
    return;
}

static void add_sorted_array_to_buffer(SortedArray **p_a, M_Monitor *monitor) {
    pthread_mutex_lock(&monitor->lock);
    monitor->buffer[monitor->i++] = *p_a;
    pthread_cond_broadcast(&monitor->cond);
    pthread_mutex_unlock(&monitor->lock);
}

static void merge_mt(int *A, M_Monitor *monitor) {
    pthread_mutex_lock(&monitor->lock);
    while (!can_merge_two(monitor) && !monitor->finished) pthread_cond_wait(&monitor->cond, &monitor->lock);
    if (!monitor->finished) {
        SortedArray *a = NULL;
        SortedArray *b = NULL;
        get_two_contiguous_arrays_from_buffer(monitor, &a, &b);
        pthread_mutex_unlock(&monitor->lock);

        //merge
        merge_s(A, a->start, a->end, b->end);
        a->end = b->end;
        free(b);

        add_sorted_array_to_buffer(&a, monitor);
    } else {
        pthread_cond_broadcast(&monitor->cond);
        pthread_mutex_unlock(&monitor->lock);
    }
}

void *parallel_mergesort(void *args) {
    thread_arg *arg = (thread_arg *) args;
    M_Monitor *monitor = arg->monitor;
    struct parallel_args *pa = arg->pa;
    pa->tid = pthread_self();

    mergesort_s(pa->A, pa->start, pa->end);
    SortedArray *array = malloc(sizeof(SortedArray));
    array->start = pa->start;
    array->end = pa->end;
  
    add_sorted_array_to_buffer(&array, monitor);

    //merge
    merge_mt(pa->A, monitor);

    return NULL;
}

static int *create_array(int array_size) {
    int *array = malloc((size_t)array_size * sizeof(int));
    if (!array) return NULL;
    for (int i = 0; i < array_size; i++) {
        array[i] = rand() - (RAND_MAX / 2);
    }
    return array;
}

static int is_sorted(int *A, int array_size) {
    for (int i = 0; i < array_size-1; i++) {
        if (A[i] > A[i+1]) return 0;
    }
    return 1;
}

int myMain(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: ./build/release/myapp <array size> <num threads>");
    }

    int array_size = atoi(argv[1]);
    int num_thread = atoi(argv[2]);

    int *A = create_array(array_size);
    mergesort_mt(A, array_size, num_thread);

    int sorted = is_sorted(A, array_size);
    if (!sorted) fprintf(stderr, "Not sorted\n");

    free(A);
    return 1;
}