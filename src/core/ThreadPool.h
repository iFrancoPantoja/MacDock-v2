#pragma once
#include <windows.h>

#include <exception>
#include <functional>
#include <memory>
#include <thread>
#include <utility>

namespace macdock::threadpool {

namespace detail {

struct Task {
    std::function<void()> fn;
    bool belowNormal = false;
};

struct PriorityScope {
    int previous = THREAD_PRIORITY_NORMAL;
    bool active = false;

    explicit PriorityScope(bool belowNormal) {
        if (!belowNormal) return;
        const int prev = GetThreadPriority(GetCurrentThread());
        if (prev != THREAD_PRIORITY_ERROR_RETURN && prev != THREAD_PRIORITY_BELOW_NORMAL) {
            if (SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL)) {
                previous = prev;
                active = true;
            }
        }
    }

    ~PriorityScope() {
        if (active) {
            SetThreadPriority(GetCurrentThread(), previous);
        }
    }

    PriorityScope(const PriorityScope&) = delete;
    PriorityScope& operator=(const PriorityScope&) = delete;
};

inline VOID CALLBACK WorkCallback(PTP_CALLBACK_INSTANCE /*instance*/, PVOID context) {
    std::unique_ptr<Task> task(static_cast<Task*>(context));
    if (!task || !task->fn) return;
    PriorityScope prio(task->belowNormal);
    try {
        task->fn();
    } catch (...) {
    }
}

}  // namespace detail

template <typename Fn>
inline void Submit(Fn&& fn, bool belowNormal = false) {
    auto task = std::make_unique<detail::Task>(detail::Task{std::forward<Fn>(fn), belowNormal});
    if (TrySubmitThreadpoolCallback(&detail::WorkCallback, task.get(), nullptr)) {
        task.release();
        return;
    }
    try {
        std::thread([fallback = std::move(task)]() {
            if (!fallback || !fallback->fn) return;
            detail::PriorityScope prio(fallback->belowNormal);
            try {
                fallback->fn();
            } catch (...) {
            }
        }).detach();
    } catch (...) {
    }
}

}  // namespace macdock::threadpool
