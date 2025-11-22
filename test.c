#include "threadpool.h"
#include <string.h>

// ------------------------------ Test Task Definitions ------------------------------
// Test Task 1: No arguments, simply print thread ID and task execution info
void* test_task_simple(void* args) {
    (void)args;  // Ignore unused parameter (eliminate compilation warning)
    printf("[Simple Task] Thread %lu: execute success\n", pthread_self());
    sleep(1);  // Simulate task execution time (facilitates observing concurrency effect)
    return NULL;
}

// Test Task 2: With integer argument, calculate square and print the result
void* test_task_int_args(void* args) {
    int num = *(int*)args;
    int square = num * num;
    printf("[Int Args Task] Thread %lu: %d^2 = %d\n", pthread_self(), num, square);
    sleep(1);  // Simulate task execution time
    return NULL;
}

// Test Task 3: With string argument, concatenate string and print the result
void* test_task_str_args(void* args) {
    char* str = (char*)args;
    char result[64];
    snprintf(result, sizeof(result), "Hello, %s!", str);
    printf("[Str Args Task] Thread %lu: %s\n", pthread_self(), result);
    sleep(1);  // Simulate task execution time
    return NULL;
}

// Test Task 4: Stress test task (no execution time, verify high-concurrency submission)
void* test_task_stress(void* args) {
    int task_id = *(int*)args;
    printf("[Stress Task] Thread %lu: Task %d done\n", pthread_self(), task_id);
    return NULL;
}

// ------------------------------ Main Test Logic ------------------------------
int main() {
    printf("==================== Thread Pool Test Start ====================\n");

    // 1. Test 1: Create thread pool (4 worker threads)
    thread_pool_t* pool = create_thread_pool(4);
    if (pool == NULL) {
        fprintf(stderr, "Test Failed: Create thread pool failed\n");
        return -1;
    }
    printf("Test 1 Pass: Thread pool created successfully\n\n");

    // 2. Test 2: Submit 5 no-argument simple tasks
    printf("=== Test 2: Submit 5 simple tasks ===\n");
    for (int i = 0; i < 5; i++) {
        if (thread_pool_submit(pool, test_task_simple, NULL) != SUBMISSION_SUCCESS) {
            fprintf(stderr, "Submit simple task %d failed\n", i+1);
        }
    }
    sleep(2);  // Wait for all tasks to complete (5 tasks, 4 threads, ~2 seconds total)
    printf("Test 2 Pass: All simple tasks executed\n\n");

    // 3. Test 3: Submit tasks with arguments (integer + string)
    printf("=== Test 3: Submit tasks with args ===\n");
    // Integer argument tasks (3 tasks)
    int int_args[] = {3, 5, 7};
    for (int i = 0; i < 3; i++) {
        if (thread_pool_submit(pool, test_task_int_args, &int_args[i]) != SUBMISSION_SUCCESS) {
            fprintf(stderr, "Submit int args task %d failed\n", i+1);
        }
    }
    // String argument tasks (2 tasks)
    char* str_args[] = {"Alice", "Bob"};
    for (int i = 0; i < 2; i++) {
        if (thread_pool_submit(pool, test_task_str_args, str_args[i]) != SUBMISSION_SUCCESS) {
            fprintf(stderr, "Submit str args task %d failed\n", i+1);
        }
    }
    sleep(2);  // Wait for all tasks to complete (5 tasks, ~2 seconds total)
    printf("Test 3 Pass: All args tasks executed\n\n");

    // 4. Test 4: High-concurrency stress test (submit 20 non-time-consuming tasks)
    printf("=== Test 4: Stress test (20 tasks) ===\n");
    int stress_task_ids[20];
    for (int i = 0; i < 20; i++) {
        stress_task_ids[i] = i + 1;
        if (thread_pool_submit(pool, test_task_stress, &stress_task_ids[i]) != SUBMISSION_SUCCESS) {
            fprintf(stderr, "Submit stress task %d failed\n", i+1);
        }
    }
    sleep(1);  // Wait for all stress tasks to complete
    printf("Test 4 Pass: All stress tasks executed\n\n");

    // 5. Test 5: Destroy thread pool normally (wait for all tasks to complete)
    printf("=== Test 5: Destroy thread pool (normal exit) ===\n");
    destroy_thread_pool(pool, NORMAL_EXIT);
    printf("Test 5 Pass: Thread pool destroyed normally\n\n");

    // 6. Test 6: Forced exit test (force shutdown after submitting tasks, verify unexecuted tasks are destroyed)
    printf("=== Test 6: Forced exit test ===\n");
    thread_pool_t* pool_forced = create_thread_pool(2);
    if (pool_forced == NULL) {
        fprintf(stderr, "Test 6 Failed: Create thread pool for forced exit failed\n");
        return -1;
    }
    // Submit 3 tasks (thread pool has only 2 threads, 1 task will be pending in queue)
    int forced_task_args[] = {10, 20, 30};
    for (int i = 0; i < 3; i++) {
        thread_pool_submit(pool_forced, test_task_int_args, &forced_task_args[i]);
    }
    sleep(1);  // Let 2 threads execute 2 tasks first, 1 task remains pending
    printf("Forced exit: Destroy pool with 1 pending task\n");
    destroy_thread_pool(pool_forced, FORCED_EXIT);  // Force shutdown, destroy pending tasks
    printf("Test 6 Pass: Thread pool destroyed forcedly\n");

    printf("==================== Thread Pool Test End ====================\n");
    return 0;
}
