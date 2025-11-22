# C Thread Pool

A lightweight and efficient thread pool implementation in C, supporting task submission, normal shutdown, and forced shutdown. Designed for simplicity, stability, and ease of integration into concurrent applications.

## Features



* **Thread Reuse**: Pre-creates fixed number of worker threads to avoid overhead of frequent thread creation/destruction.

* **Task Queue**: Uses a singly linked list to buffer tasks, ensuring FIFO (First-In-First-Out) execution order.

* **Dual Shutdown Modes**:


  * Normal exit: Waits for all pending tasks to complete before shutting down.

  * Forced exit: Immediately clears unexecuted tasks and terminates threads.

* **Thread Safety**: Uses POSIX mutexes (`pthread_mutex_t`) and condition variables (`pthread_cond_t`) to ensure safe concurrent access to the task queue.

* **Flexible Task Support**: Accepts tasks with arbitrary arguments (via `void*`).

## Project Structure



```
thread\_pool\_in\_c/

├── threadpool.h   # Core thread pool implementation (structures, functions, macros)

├── test.c         # Test cases and main function

├── Makefile       # Build script

└── README.md      # Project documentation
```

## Prerequisites



* **Compiler**: GCC (supports C99 or higher)

* **Libraries**: POSIX Threads Library (`libpthread`)

* **OS**: Linux (POSIX-compliant systems)

## Build & Run

### 1. Compile

Use the provided `Makefile` to compile the project:



```
make
```

### 2. Run Test Cases

Execute the compiled binary to run all test cases:



```
make run
```

### 3. Clean Up

Remove the executable and temporary files:



```
make clean
```

## Core API

All functions are encapsulated in `threadpool.h` (static linkage, for internal use within your project).

### 1. Create Thread Pool



```
thread\_pool\_t\* create\_thread\_pool(int thread\_num);
```



* **Description**: Initializes a thread pool with `thread_num` worker threads.

* **Parameters**: `thread_num` - Number of worker threads (must be > 0).

* **Return Value**: Pointer to the created thread pool (NULL on failure).

### 2. Submit Task



```
int thread\_pool\_submit(thread\_pool\_t\* thread\_pool, task\_function func, void\* args);
```



* **Description**: Submits a task to the thread pool's task queue.

* **Parameters**:


  * `thread_pool`: Pointer to the thread pool instance.

  * `func`: Task function pointer (signature: `void* (*task_function)(void*)`).

  * `args`: Arguments for the task function (pass NULL for no-arg tasks).

* **Return Value**: `SUBMISSION_SUCCESS` (0) on success, `INVALID_SUBMISSION` (-1) on failure.

### 3. Destroy Thread Pool



```
void destroy\_thread\_pool(thread\_pool\_t\* thread\_pool, int exit\_type);
```



* **Description**: Destroys the thread pool and releases all resources (threads, mutexes, condition variables, memory).

* **Parameters**:


  * `thread_pool`: Pointer to the thread pool instance.

  * `exit_type`: Shutdown mode (`NORMAL_EXIT` or `FORCED_EXIT`).

## Usage Example



```
\#include "threadpool.h"

\#include .h>

// Example task function (squares an integer)

void\* square\_task(void\* args) {

&#x20;   int num = \*(int\*)args;

&#x20;   printf("Thread %lu: %d^2 = %d\n", pthread\_self(), num, num \* num);

&#x20;   return NULL;

}

int main() {

&#x20;   // 1. Create thread pool with 4 worker threads

&#x20;   thread\_pool\_t\* pool = create\_thread\_pool(4);

&#x20;   if (NULL == pool) return 1;

&#x20;   // 2. Prepare task arguments

&#x20;   int nums\[] = {1, 2, 3, 4, 5};

&#x20;   int num\_tasks = sizeof(nums) / sizeof(nums\[0]);

&#x20;   // 3. Submit tasks to the pool

&#x20;   for (int i = 0; i  i++) {

&#x20;       thread\_pool\_submit(pool, square\_task, \&nums\[i]);

&#x20;   }

&#x20;   // 4. Wait for tasks to complete (adjust sleep time as needed)

&#x20;   sleep(1);

&#x20;   // 5. Destroy thread pool (normal exit)

&#x20;   destroy\_thread\_pool(pool, NORMAL\_EXIT);

&#x20;   return 0;

}
```

## Test Cases

The `test.c` file includes the following test scenarios:



1. Thread pool creation validation.

2. Submission of 5 simple no-arg tasks.

3. Submission of tasks with integer and string arguments.

4. Stress test with 20 concurrent tasks.

5. Normal shutdown (wait for all tasks to finish).

6. Forced shutdown (clear pending tasks).

## Notes



* **Thread Number Selection**:


  * CPU-bound tasks: Thread count ≈ CPU core count (e.g., 4-6 threads for 4-core CPU).

  * I/O-bound tasks: Thread count ≈ 2 × CPU core count (e.g., 8-10 threads for 4-core CPU).

* **Task Safety**:


  * Ensure task arguments remain valid until the task completes (avoid stack-allocated variables that go out of scope).

  * Do not modify thread pool internal state (e.g., `task_queue`, `is_running`) in task functions.

* **Error Handling**: The implementation includes basic error checking (memory allocation, thread creation, mutex initialization). Extend as needed for your use case.

## License

This project is open-source. Feel free to use, modify, and distribute it under the terms of the MIT License.

> （注：文档部分内容可能由 AI 生成）