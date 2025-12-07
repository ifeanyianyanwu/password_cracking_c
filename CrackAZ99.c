// CrackAZ99_hybrid.c
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <crypt.h>
#include <pthread.h>

#define TOTAL (26 * 26 * 100)

// Convert index to password format "LLNN" (e.g., 0 -> "AA00", 122 -> "AB22")
static inline void index_to_plain(long i, char out[5])
{
    int num = i % 100;
    int letters = i / 100;
    int a = letters / 26;
    int b = letters % 26;
    out[0] = 'A' + a;
    out[1] = 'A' + b;
    out[2] = '0' + (num / 10);
    out[3] = '0' + (num % 10);
    out[4] = '\0';
}

long *g_start = NULL;
long *g_end = NULL;
char (*g_salt)[16] = NULL;
long *g_local_count = NULL;
int *g_thread_ids = NULL;
int g_nthreads = 0;

const char *g_target = NULL;
int g_found = 0;
char g_found_plain[5] = {0};
pthread_mutex_t g_found_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t g_count_lock = PTHREAD_MUTEX_INITIALIZER;
long g_global_count = 0;

// Worker thread: uses interleaved distribution for balanced load
void *worker(void *v)
{
    int tid = *(int *)v;
    struct crypt_data data;
    data.initialized = 0;
    char plain[5];
    char *enc;

    long start = g_start[tid];
    long end = g_end[tid];
    char *salt = g_salt[tid];

    // Interleaved access: each thread increments by g_nthreads
    // Thread 0: 0, 6, 12, 18... | Thread 1: 1, 7, 13, 19... (with 6 threads)
    for (long i = start; i < end; i += g_nthreads)
    {
        pthread_mutex_lock(&g_found_lock);
        int already = g_found;
        pthread_mutex_unlock(&g_found_lock);
        if (already)
            break;

        index_to_plain(i, plain);

        enc = crypt_r(plain, salt, &data);
        if (!enc)
            continue;

        g_local_count[tid]++;

        if (strcmp(enc, g_target) == 0)
        {
            pthread_mutex_lock(&g_found_lock);
            if (!g_found)
            {
                g_found = 1;
                strncpy(g_found_plain, plain, 5);
            }
            pthread_mutex_unlock(&g_found_lock);
            break;
        }
    }

    pthread_mutex_lock(&g_count_lock);
    g_global_count += g_local_count[tid];
    pthread_mutex_unlock(&g_count_lock);

    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <encrypted_password> <num_threads>\n", argv[0]);
        return 1;
    }

    g_target = argv[1];
    int nthreads = atoi(argv[2]);
    if (nthreads < 1)
        nthreads = 1;
    if (nthreads > TOTAL)
        nthreads = TOTAL;

    g_nthreads = nthreads;

    // Extract salt (e.g., "$6$AS$" from SHA-512 hash)
    size_t salt_len = 6;
    if (strlen(g_target) < salt_len)
    {
        fprintf(stderr, "Encrypted password too short\n");
        return 1;
    }

    g_start = malloc(sizeof(long) * nthreads);
    g_end = malloc(sizeof(long) * nthreads);
    g_salt = malloc(sizeof(*g_salt) * nthreads);
    g_local_count = malloc(sizeof(long) * nthreads);
    g_thread_ids = malloc(sizeof(int) * nthreads);
    if (!g_start || !g_end || !g_salt || !g_local_count || !g_thread_ids)
    {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    for (int t = 0; t < nthreads; ++t)
    {
        g_local_count[t] = 0;
        memset(g_salt[t], 0, 16);
        memcpy(g_salt[t], g_target, salt_len);
        g_salt[t][salt_len] = '\0';
    }

    pthread_t *threads = malloc(sizeof(pthread_t) * nthreads);
    if (!threads)
    {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    // Interleaved distribution: each thread starts at its ID
    for (int t = 0; t < nthreads; ++t)
    {
        g_start[t] = t;
        g_end[t] = TOTAL;
        g_thread_ids[t] = t;
    }

    for (int t = 0; t < nthreads; ++t)
    {
        if (pthread_create(&threads[t], NULL, worker, &g_thread_ids[t]) != 0)
        {
            perror("pthread_create");
            return 1;
        }
    }

    for (int t = 0; t < nthreads; ++t)
        pthread_join(threads[t], NULL);

    if (g_found)
        printf("FOUND: %s\n", g_found_plain);
    else
        printf("NOT FOUND\n");
    printf("Total tried: %ld\n", g_global_count);

    free(g_start);
    free(g_end);
    free(g_salt);
    free(g_local_count);
    free(g_thread_ids);
    free(threads);

    return 0;
}