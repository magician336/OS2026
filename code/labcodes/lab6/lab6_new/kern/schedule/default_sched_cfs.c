#include <assert.h>
#include <default_sched.h>
#include <proc.h>

// 一个 tick 的虚拟时间单位。除以任意非零 uint32_t 权重仍至少前进一单位。
#define VRUNTIME_UNIT (1ULL << 32)

static uint32_t
task_weight(const struct proc_struct *proc)
{
    return proc->lab6_priority ? proc->lab6_priority : 1;
}

static int
compare_vruntime(void *a, void *b)
{
    unsigned __int128 x = le2proc(a, lab6_run_pool)->vruntime;
    unsigned __int128 y = le2proc(b, lab6_run_pool)->vruntime;
    return (x > y) - (x < y);
}

static void
cfs_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->min_vruntime = rq->queued_weight = 0;
}

static struct proc_struct *
cfs_pick_next(struct run_queue *rq)
{
    if (rq->lab6_run_pool == NULL)
    {
        return NULL;
    }
    return le2proc(rq->lab6_run_pool, lab6_run_pool);
}

static void
cfs_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc != idleproc && proc->rq == NULL);
    // 睡眠不积累 CPU 配额。新建或刚唤醒的进程从队列当前的公平起点参与竞争。
    if (proc->vruntime < rq->min_vruntime)
    {
        proc->vruntime = rq->min_vruntime;
    }
    rq->lab6_run_pool = skew_heap_insert(rq->lab6_run_pool, &proc->lab6_run_pool, compare_vruntime);
    rq->queued_weight += task_weight(proc);
    rq->proc_num++;
    proc->rq = rq;
}

static void
cfs_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && rq->proc_num > 0);
    rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool, &proc->lab6_run_pool, compare_vruntime);
    skew_heap_init(&proc->lab6_run_pool);
    rq->queued_weight -= task_weight(proc);
    rq->proc_num--;
    proc->rq = NULL;
    proc->time_slice = 0; // CFS 在这里记录本次获选以来实际运行的 tick 数。
}

static void
cfs_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    uint32_t weight = task_weight(proc);
    proc->vruntime += VRUNTIME_UNIT / weight;
    struct proc_struct *first = cfs_pick_next(rq);
    unsigned __int128 floor = proc->vruntime;
    if (first != NULL && first->vruntime < floor)
    {
        floor = first->vruntime;
    }
    if (rq->min_vruntime < floor)
    {
        rq->min_vruntime = floor;
    }
    if (first == NULL)
    {
        proc->time_slice = 0;
        return;
    }

    // 周期至少给每个活跃任务留一个 tick。使用 64 位计算加权份额。
    unsigned int period = rq->proc_num + 1;
    if (period < (unsigned int)rq->max_time_slice)
    {
        period = rq->max_time_slice;
    }
    uint64_t ideal = (uint64_t)period * weight / (rq->queued_weight + weight);
    if (++proc->time_slice >= (ideal ? ideal : 1))
    {
        proc->need_resched = 1;
    }
}

struct sched_class cfs_sched_class = {
    .name = "CFS_scheduler",
    .init = cfs_init,
    .enqueue = cfs_enqueue,
    .dequeue = cfs_dequeue,
    .pick_next = cfs_pick_next,
    .proc_tick = cfs_proc_tick,
};
