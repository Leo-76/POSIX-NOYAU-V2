/* <stdatomic.h>: the generic functions, over the compiler's atomic builtins. */
#ifndef PX_STDATOMIC_H
#define PX_STDATOMIC_H

#include <stdatomic.h>

#define px_atomic_init(obj, v) __atomic_store_n(obj, v, __ATOMIC_RELAXED)
#define px_atomic_store_explicit(obj, v, order) __atomic_store_n(obj, v, order)
#define px_atomic_store(obj, v) px_atomic_store_explicit(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_load_explicit(obj, order) __atomic_load_n(obj, order)
#define px_atomic_load(obj) px_atomic_load_explicit(obj, __ATOMIC_SEQ_CST)
#define px_atomic_exchange_explicit(obj, v, order) __atomic_exchange_n(obj, v, order)
#define px_atomic_exchange(obj, v) px_atomic_exchange_explicit(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_compare_exchange_strong_explicit(obj, expected, v, ok, fail) \
    __atomic_compare_exchange_n(obj, expected, v, 0, ok, fail)
#define px_atomic_compare_exchange_weak_explicit(obj, expected, v, ok, fail) \
    __atomic_compare_exchange_n(obj, expected, v, 1, ok, fail)
#define px_atomic_compare_exchange_strong(obj, expected, v) \
    px_atomic_compare_exchange_strong_explicit(obj, expected, v, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define px_atomic_compare_exchange_weak(obj, expected, v) \
    px_atomic_compare_exchange_weak_explicit(obj, expected, v, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define px_atomic_fetch_add_explicit(obj, v, order) __atomic_fetch_add(obj, v, order)
#define px_atomic_fetch_add(obj, v) __atomic_fetch_add(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_fetch_sub_explicit(obj, v, order) __atomic_fetch_sub(obj, v, order)
#define px_atomic_fetch_sub(obj, v) __atomic_fetch_sub(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_fetch_or_explicit(obj, v, order) __atomic_fetch_or(obj, v, order)
#define px_atomic_fetch_or(obj, v) __atomic_fetch_or(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_fetch_and_explicit(obj, v, order) __atomic_fetch_and(obj, v, order)
#define px_atomic_fetch_and(obj, v) __atomic_fetch_and(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_fetch_xor_explicit(obj, v, order) __atomic_fetch_xor(obj, v, order)
#define px_atomic_fetch_xor(obj, v) __atomic_fetch_xor(obj, v, __ATOMIC_SEQ_CST)
#define px_atomic_is_lock_free(obj) __atomic_is_lock_free(sizeof *(obj), obj)
#define px_atomic_thread_fence(order) __atomic_thread_fence(order)
#define px_atomic_signal_fence(order) __atomic_signal_fence(order)
#define px_kill_dependency(v) __extension__ ({ __typeof__(v) px_v_ = (v); px_v_; })

/* An atomic_flag is one byte of storage. */
#define px_atomic_flag_test_and_set_explicit(flag, order) __atomic_test_and_set(flag, order)
#define px_atomic_flag_test_and_set(flag) __atomic_test_and_set(flag, __ATOMIC_SEQ_CST)
#define px_atomic_flag_clear_explicit(flag, order) __atomic_clear(flag, order)
#define px_atomic_flag_clear(flag) __atomic_clear(flag, __ATOMIC_SEQ_CST)

#endif
