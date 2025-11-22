#ifndef __THREADPOOL_H__
#define __THREADPOOL_H__

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <unistd.h>

#define NORMAL_EXIT 0
#define FORCED_EXIT -1
#define RUNNING 1

#define INVALID_SUBMISSION -1
#define SUBMISSION_SUCCESS 0

typedef void* (*task_function)(void*);

typedef struct task_node {
    task_function __func;
    void* __args;
    struct task_node* __next;
}task_node_t;

typedef struct thread_pool {
    pthread_t* workers;
    task_node_t* task_queue;
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    int thread_num;
    int task_count;
    int is_running;
}thread_pool_t;

static task_node_t* create_task(task_function func, void* args);
static void destroy_task_node(task_node_t* task_node);
static void* worker_thread(void* args);
static thread_pool_t* create_thread_pool(int thread_num);
static int thread_pool_submit(thread_pool_t* thread_pool, task_function func, void* args);
static void destroy_thread_pool(thread_pool_t* thread_pool, int exit_type);
static int thread_pool_submit(thread_pool_t* thread_pool, task_function func, void* args);


static task_node_t* create_task(task_function func, void* args) {
    if (NULL == func) {
        perror("the work function is NULL\n");
        return NULL;
    }

    task_node_t* task = (task_node_t*)malloc(sizeof(task_node_t));
    if (NULL == task) { 
        perror("malloc task failed\n");
        return NULL;
    }

    task->__func = func;
    task->__args = args;
    task->__next = NULL;

    return task;
}

static void destroy_task_node(task_node_t* task_node) {
    if (NULL == task_node) {
        return;
    }

    free(task_node);
    task_node = NULL;

}

static void* worker_thread(void* args) {
    thread_pool_t* thread_pool = (thread_pool_t*)args;
    task_node_t* task = NULL;

    while (true) {
        pthread_mutex_lock(&thread_pool->mutex);

        while (0 == thread_pool->task_count &&
        RUNNING == thread_pool->is_running) {
            pthread_cond_wait(&thread_pool->condition, &thread_pool->mutex);
        }

        if (RUNNING != thread_pool->is_running) {
            pthread_mutex_unlock(&thread_pool->mutex);
            printf("Worker thread %lu exit\n", pthread_self());
            pthread_exit(NULL);
        }

        task = thread_pool->task_queue;
        thread_pool->task_queue = task->__next;
        thread_pool->task_count--;

        pthread_mutex_unlock(&thread_pool->mutex);

        if (RUNNING != thread_pool->is_running) {
            destroy_task_node(task);
            printf("Worker thread %lu exit (discard task)\n", pthread_self());
            pthread_exit(NULL);
        }
        task->__func(task->__args);
        destroy_task_node(task);
    }
}

static thread_pool_t* create_thread_pool(int thread_num) {
    if (thread_num <= 0) {
        perror("invaild thread num\n");
        return NULL;
    }

    thread_pool_t* thread_pool = (thread_pool_t*)malloc(sizeof(thread_pool_t));
    if (NULL == thread_pool) {
        perror("malloc thread_pool failed\n");
        return NULL;
    }

    thread_pool->is_running = RUNNING;
    thread_pool->task_queue = NULL;
    thread_pool->task_count = 0;
    thread_pool->thread_num = thread_num;

    if (0 != pthread_mutex_init(&thread_pool->mutex, NULL)) {
        perror("pthread init failed\n");
        free(thread_pool);
        return NULL;
    }

    if (0 != pthread_cond_init(&thread_pool->condition, NULL)) {
        perror("condition init failed\n");
        free(thread_pool);
        return NULL;
    }

    thread_pool->workers = (pthread_t*)malloc(sizeof(pthread_t) * thread_pool->thread_num);
    if (NULL == thread_pool->workers) {
        perror("workers malloc failed\n");

        pthread_cond_destroy(&thread_pool->condition);
        pthread_mutex_destroy(&thread_pool->mutex);

        free(thread_pool);
        return NULL;
    }

    for (int i = 0; i < thread_num; i++) {
        if (pthread_create(&thread_pool->workers[i], NULL, worker_thread, thread_pool) != 0) {
            perror("pthread_create failed");

            for (int j = 0; j < i; j++) {
                pthread_cancel(thread_pool->workers[j]);
                pthread_join(thread_pool->workers[j], NULL);
            }
            free(thread_pool->workers);
            pthread_cond_destroy(&thread_pool->condition);
            pthread_mutex_destroy(&thread_pool->mutex);
            free(thread_pool);
            return NULL;
        }
    }

    printf("Thread pool created with %d workers\n", thread_num);
    return thread_pool;
}

static int thread_pool_submit(thread_pool_t* thread_pool, task_function func, void* args) {
    if (NULL == thread_pool || 
    NULL == func) {
        printf("invalid submission\n");
        return INVALID_SUBMISSION;
    }

    task_node_t* task = create_task(func, args);


    if (NULL == task) {
        printf("create task failed\n");
        return INVALID_SUBMISSION;
    }

    pthread_mutex_lock(&thread_pool->mutex);

    if (NULL == thread_pool->task_queue) {
        thread_pool->task_queue = task;
    } else {
        task_node_t* tail = thread_pool->task_queue;


        while (NULL != tail->__next) {
            tail = tail->__next;

        }
        tail->__next = task;
    }
    thread_pool->task_count++;
    pthread_mutex_unlock(&thread_pool->mutex);

    pthread_cond_signal(&thread_pool->condition);

    return SUBMISSION_SUCCESS;
}

static void destroy_thread_pool(thread_pool_t* thread_pool, int exit_type) {
    if (NULL == thread_pool) {
        return;
    }

    pthread_mutex_lock(&thread_pool->mutex);
    thread_pool->is_running = (exit_type == FORCED_EXIT) ? FORCED_EXIT : NORMAL_EXIT;



    if (FORCED_EXIT == exit_type) {
        task_node_t* tmp = NULL;

        while (NULL != thread_pool->task_queue) {
            tmp = thread_pool->task_queue;
            thread_pool->task_queue = tmp->__next;
            destroy_task_node(tmp);
        }

        thread_pool->task_count = 0;
        printf("Forced exit: cleared %d pending tasks\n", thread_pool->task_count);

    }

        pthread_mutex_unlock(&thread_pool->mutex);

    pthread_cond_broadcast(&thread_pool->condition);
    
    for (int i = 0; i < thread_pool->thread_num; i++) {
        pthread_join(thread_pool->workers[i], NULL);
    }
    free(thread_pool->workers);
    pthread_mutex_destroy(&thread_pool->mutex);
    pthread_cond_destroy(&thread_pool->condition);
    free(thread_pool);

    printf("Thread pool destroyed (exit type: %s)\n",
           (exit_type == FORCED_EXIT) ? "forced" : "normal");

}
#endif