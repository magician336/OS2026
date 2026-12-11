#include <assert.h>
#include <default_sched.h>
#include <proc.h>
#include <stdio.h>

struct job_spec
{
    int arrival;
    int service;
    uint32_t burst_hint;
    uint32_t priority;
};

struct job
{
    struct proc_struct proc;
    int remaining;
    int first_run;
};

static void
check_rr(void)
{
    struct sched_class *rr = &default_sched_class;
    struct run_queue rq = {0};
    struct proc_struct a = {.time_slice = 2};
    struct proc_struct b = {.time_slice = MAX_TIME_SLICE + 1};
    list_init(&a.run_link);
    list_init(&b.run_link);
    rr->init(&rq);
    assert(rq.proc_num == 0 && rq.max_time_slice == MAX_TIME_SLICE);
    assert(rr->pick_next(&rq) == NULL);

    rr->enqueue(&rq, &a);
    rr->enqueue(&rq, &b);
    assert(a.rq == &rq && a.time_slice == 2);
    assert(b.rq == &rq && b.time_slice == MAX_TIME_SLICE);
    assert(rq.proc_num == 2 && rr->pick_next(&rq) == &a);
    assert(rr->pick_next(&rq) == &a);
    rr->dequeue(&rq, &a);
    assert(a.rq == NULL && list_empty(&a.run_link));
    rr->proc_tick(&rq, &a);
    assert(!a.need_resched && a.time_slice == 1);
    rr->proc_tick(&rq, &a);
    rr->proc_tick(&rq, &a);
    assert(a.need_resched && a.time_slice == 0);
    rr->enqueue(&rq, &a);
    assert(a.time_slice == MAX_TIME_SLICE && rr->pick_next(&rq) == &b);
    rr->dequeue(&rq, &b);
    rr->dequeue(&rq, &a);
    assert(rq.proc_num == 0 && rr->pick_next(&rq) == NULL);
    cprintf("[RR boundaries] PASS\n");
}

#define MAX_JOBS 4

static void
print_average(int sum, int count)
{
    int hundredths = (sum * 100 + count / 2) / count;
    cprintf("%d.%02d", hundredths / 100, hundredths % 100);
}

static void
run_workload(const char *name, struct sched_class *policy,
             const struct job_spec specs[], int count, const char *expected)
{
    struct run_queue rq;
    struct job jobs[MAX_JOBS] = {0};
    struct job *running = NULL;
    int completed = 0, turnaround = 0, waiting = 0, response = 0;

    assert(count > 0 && count <= MAX_JOBS);
    policy->init(&rq);
    for (int i = 0; i < count; i++)
    {
        list_init(&jobs[i].proc.run_link);
        jobs[i].proc.lab6_priority = policy == &sjf_sched_class ? specs[i].burst_hint : specs[i].priority;
        jobs[i].remaining = specs[i].service;
        jobs[i].first_run = -1;
    }

    cprintf("%s %s ", name, policy->name);
    int tick = 0;
    for (; completed < count; tick++)
    {
        for (int i = 0; i < count; i++)
        {
            if (specs[i].arrival == tick)
            {
                policy->enqueue(&rq, &jobs[i].proc);
            }
        }
        if (running == NULL)
        {
            struct proc_struct *next = policy->pick_next(&rq);
            if (next != NULL)
            {
                policy->dequeue(&rq, next);
                running = to_struct(next, struct job, proc);
                if (running->first_run < 0)
                {
                    running->first_run = tick;
                }
            }
        }
        if (running == NULL)
        {
            assert(expected[tick] == '.');
            cprintf(".");
            continue;
        }

        int i = running - jobs;
        assert(expected[tick] == 'A' + i);
        cprintf("%c", 'A' + i);
        policy->proc_tick(&rq, &running->proc);
        if (--running->remaining == 0)
        {
            int job_turnaround = tick + 1 - specs[i].arrival;
            turnaround += job_turnaround;
            waiting += job_turnaround - specs[i].service;
            response += running->first_run - specs[i].arrival;
            completed++;
            running = NULL;
        }
        else if (running->proc.need_resched)
        {
            running->proc.need_resched = 0;
            policy->enqueue(&rq, &running->proc);
            running = NULL;
        }
    }
    assert(expected[tick] == '\0');
    assert(rq.proc_num == 0 && policy->pick_next(&rq) == NULL);
    cprintf("  ");
    print_average(turnaround, count);
    cprintf(" / ");
    print_average(waiting, count);
    cprintf(" / ");
    print_average(response, count);
    cprintf("\n");
}

