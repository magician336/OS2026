#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 function2 2412727
static void
RR_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->lab6_run_pool = NULL;
}

static void
RR_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc != idleproc && proc->rq == NULL && list_empty(&proc->run_link));
    // 哨兵之前是队尾。主动让出 CPU 的进程保留尚未用完的时间片。
    list_add_before(&rq->run_list, &proc->run_link);
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }
    proc->rq = rq;
    rq->proc_num++;
}

static void
RR_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && rq->proc_num > 0 && !list_empty(&proc->run_link));
    // 摘下后恢复自环，后续入队时才能检查节点是否已经挂在链表上。
    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
RR_pick_next(struct run_queue *rq)
{
    if (list_empty(&rq->run_list))
    {
        return NULL;
    }
    return le2proc(list_next(&rq->run_list), run_link);
}

static void
RR_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    if (proc->time_slice <= 0)
    {
        proc->need_resched = 1;
    }
}

struct sched_class default_sched_class = {
    .name = "RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = RR_proc_tick,
};

// Challenge 1: FIFO and SJF share the list but do not preempt on a tick.
static void
nonpreemptive_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
}

static uint32_t
SJF_burst_hint(const struct run_queue *rq, const struct proc_struct *proc)
{
    // In SJF mode only, lab6_priority is the caller's estimate in ticks.
    return proc->lab6_priority != 0 ? proc->lab6_priority : rq->max_time_slice;
}

static struct proc_struct *
SJF_pick_next(struct run_queue *rq)
{
    struct proc_struct *shortest = NULL;
    list_entry_t *head = &rq->run_list;
    for (list_entry_t *entry = list_next(head); entry != head; entry = list_next(entry))
    {
        struct proc_struct *proc = le2proc(entry, run_link);
        if (shortest == NULL || SJF_burst_hint(rq, proc) < SJF_burst_hint(rq, shortest))
        {
            shortest = proc;
        }
    }
    return shortest;
}

struct sched_class fifo_sched_class = {
    .name = "FIFO_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = nonpreemptive_proc_tick,
};

struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = SJF_pick_next,
    .proc_tick = nonpreemptive_proc_tick,
};

// 数值大的任务优先。只在严格更高时替换候选，同级按入队次序选择。
static struct proc_struct *
priority_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    list_entry_t *head = &rq->run_list;
    for (list_entry_t *entry = list_next(head); entry != head; entry = list_next(entry))
    {
        struct proc_struct *proc = le2proc(entry, run_link);
        if (best == NULL || proc->lab6_priority > best->lab6_priority)
        {
            best = proc;
        }
    }
    return best;
}

struct sched_class priority_sched_class = {
    .name = "priority_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = priority_pick_next,
    .proc_tick = nonpreemptive_proc_tick,
};

static void
priority_rr_tick(struct run_queue *rq, struct proc_struct *proc)
{
    RR_proc_tick(rq, proc);
    struct proc_struct *best = priority_pick_next(rq);
    if (best != NULL && best->lab6_priority > proc->lab6_priority)
    {
        // 至迟下一个 tick 请求抢占；低优先级任务下次继续使用剩余时间片。
        proc->need_resched = 1;
    }
}

struct sched_class priority_rr_sched_class = {
    .name = "priority_RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = priority_pick_next,
    .proc_tick = priority_rr_tick,
};
