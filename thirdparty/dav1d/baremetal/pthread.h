#ifndef NYX_DAV1D_PTHREAD_H
#define NYX_DAV1D_PTHREAD_H

#include <stddef.h>
#include <sys/types.h>

#define pthread_t       nyx_pthread_t
#define pthread_attr_t  nyx_pthread_attr_t
#define pthread_mutex_t nyx_pthread_mutex_t
#define pthread_cond_t  nyx_pthread_cond_t
#define pthread_once_t  nyx_pthread_once_t

typedef int pthread_t;
typedef int pthread_attr_t;
typedef int pthread_mutex_t;
typedef int pthread_cond_t;
typedef int pthread_once_t;

#undef  PTHREAD_ONCE_INIT
#define PTHREAD_ONCE_INIT 0
#undef  PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER 0

static inline int pthread_once(pthread_once_t *once, void (*init)(void)) {
	if (!*once) {
		*once = 1;
		init();
	}
	return 0;
}

/* Implemented in cpu1_decoder.c. */
int nyxdec_thread_create(pthread_t *thread, void *(*fn)(void *), void *arg);
void nyxdec_thread_join(pthread_t thread);
void nyxdec_wait(void); // Does not return once the decoder has to stop.

static inline void nyx_wake_cores(void) { __asm__ volatile("dsb ish\n sev" ::: "memory"); }

static inline int pthread_attr_init(pthread_attr_t *attr) { return 0; }
static inline int pthread_attr_destroy(pthread_attr_t *attr) { return 0; }
static inline int pthread_attr_setstacksize(pthread_attr_t *attr, size_t size) { return 0; }

static inline int pthread_mutex_init(pthread_mutex_t *mutex, const void *attr) { *mutex = 0; return 0; }
static inline int pthread_mutex_destroy(pthread_mutex_t *mutex) { return 0; }

static inline int pthread_mutex_lock(pthread_mutex_t *mutex)
{
	while (__atomic_exchange_n(mutex, 1, __ATOMIC_ACQUIRE))
		nyxdec_wait();
	return 0;
}

static inline int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
	__atomic_store_n(mutex, 0, __ATOMIC_RELEASE);
	nyx_wake_cores();
	return 0;
}

/* A condition is a count of signals. Waking up early is allowed. */
static inline int pthread_cond_init(pthread_cond_t *cond, const void *attr) { *cond = 0; return 0; }
static inline int pthread_cond_destroy(pthread_cond_t *cond) { return 0; }

static inline int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
	int seen = __atomic_load_n(cond, __ATOMIC_ACQUIRE);
	pthread_mutex_unlock(mutex);
	while (__atomic_load_n(cond, __ATOMIC_ACQUIRE) == seen)
		nyxdec_wait();
	return pthread_mutex_lock(mutex);
}

static inline int pthread_cond_broadcast(pthread_cond_t *cond)
{
	__atomic_fetch_add(cond, 1, __ATOMIC_RELEASE);
	nyx_wake_cores();
	return 0;
}

static inline int pthread_cond_signal(pthread_cond_t *cond) { return pthread_cond_broadcast(cond); }

static inline int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*fn)(void *), void *arg)
{
	return nyxdec_thread_create(thread, fn, arg);
}

static inline int pthread_join(pthread_t thread, void **result)
{
	nyxdec_thread_join(thread);
	return 0;
}

#endif