// 所有任务一直就绪。只在真实的时间片结束时重新选队首，按执行 tick 计份额。
static void
check_shares(struct sched_class *policy)
{
    struct run_queue rq = {0};
    struct proc_struct tasks[] = {{.lab6_priority = 1}, {.lab6_priority = 2}, {.lab6_priority = 5}};
    int ticks[3] = {0};
    struct proc_struct *running = NULL;
    policy->init(&rq);
    for (int i = 0; i < 3; i++)
    {
        list_init(&tasks[i].run_link);
        policy->enqueue(&rq, &tasks[i]);
    }
    for (int t = 0; t < 800; t++)
    {
        if (running == NULL)
        {
            running = policy->pick_next(&rq);
            assert(running != NULL);
            policy->dequeue(&rq, running);
        }
        ticks[running - tasks]++;
        policy->proc_tick(&rq, running);
        if (running->need_resched)
        {
            running->need_resched = 0;
            policy->enqueue(&rq, running);
            running = NULL;
        }
    }
    for (int i = 0; i < 3; i++)
    {
        int target = 100 * tasks[i].lab6_priority;
        assert(ticks[i] >= target - MAX_TIME_SLICE && ticks[i] <= target + MAX_TIME_SLICE);
    }
    cprintf("[Weighted ticks] %s  %d %d %d / 800  PASS\n", policy->name, ticks[0], ticks[1], ticks[2]);
}

static void
check_cfs_wakeup(void)
{
    struct sched_class *cfs = &cfs_sched_class;
    struct run_queue rq = {0};
    struct proc_struct running = {0}, sleeper = {0}, newborn = {0};
    cfs->init(&rq);
    assert(cfs->pick_next(&rq) == NULL);
    cfs->enqueue(&rq, &sleeper);
    cfs->dequeue(&rq, &sleeper);
    cfs->proc_tick(&rq, &sleeper);
    assert(sleeper.vruntime > 0 && !sleeper.need_resched); // 零权重和独占 CPU
    cfs->enqueue(&rq, &running);
    cfs->dequeue(&rq, &running);
    for (int t = 0; t < 8; t++)
    {
        cfs->proc_tick(&rq, &running);
    }
    assert(rq.min_vruntime == running.vruntime && sleeper.vruntime < rq.min_vruntime);
    cfs->enqueue(&rq, &sleeper);
    cfs->enqueue(&rq, &newborn);
    assert(sleeper.vruntime == rq.min_vruntime && newborn.vruntime == rq.min_vruntime);
    struct proc_struct *first = cfs->pick_next(&rq);
    assert(first == cfs->pick_next(&rq) && first->vruntime == rq.min_vruntime && rq.queued_weight == 2);
    // 运行中的进程可通过系统调用改权重，下一 tick 的计费立即按新权重生效。
    running.lab6_priority = 2;
    cfs->proc_tick(&rq, &running);
    assert(running.vruntime - rq.min_vruntime == (1ULL << 31));
    cfs->proc_tick(&rq, &running);
    assert(running.need_resched && rq.min_vruntime == first->vruntime);
    cfs->dequeue(&rq, &sleeper);
    cfs->dequeue(&rq, &newborn);
    assert(rq.proc_num == 0 && rq.queued_weight == 0 && cfs->pick_next(&rq) == NULL);
    cprintf("[CFS admission, wakeup and reweight] PASS\n");
}

void
sched_benchmark(void)
{
    const struct job_spec batch[] = {{0, 12, 12, 1}, {0, 2, 2, 3}, {0, 1, 1, 2}};
    const struct job_spec staggered[] = {{0, 10, 10, 1}, {1, 2, 2, 3}, {1, 1, 1, 2}};
    const struct job_spec wrong_hints[] = {{0, 2, 9, 1}, {0, 9, 1, 3}, {0, 1, 0, 2}, {0, 1, 0, 3}};
    const struct
    {
        struct sched_class *policy;
        const char *batch_trace;
        const char *staggered_trace;
        const char *wrong_hints_trace;
    } expectations[] = {
        {&default_sched_class, "AAAAABBCAAAAAAA", "AAAAABBCAAAAA", "AABBBBBCDBBBB"},
        {&fifo_sched_class, "AAAAAAAAAAAABBC", "AAAAAAAAAABBC", "AABBBBBBBBBCD"},
        {&sjf_sched_class, "CBBAAAAAAAAAAAA", "AAAAAAAAAACBB", "BBBBBBBBBCDAA"},
        {&priority_sched_class, "BBCAAAAAAAAAAAA", "AAAAAAAAAABBC", "BBBBBBBBBDCAA"},
        {&priority_rr_sched_class, "BBCAAAAAAAAAAAA", "AABBCAAAAAAAA", "BBBBBDBBBBCAA"},
    };

    check_rr();
    check_shares(&stride_sched_class);
    check_shares(&stride_list_sched_class);
    check_shares(&cfs_sched_class);
    check_cfs_wakeup();
    cprintf("Workload Policy Trace (one char/tick) Mean turnaround / waiting / response\n");
    for (unsigned int i = 0; i < sizeof(expectations) / sizeof(expectations[0]); i++)
    {
        struct sched_class *policy = expectations[i].policy;
        run_workload("batch", policy, batch, sizeof(batch) / sizeof(batch[0]), expectations[i].batch_trace);
        run_workload("staggered", policy, staggered, sizeof(staggered) / sizeof(staggered[0]),
                     expectations[i].staggered_trace);
        run_workload("wrong-hints", policy, wrong_hints, sizeof(wrong_hints) / sizeof(wrong_hints[0]),
                     expectations[i].wrong_hints_trace);
    }
    cprintf("[Scheduling benchmark] PASS\n");
}
