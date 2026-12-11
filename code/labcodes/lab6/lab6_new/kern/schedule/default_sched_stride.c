#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>
#include <stdio.h>

//lab6 function3 2411041

/*
 * BIG_STRIDE 取 32 位有符号整数最大值 0x7FFFFFFF：
 * 由于队列中任意两进程的 stride 之差不超过 PASS_MAX <= BIG_STRIDE，
 * 将无符号差值转为 int32_t 即可在 uint32_t 回绕溢出时保持正确偏序比较。
 */
#define BIG_STRIDE 0x7FFFFFFFU

/*
 * proc_stride_comp_f - 比较两个斜堆节点对应进程的 stride 大小。
 * 返回值符合 libs/skew_heap.h 约定：a < b 返回 -1，相等返回 0，a > b 返回 1。
 */
static int
proc_stride_comp_f(void *a, void *b)
{
    struct proc_struct *p = le2proc(a, lab6_run_pool);
    struct proc_struct *q = le2proc(b, lab6_run_pool);
    int32_t c = (int32_t)(p->lab6_stride - q->lab6_stride);
    if (c > 0)
    {
        return 1;
    }
    else if (c == 0)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

/*
 * stride_init - 初始化 Stride 运行队列为空状态，并设置默认最大时间片。
 */
static void
stride_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->stride_list = 0;
}

static void
stride_list_init(struct run_queue *rq)
{
    stride_init(rq);
    rq->stride_list = 1;
}

/*
 * stride_enqueue - 将可运行进程插入斜堆运行队列并维护时间片、队列归属与计数。
 */
static void
stride_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL);
    if (rq->stride_list)
    {
        assert(list_empty(&(proc->run_link)));
        list_add_before(&(rq->run_list), &(proc->run_link));
    }
    else
    {
        rq->lab6_run_pool = skew_heap_insert(rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f);
    }
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }
    proc->rq = rq;
    rq->proc_num++;
}

/*
 * stride_dequeue - 将指定进程从斜堆运行队列中移除，复位节点指针并同步计数。
 */
static void
stride_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && rq->proc_num > 0);
    if (rq->stride_list)
    {
        assert(!list_empty(&(proc->run_link)));
        list_del_init(&(proc->run_link));
    }
    else
    {
        rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f);
        skew_heap_init(&(proc->lab6_run_pool));
    }
    proc->rq = NULL;
    rq->proc_num--;
}

/*
 * stride_pick_next - 选取当前 stride 最小的进程并按优先级递增其 stride。
 * 对 priority == 0 防除零按步长 BIG_STRIDE 处理，避免除零异常或步长为 0 导致饥饿。
 */
static struct proc_struct *
stride_pick_next(struct run_queue *rq)
{
    struct proc_struct *p;
    if (rq->stride_list)
    {
        list_entry_t *le = list_next(&(rq->run_list));
        if (le == &(rq->run_list))
        {
            return NULL;
        }
        p = le2proc(le, run_link);
        le = list_next(le);
        while (le != &(rq->run_list))
        {
            struct proc_struct *q = le2proc(le, run_link);
            if ((int32_t)(p->lab6_stride - q->lab6_stride) > 0)
            {
                p = q;
            }
            le = list_next(le);
        }
    }
    else
    {
        if (rq->lab6_run_pool == NULL)
        {
            return NULL;
        }
        p = le2proc(rq->lab6_run_pool, lab6_run_pool);
    }
    uint32_t pass;
    if (p->lab6_priority == 0)
    {
        pass = BIG_STRIDE;
    }
    else
    {
        pass = BIG_STRIDE / p->lab6_priority;
        if (pass == 0)
        {
            pass = 1;
        }
    }
    p->lab6_stride += pass;
    return p;
}

/*
 * stride_proc_tick - 消耗当前进程剩余时间片，耗尽时置位 need_resched。
 */
static void
stride_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    if (proc->time_slice <= 0)
    {
        proc->need_resched = 1;
    }
}

struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};

struct sched_class stride_list_sched_class = {
    .name = "stride_list_scheduler",
    .init = stride_list_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
