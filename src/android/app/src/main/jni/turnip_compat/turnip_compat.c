// Copyright Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the license.txt file included.

// Functions that current Turnip (Mesa) builds take from the platform but that Android 9 lacks:
// C11 threads (in bionic since API 30), AHardwareBuffer_isSupported (API 29) and the libcutils
// atrace entry points. A driver whose DT_NEEDED entry "libsync.so" is renamed to "libtc9.so"
// loads this library instead, which brings libsync.so in with it.
//
// The C11 types are bionic's: mtx_t = pthread_mutex_t, cnd_t = pthread_cond_t,
// thrd_t = pthread_t, once_flag = pthread_once_t.

#include <android/hardware_buffer.h>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#define EXPORT __attribute__((visibility("default")))

enum { mtx_plain = 0x1, mtx_recursive = 0x2, mtx_timed = 0x4 };
enum { thrd_success = 0, thrd_busy = 1, thrd_error = 2, thrd_nomem = 3, thrd_timedout = 4 };

typedef int (*thrd_start_t)(void*);

EXPORT void call_once(pthread_once_t* flag, void (*func)(void)) {
    pthread_once(flag, func);
}

EXPORT int mtx_init(pthread_mutex_t* mtx, int type) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, (type & mtx_recursive) ? PTHREAD_MUTEX_RECURSIVE
                                                            : PTHREAD_MUTEX_NORMAL);
    const int r = pthread_mutex_init(mtx, &attr);
    pthread_mutexattr_destroy(&attr);
    return r == 0 ? thrd_success : thrd_error;
}

EXPORT void mtx_destroy(pthread_mutex_t* mtx) {
    pthread_mutex_destroy(mtx);
}

EXPORT int mtx_lock(pthread_mutex_t* mtx) {
    return pthread_mutex_lock(mtx) == 0 ? thrd_success : thrd_error;
}

EXPORT int mtx_trylock(pthread_mutex_t* mtx) {
    return pthread_mutex_trylock(mtx) == 0 ? thrd_success : thrd_busy;
}

EXPORT int mtx_timedlock(pthread_mutex_t* mtx, const struct timespec* ts) {
    const int r = pthread_mutex_timedlock(mtx, ts);
    return r == 0 ? thrd_success : (r == ETIMEDOUT ? thrd_timedout : thrd_error);
}

EXPORT int mtx_unlock(pthread_mutex_t* mtx) {
    return pthread_mutex_unlock(mtx) == 0 ? thrd_success : thrd_error;
}

EXPORT int cnd_init(pthread_cond_t* cnd) {
    return pthread_cond_init(cnd, NULL) == 0 ? thrd_success : thrd_error;
}

EXPORT void cnd_destroy(pthread_cond_t* cnd) {
    pthread_cond_destroy(cnd);
}

EXPORT int cnd_signal(pthread_cond_t* cnd) {
    return pthread_cond_signal(cnd) == 0 ? thrd_success : thrd_error;
}

EXPORT int cnd_broadcast(pthread_cond_t* cnd) {
    return pthread_cond_broadcast(cnd) == 0 ? thrd_success : thrd_error;
}

EXPORT int cnd_wait(pthread_cond_t* cnd, pthread_mutex_t* mtx) {
    return pthread_cond_wait(cnd, mtx) == 0 ? thrd_success : thrd_error;
}

EXPORT int cnd_timedwait(pthread_cond_t* cnd, pthread_mutex_t* mtx, const struct timespec* ts) {
    const int r = pthread_cond_timedwait(cnd, mtx, ts);
    return r == 0 ? thrd_success : (r == ETIMEDOUT ? thrd_timedout : thrd_error);
}

struct thrd_trampoline {
    thrd_start_t func;
    void* arg;
};

static void* thrd_entry(void* p) {
    struct thrd_trampoline t = *(struct thrd_trampoline*)p;
    free(p);
    return (void*)(intptr_t)t.func(t.arg);
}

EXPORT int thrd_create(pthread_t* thr, thrd_start_t func, void* arg) {
    struct thrd_trampoline* t = malloc(sizeof(*t));
    if (!t) {
        return thrd_nomem;
    }
    t->func = func;
    t->arg = arg;
    if (pthread_create(thr, NULL, thrd_entry, t) != 0) {
        free(t);
        return thrd_error;
    }
    return thrd_success;
}

EXPORT int thrd_join(pthread_t thr, int* res) {
    void* ret;
    if (pthread_join(thr, &ret) != 0) {
        return thrd_error;
    }
    if (res) {
        *res = (int)(intptr_t)ret;
    }
    return thrd_success;
}

EXPORT int thrd_detach(pthread_t thr) {
    return pthread_detach(thr) == 0 ? thrd_success : thrd_error;
}

EXPORT pthread_t thrd_current(void) {
    return pthread_self();
}

EXPORT int thrd_equal(pthread_t a, pthread_t b) {
    return pthread_equal(a, b);
}

EXPORT void thrd_yield(void) {
    sched_yield();
}

EXPORT void thrd_exit(int res) {
    pthread_exit((void*)(intptr_t)res);
}

// Before API 29 the only way to know is to try
EXPORT int AHardwareBuffer_isSupported(const AHardwareBuffer_Desc* desc) {
    AHardwareBuffer* buffer = NULL;
    if (AHardwareBuffer_allocate(desc, &buffer) != 0 || !buffer) {
        return 0;
    }
    AHardwareBuffer_release(buffer);
    return 1;
}

// Tracing is off
EXPORT void atrace_init(void) {}

EXPORT uint64_t atrace_get_enabled_tags(void) {
    return 0;
}
