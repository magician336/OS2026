#include <sync_watch.h>
#include <proc.h>
#include <sync.h>
#include <stdio.h>
#include <kmonitor.h>

// 单核 uCore 中每个线程同时至多阻塞在一个独占资源上。
// 等待边指向资源本身，使持有者交接后无需逐个更新等待者。
static sync_watch_t *waiting[MAX_PID];

static void __noreturn
watch_stop(const char *reason, sync_watch_t *watch) {
    intr_disable();
    int pid = current->pid;
    cprintf("[sync-watch] %s: pid=%d resource=%s owner=%d\n",
            reason, pid, watch->name, watch->owner);
    if (waiting[pid] != NULL) {
        do {
            sync_watch_t *edge = waiting[pid];
            cprintf("  pid %d waits for %s held by pid %d\n",
                    pid, edge->name, edge->owner);
            pid = edge->owner;
        } while (pid != current->pid);
    }
    // 本实验的 panic 会直接关机。保留现场供调试监视器检查。
    for (;;) {
        kmonitor(NULL);
    }
}

void
sync_watch_enter(sync_watch_t *watch) {
    bool intr_flag;
    local_intr_save(intr_flag);
    if (watch->owner != 0) {
        watch_stop(watch->owner == current->pid ? "reentry" : "overlap", watch);
    }
    watch->owner = current->pid;
    local_intr_restore(intr_flag);
}

void
sync_watch_leave(sync_watch_t *watch) {
    bool intr_flag;
    local_intr_save(intr_flag);
    if (watch->owner != current->pid) {
        watch_stop("invalid release", watch);
    }
    watch->owner = 0;
    local_intr_restore(intr_flag);
}

void
sync_watch_down(sync_watch_t *watch, semaphore_t *mutex) {
    int pid = current->pid;
    bool intr_flag;
    local_intr_save(intr_flag);
    if (watch->owner == pid) {
        watch_stop("reentry", watch);
    }
    if (mutex->value == 0) {
        waiting[pid] = watch;
        // 之前的等待图无环，新增的边若形成环，必然回到当前线程。
        int owner = watch->owner;
        while (owner != 0 && waiting[owner] != NULL) {
            if (owner == pid) {
                watch_stop("circular wait", watch);
            }
            owner = waiting[owner]->owner;
        }
    }
    local_intr_restore(intr_flag);

    down(mutex);
    local_intr_save(intr_flag);
    waiting[pid] = NULL;
    sync_watch_enter(watch);
    local_intr_restore(intr_flag);
}
