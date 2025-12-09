#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <crypt.h>
#include <pthread.h>

#define TOTAL_PASSWORDS (26 * 26 * 100) // AA00 to ZZ99

/*
 * Convert numerical index to password string
 * Format: LLNN (2 uppercase letters + 2 digits)
 * Example: 0 → "AA00", 122 → "AB22", 67599 → "ZZ99"
 */
static inline void index_to_password(long index, char password[5])
{
    int number_part = index % 100;
    int letter_part = index / 100;
    int first_letter = letter_part / 26;
    int second_letter = letter_part % 26;

    password[0] = 'A' + first_letter;
    password[1] = 'A' + second_letter;
    password[2] = '0' + (number_part / 10);
    password[3] = '0' + (number_part % 10);
    password[4] = '\0';
}

// Per-thread work assignment
long *thread_start_index = NULL;
long *thread_end_index = NULL;
char (*thread_salt)[16] = NULL;
long *thread_attempt_count = NULL;
int *thread_ids = NULL;
int num_threads = 0;

// Shared data (protected by mutexes)
const char *target_hash = NULL;
int password_found = 0;
char found_password[5] = {0};
pthread_mutex_t found_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
long total_attempts = 0;

/*
 * Worker thread function
 * Uses interleaved distribution: Thread N tests indices N, N+num_threads, N+2*num_threads, ...
 * This balances load better than contiguous chunks
 */
void *crack_password(void *arg)
{
    int tid = *(int *)arg;
    struct crypt_data crypt_buffer;
    crypt_buffer.initialized = 0;
    char candidate_password[5];
    char *encrypted_result;

    long start = thread_start_index[tid];
    long end = thread_end_index[tid];
    char *salt = thread_salt[tid];

    // Test passwords with interleaved access pattern
    for (long i = start; i < end; i += num_threads)
    {
        // Check if another thread already found the password
        pthread_mutex_lock(&found_mutex);
        int already_found = password_found;
        pthread_mutex_unlock(&found_mutex);

        if (already_found)
            break;

        // Generate candidate password
        index_to_password(i, candidate_password);

        // Hash candidate with salt using thread-safe crypt_r
        encrypted_result = crypt_r(candidate_password, salt, &crypt_buffer);
        if (!encrypted_result)
            continue;

        thread_attempt_count[tid]++;

        // Compare with target hash
        if (strcmp(encrypted_result, target_hash) == 0)
        {
            pthread_mutex_lock(&found_mutex);
            if (!password_found)
            {
                password_found = 1;
                strncpy(found_password, candidate_password, 5);
            }
            pthread_mutex_unlock(&found_mutex);
            break;
        }
    }

    // Add local count to global total
    pthread_mutex_lock(&count_mutex);
    total_attempts += thread_attempt_count[tid];
    pthread_mutex_unlock(&count_mutex);

    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <encrypted_password> <num_threads>\n", argv[0]);
        fprintf(stderr, "Example: %s '$6$AS$...' 4\n", argv[0]);
        return 1;
    }

    target_hash = argv[1];
    num_threads = atoi(argv[2]);

    // Validate thread count
    if (num_threads < 1)
        num_threads = 1;
    if (num_threads > TOTAL_PASSWORDS)
        num_threads = TOTAL_PASSWORDS;

    printf("Starting password cracker...\n");
    printf("Target hash: %s\n", target_hash);
    printf("Threads: %d\n\n", num_threads);

    // Extract salt from encrypted password (first 6 characters for SHA-512)
    const size_t SALT_LENGTH = 6;
    if (strlen(target_hash) < SALT_LENGTH)
    {
        fprintf(stderr, "Error: Encrypted password too short (expected at least %zu characters)\n", SALT_LENGTH);
        return 1;
    }

    // Allocate per-thread data structures
    thread_start_index = malloc(sizeof(long) * num_threads);
    thread_end_index = malloc(sizeof(long) * num_threads);
    thread_salt = malloc(sizeof(*thread_salt) * num_threads);
    thread_attempt_count = malloc(sizeof(long) * num_threads);
    thread_ids = malloc(sizeof(int) * num_threads);

    if (!thread_start_index || !thread_end_index || !thread_salt ||
        !thread_attempt_count || !thread_ids)
    {
        fprintf(stderr, "Error: Memory allocation failed\n");
        return 1;
    }

    // Initialize per-thread data
    for (int t = 0; t < num_threads; t++)
    {
        thread_attempt_count[t] = 0;

        // Copy salt for each thread (crypt_r requires per-thread salt)
        memset(thread_salt[t], 0, 16);
        memcpy(thread_salt[t], target_hash, SALT_LENGTH);
        thread_salt[t][SALT_LENGTH] = '\0';
    }

    // Allocate thread handles
    pthread_t *threads = malloc(sizeof(pthread_t) * num_threads);
    if (!threads)
    {
        fprintf(stderr, "Error: Thread allocation failed\n");
        return 1;
    }

    // Assign interleaved work distribution
    // Thread 0: indices 0, num_threads, 2*num_threads, ...
    // Thread 1: indices 1, num_threads+1, 2*num_threads+1, ...
    for (int t = 0; t < num_threads; t++)
    {
        thread_start_index[t] = t;
        thread_end_index[t] = TOTAL_PASSWORDS;
        thread_ids[t] = t;
    }

    // Launch worker threads
    for (int t = 0; t < num_threads; t++)
    {
        if (pthread_create(&threads[t], NULL, crack_password, &thread_ids[t]) != 0)
        {
            perror("Error creating thread");
            return 1;
        }
    }

    // Wait for all threads to complete
    for (int t = 0; t < num_threads; t++)
    {
        pthread_join(threads[t], NULL);
    }

    // Display results
    if (password_found)
    {
        printf("Password found: %s\n", found_password);
    }
    else
    {
        printf("Password not found\n");
    }

    // Cleanup
    free(thread_start_index);
    free(thread_end_index);
    free(thread_salt);
    free(thread_attempt_count);
    free(thread_ids);
    free(threads);

    return password_found ? 0 : 1;
}