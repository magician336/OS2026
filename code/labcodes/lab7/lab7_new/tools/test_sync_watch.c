// 仅由 check_member_b.py 编入临时测试内核，故障用例各自独立启动。
#include <assert.h>
#include <proc.h>
#include <stdio.h>
#include <sync_watch.h>

static semaphore_t fork_a, fork_b, ready;
static sync_watch_t a = {.name = "fork-A"};
static sync_watch_t b = {.name = "fork-B"};

static int
take_b_then_a(void *arg) {
    sync_watch_down(&b, &fork_b);
    up(&ready);
    sync_watch_down(&a, &fork_a);
    sync_watch_leave(&a);
    up(&fork_a);
    sync_watch_leave(&b);
    up(&fork_b);
    return 0;
}

// 父线程持有 A，子线程持有 B 并申请 A。此时只有一条等待边。
static int
start_pair(void) {
    sem_init(&fork_a, 1);
    sem_init(&fork_b, 1);
    sem_init(&ready, 0);
    sync_watch_down(&a, &fork_a);
    int pid = kernel_thread(take_b_then_a, NULL, 0);
    assert(pid > 0);
    down(&ready);
    assert(b.owner == pid && !wait_queue_empty(&fork_a.wait_queue));
    return pid;
}

void
test_watch_contention(void) {
    int pid = start_pair();
    sync_watch_leave(&a);
    up(&fork_a);
    assert(do_wait(pid, NULL) == 0);
    assert(a.owner == 0 && b.owner == 0);
    assert(fork_a.value == 1 && fork_b.value == 1);
    cprintf("[sync-watch] contention resolved\n");
}

void
test_watch_cycle(void) {
    start_pair();
    sync_watch_down(&b, &fork_b);
    panic("missed circular wait");
}

void
test_watch_reentry(void) {
    sem_init(&fork_a, 1);
    sync_watch_down(&a, &fork_a);
    sync_watch_down(&a, &fork_a);
    panic("missed reentry");
}

static int
second_entrant(void *arg) {
    sync_watch_down(&a, &fork_a);
    panic("missed overlap");
}

void
test_watch_overlap(void) {
    // 故意给同一互斥区两个许可，第二个线程能通过 down，但不应通过占用检查。
    sem_init(&fork_a, 2);
    sync_watch_down(&a, &fork_a);
    int pid = kernel_thread(second_entrant, NULL, 0);
    assert(pid > 0);
    do_wait(pid, NULL);
    panic("overlap test unexpectedly returned");
}
