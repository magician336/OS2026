# Lab 6 Prompt 记录

本文件汇总 Lab 6 实际使用的全部提示词及其迭代过程。各成员完成本人负责模块后，请将完整的四段式 `[PROMPT]` / `[RELY]` / `[GUARANTEE]` / `[SPECIFICATION]` 提示词、事实来源及迭代中遇到的问题追加到对应章节；由本次最终统筹人**成员 A（2411046-梁家瑞）**在合入后统一汇总核对。不得只保留最后一次提示词，不得写入 API Key、密码或其他凭据。

---

## Prompt A：功能模块一（调度器框架准备、代码更新与理解）与最终集成（2411046-梁家瑞）

### Prompt A-1：调度器框架代码阅读与报告结构润色

[PROMPT]
任务：阅读 Lab6 工程和成员 A 负责的实验要求，按照实验报告模板检查并润色成员 A 报告的结构。报告覆盖 `alloc_proc`、`interrupt_handler`、调度器框架六项分析、实现迭代和验证边界。
操作要求：只检查代码理解和报告结构，不生成或修改实验代码；不改变本人提供的事实，不把待完成的成员 B RR 测试写成已通过。
输出要求：保持 Markdown 报告结构，补齐目的、环境、整体逻辑、模块实现、spec、测试边界、知识点和 AI 使用说明。

[RELY]
依赖实际工程中的 `proc_struct`、`run_queue`、`sched_class`、`sched_init`、`wakeup_proc`、`schedule`、`interrupt_handler`、`tools/test_lab6.c` 和本人执行的构建记录；信息不足处保留待验证说明。

[GUARANTEE]
必须保留并组织 `alloc_proc`、`interrupt_handler`、`struct sched_class`、`struct run_queue`、`sched_init`、`wakeup_proc`、`schedule`、`need_resched`、调度流程和算法切换章节。

[SPECIFICATION]
**Pre-Condition**：输入为本人完成的代码说明、真实工程接口和真实测试记录。
**Post-Condition**：报告结构完整，代码职责和调度流程准确，未虚构 RR、QEMU 或 grade 结果。
**Case 1**：缺少动态测试结果时明确标注“等待成员 B 合入后验证”。
**Case 2**：发现代码或字段说明与工程不一致时以工程真实定义为准并保留问题说明。
**Requirements**：AI 使用范围只能体现为阅读代码、检查报告结构和润色 Markdown 表达。

### 成员 A 实现与验证记录

成员 A 根据真实工程接口完成两个标注区的代码：初始化运行队列相关字段，并把时钟中断转交 `sched_class_proc_tick`。`git diff --check` 和源码静态核对应在本地完成；成员 B 的 `default_sched.c` 仍为骨架，因此不记录 RR 或整机 grade 已通过。

---

## Prompt B：功能模块二（Round Robin 调度算法）与 Challenge 1（2412727-刘蔚霖）


### Prompt B-1：Round Robin 调度算法（功能模块二）

~~~text
[PROMPT]
任务：
在 `code/labcodes/lab6/lab6_new/kern/schedule/default_sched.c` 的 `//lab6 function2 YOUR CODE` 标注区实现完整的 Round Robin（RR）时间片轮转调度算法模块，并通过 `default_sched_class` 接入 uCore 统一调度器框架。

操作要求：
- 直接修改 `code/labcodes/lab6/lab6_new/kern/schedule/default_sched.c`，并将注释标记 `//lab6 function2 YOUR CODE` 替换为 `//lab6 function2 2412727`；
- 保留文件顶部既有 `#include` 指令，严格遵守工程既有 C 代码风格；
- 使用工程提供的双向循环链表接口组织运行队列，正确维护进程所属队列、链表节点、进程数量及剩余时间片；
- 不修改成员 A 负责的 `kern/process/proc.c`、`kern/trap/trap.c`，不修改成员 C 负责的 `kern/schedule/default_sched_stride.c`；
- 保持调度框架现有接口及课程评分脚本不变，确保 RR 调度器能够作为系统默认调度器正常工作。

输出要求：
- 严格依据当前工程的真实结构体定义、双向循环链表接口和评分测试断言完成实现；
- 正确处理空运行队列、重复入队、时间片初始化、剩余时间片保留、时间片耗尽、空闲进程和链表节点复用等边界情况；
- 完成后在 `code/labcodes/lab6/lab6_new` 验证 `default_sched.c` 能够正常编译且不引入新增警告；
- 在隔离临时副本上通过 QEMU 4.1.1 完成 RR 单元测试、时间片及队列边界测试、`user/priority.c` 端到端验证和 `make grade` 整机评分。

[RELY]
1. `kern/schedule/sched.h` 调度框架定义：
   - `#define MAX_TIME_SLICE 5`
   - `struct sched_class { const char *name; void (*init)(struct run_queue *rq); void (*enqueue)(struct run_queue *rq, struct proc_struct *proc); void (*dequeue)(struct run_queue *rq, struct proc_struct *proc); struct proc_struct *(*pick_next)(struct run_queue *rq); void (*proc_tick)(struct run_queue *rq, struct proc_struct *proc); };`
   - `struct run_queue` 中与 RR 调度相关的字段：
     - `list_entry_t run_list;`
     - `unsigned int proc_num;`
     - `int max_time_slice;`
     - `skew_heap_entry_t *lab6_run_pool;`

2. `kern/schedule/default_sched.h` 对外声明：
   - `extern struct sched_class default_sched_class;`
   - `extern struct sched_class stride_sched_class;`

3. `kern/process/proc.h` 中与调度相关的进程控制块字段：
   - `volatile bool need_resched;`
   - `struct run_queue *rq;`
   - `list_entry_t run_link;`
   - `int time_slice;`
   - `skew_heap_entry_t lab6_run_pool;`
   - `uint32_t lab6_stride;`
   - `uint32_t lab6_priority;`
   - 全局进程指针：`extern struct proc_struct *idleproc, *initproc, *current;`
   - 节点转进程宏：`le2proc(le, member)`（即 `to_struct((le), struct proc_struct, member)`）。

4. `libs/list.h` 双向循环链表接口与操作约定：
   - `void list_init(list_entry_t *elm);`
   - `void list_add_before(list_entry_t *listelm, list_entry_t *elm);`
   - `void list_del_init(list_entry_t *listelm);`
   - `bool list_empty(list_entry_t *list);`
   - `list_entry_t *list_next(list_entry_t *listelm);`
   - `list_init` 将节点的前驱和后继指针均指向自身，形成空循环链表；
   - `list_add_before` 将新节点插入指定节点之前，因此向运行队列哨兵节点之前插入即可实现队尾入队；
   - `list_del_init` 在摘除节点后重新初始化该节点，使其恢复自环状态；
   - `list_empty` 用于判断运行队列是否为空，以及进程节点是否处于未挂链状态；
   - `list_next` 用于取得指定节点的后继节点。

5. `kern/schedule/sched.c` 调用顺序：
   - `sched_init()` 选择当前调度类，初始化全局运行队列，并调用 `sched_class->init(rq)`；
   - 默认情况下，当前调度类为 `default_sched_class`；
   - `wakeup_proc(proc)` 将进程状态设置为 `PROC_RUNNABLE`，清零等待状态，并在 `proc != current` 时调用 `sched_class_enqueue(proc)`；
   - `sched_class_enqueue(proc)` 在 `proc != idleproc` 时调用当前调度类的 `enqueue` 接口；
   - `schedule()` 在关闭本地中断的临界区内清零 `current->need_resched`，先对仍处于 `PROC_RUNNABLE` 状态的当前进程调用 `enqueue`，再调用 `next = pick_next()`，非空时紧接着调用 `dequeue(next)`；
   - 若 `pick_next()` 返回 `NULL`，由调度框架选择 `idleproc`；
   - 当 `next != current` 时，由 `proc_run(next)` 完成进程上下文切换；
   - `sched_class_proc_tick(proc)` 对 `proc == idleproc` 直接置 `proc->need_resched = 1`，否则调用 `sched_class->proc_tick(rq, proc)`。

6. `kern/process/proc.c` 与 `kern/trap/trap.c` 提供的前置条件：
   - `alloc_proc()` 应初始化 `proc->rq = NULL`、`proc->time_slice = 0`，并调用 `list_init(&proc->run_link)`；
   - `interrupt_handler()` 在 `IRQ_S_TIMER` 分支重新设置下一次时钟事件、递增 `ticks`，并在 `current != NULL` 时调用 `sched_class_proc_tick(current)`；
   - `trap()` 在返回用户态前检查 `current->need_resched`，根据需要调用 `schedule()`；
   - 上述公共机制由成员 A 负责实现，本模块通过统一调度类接口与其协作。

7. `tools/test_lab6.c` 中 `test_lab6_rr_scheduler()` 的真实断言：
   - `strcmp(default_sched_class.name, "RR_scheduler") == 0` 且 5 个回调指针非空；
   - 对 `memset` 清零后的 `test_rq` 调用 `init(&test_rq)` 后，`proc_num == 0` 且 `max_time_slice == MAX_TIME_SLICE`；
   - 对 `memset` 清零后的模拟进程执行 `list_init(&mock_proc.run_link)`，设置 `mock_proc.time_slice = 0`、`mock_proc.pid = 100`；
   - 调用 `enqueue(&test_rq, &mock_proc)` 后，`test_rq.proc_num == 1` 且 `mock_proc.time_slice == MAX_TIME_SLICE`；
   - 调用 `pick_next(&test_rq)` 后，返回值非空且 `p->pid == 100`；
   - `time_slice = 1, need_resched = 0` 时调用 `proc_tick` 后，`time_slice == 0 && need_resched == 1`；
   - 调用 `dequeue(&test_rq, &mock_proc)` 后，`test_rq.proc_num == 0`。

[GUARANTEE]
必须实现以下静态函数与全局调度类实例（位于 `kern/schedule/default_sched.c`）：
- `static void RR_init(struct run_queue *rq);`
- `static void RR_enqueue(struct run_queue *rq, struct proc_struct *proc);`
- `static void RR_dequeue(struct run_queue *rq, struct proc_struct *proc);`
- `static struct proc_struct *RR_pick_next(struct run_queue *rq);`
- `static void RR_proc_tick(struct run_queue *rq, struct proc_struct *proc);`
- `struct sched_class default_sched_class;`

必须保证以下运行队列不变量：
- `rq->proc_num` 始终等于当前运行队列中实际挂接的进程节点数量；
- 每个处于运行队列中的进程满足 `proc->rq == rq`；
- 每个已正常出队的进程满足 `proc->rq == NULL` 且 `list_empty(&proc->run_link)`；
- 同一进程不能重复插入运行队列；
- `idleproc` 不参与普通进程的运行队列竞争；
- RR 初始化、入队、出队、选择下一进程及处理时钟节拍的时间复杂度均为 O(1)。

允许使用工程已有的链表操作宏、进程转换宏及 `assert` 断言机制，不得改动任何公开函数签名或课程评分断言。

[SPECIFICATION]
## RR_init
Pre-Condition:
- `rq != NULL`；
- `rq` 指向一个有效的运行队列结构体，允许其所有字段初始值均为 0。

Post-Condition:
- 调用 `list_init(&rq->run_list)` 将运行队列初始化为空双向循环链表；
- 设置 `rq->proc_num = 0`；
- 显式设置 `rq->max_time_slice = MAX_TIME_SLICE`，保证独立调用初始化函数时也能获得正确的时间片上限；
- 设置 `rq->lab6_run_pool = NULL`；
- 初始化完成后满足 `list_empty(&rq->run_list)`。

## RR_enqueue
Pre-Condition:
- `rq != NULL`、`proc != NULL`；
- `proc != idleproc`；
- `proc->rq == NULL`；
- `list_empty(&proc->run_link)` 为真；
- 使用 `assert` 校验进程所属队列和链表节点状态，防止空闲进程入队及重复入队。

Post-Condition:
- 调用 `list_add_before(&rq->run_list, &proc->run_link)` 将进程插入运行队列尾部，保证先进先出的轮转顺序；
- Case 1（`proc->time_slice <= 0`）：进程首次入队或原时间片已经耗尽，将 `proc->time_slice` 重置为 `rq->max_time_slice`；
- Case 2（`proc->time_slice > rq->max_time_slice`）：剩余时间片超过合法上限，将其重置为 `rq->max_time_slice`；
- Case 3（`0 < proc->time_slice && proc->time_slice <= rq->max_time_slice`）：保留原有剩余时间片，使提前让出 CPU 的进程下次运行时能够继续使用剩余配额；
- 设置 `proc->rq = rq`；
- 执行 `rq->proc_num++`；
- 保持其他已入队进程之间的相对顺序不变。

## RR_dequeue
Pre-Condition:
- `rq != NULL`、`proc != NULL`；
- `proc->rq == rq`；
- `rq->proc_num > 0`；
- `!list_empty(&proc->run_link)`；
- 使用 `assert` 校验进程确实属于当前运行队列，防止错误出队或重复出队。

Post-Condition:
- 调用 `list_del_init(&proc->run_link)` 将进程节点从运行队列中摘除，并重新初始化该节点；
- 设置 `proc->rq = NULL`，清除进程与原运行队列的关联；
- 执行 `rq->proc_num--`；
- 出队后满足 `list_empty(&proc->run_link)`，保证进程后续能够安全地重新入队；
- 保留进程当前的剩余时间片及其他调度字段；
- 若移除的是最后一个进程，则运行队列恢复为空链表。

## RR_pick_next
Pre-Condition:
- `rq != NULL`；
- `rq->run_list` 已正确初始化。

Post-Condition:
- Case 1（空队列 `list_empty(&rq->run_list)`）：返回 `NULL`，由通用调度框架选择空闲进程；
- Case 2（非空队列）：调用 `list_next(&rq->run_list)` 获取队首节点，并通过 `le2proc(list_next(&rq->run_list), run_link)` 将其转换为对应的进程控制块指针并返回；
- 本函数仅负责选取下一进程，实际出队操作由 `schedule()` 随后调用 `RR_dequeue` 完成；
- 不修改运行队列链表结构、`rq->proc_num`、进程所属队列及剩余时间片；
- 在队列状态未发生变化时，连续调用两次 `RR_pick_next` 应返回同一进程。

## RR_proc_tick
Pre-Condition:
- `proc != NULL`；
- `proc` 指向当前需要处理时钟节拍的普通进程；
- 空闲进程的节拍处理由 `sched_class_proc_tick()` 统一完成。

Post-Condition:
- 若 `proc->time_slice > 0`，执行 `proc->time_slice--`；
- Case 1（更新后 `proc->time_slice > 0`）：保留当前 `need_resched` 状态，允许进程继续运行；
- Case 2（更新后 `proc->time_slice <= 0`）：设置 `proc->need_resched = 1`，请求内核在安全的调度时机重新选择进程；
- 当剩余时间片已经为 0 时，后续时钟节拍不会使其继续递减；
- 本函数不直接调用 `schedule()` 或 `proc_run()`，不直接操作运行队列，也不在此处重新分配时间片；
- 时间片重新分配由进程下一次入队时的 `RR_enqueue` 完成。

## default_sched_class
Post-Condition:
- 定义全局调度类实例 `default_sched_class`；
- `.name = "RR_scheduler"`；
- `.init = RR_init`；
- `.enqueue = RR_enqueue`；
- `.dequeue = RR_dequeue`；
- `.pick_next = RR_pick_next`；
- `.proc_tick = RR_proc_tick`；
- 全部函数指针均非空，能够通过 uCore 统一调度框架正常调用。
~~~

- **事实来源**：全部结构体字段、宏、函数签名与断言均核对自 `code/labcodes/lab6/lab6_new` 下的 `kern/schedule/sched.h`、`kern/schedule/default_sched.h`、`kern/schedule/sched.c`、`kern/schedule/default_sched.c`、`kern/process/proc.h`、`libs/list.h` 与 `tools/test_lab6.c`。
- **迭代过程**：首次完成 RR 调度器后，RR 与 Stride 单元测试均通过，但整机运行时触发 `list_empty(&proc->run_link)` 断言。排查发现前序实验的 PCB 初始化仅对链表节点进行了清零。随后在隔离副本中补齐链表节点初始化、时钟节拍转发及旧版 `DEBUG_GRADE` 提前终止问题，完成整机验证。成员 A 的正式框架合入后重新执行完整评分。
- **验证映射**：在 RISC-V GCC 13.2.0 与 QEMU 4.1.1 环境下通过 `test_lab6_rr_scheduler()`、空队列、有效剩余时间片保留、非法时间片重置、重复选取、节点复用及时间片耗尽等边界测试。整机 `make grade` 实测为 `60/60`，`user/priority.c` 输出 `sched result: 1 1 1 1 1`，最终输出 `init check memory pass.`。

### Prompt B-2：其他基本调度算法实现与定量对比（Challenge 1）

~~~text
[PROMPT]
任务：
在已经完成 Round Robin 调度算法的基础上，按照 Lab 6 扩展练习 Challenge 1 的要求，在 uCore 统一调度器框架下实现 FIFO、SJF、非抢占式固定优先级调度和优先级 Round Robin 调度算法，并设计可重复运行的测试用例，定量比较不同调度算法的平均周转时间、平均等待时间和平均响应时间。

操作要求：
- 在 `kern/schedule/default_sched.c` 中增加各扩展调度算法的实现；
- 在 `kern/schedule/default_sched.h` 中增加对应调度类的对外声明；
- 在 `kern/schedule/sched.c` 和 `Makefile` 中增加编译期调度算法选择机制；
- 在 `tools/sched_benchmark.c` 中实现独立的调度算法基准测试；
- 尽可能复用已有 RR 调度算法中的运行队列初始化、入队、出队及时间片处理逻辑；
- 保持 RR 为默认调度算法，保留已有 Stride 及其他调度类的接口和实现；
- 保留课程原有评分脚本、测试断言及测试注入位置。

输出要求：
- 实现能够通过统一 `struct sched_class` 接口调用的四种扩展调度算法；
- 支持通过 `make LAB6_SCHED=<policy> qemu` 选择需要运行的调度算法；
- 支持通过 `make sched-benchmark` 在 QEMU 中运行确定性调度基准测试；
- 使用相同的作业到达时间和实际服务时间进行对照，输出每种算法的运行轨迹、平均周转时间、平均等待时间及平均响应时间；
- 根据实际测试结果分析各调度算法的优缺点、适用场景、抢占特性及可能出现的饥饿问题。

[RELY]
1. 功能模块二已经实现以下 RR 调度接口：
   - `RR_init`
   - `RR_enqueue`
   - `RR_dequeue`
   - `RR_pick_next`
   - `RR_proc_tick`
   - `default_sched_class`

2. `kern/schedule/sched.h` 提供统一调度类接口：
   - `init`：初始化运行队列；
   - `enqueue`：将进程加入运行队列；
   - `dequeue`：将进程从运行队列移除；
   - `pick_next`：选取下一个运行进程；
   - `proc_tick`：处理一次时钟节拍。

3. `kern/process/proc.h` 提供以下进程控制块字段：
   - `list_entry_t run_link;`
   - `struct run_queue *rq;`
   - `int time_slice;`
   - `volatile bool need_resched;`
   - `uint32_t lab6_priority;`

4. `libs/list.h` 提供双向循环链表操作：
   - `list_init`
   - `list_add_before`
   - `list_del_init`
   - `list_next`
   - `list_empty`

5. `kern/schedule/sched.c` 的通用调度流程：
   - `schedule()` 负责进程重新入队、候选进程选择、候选进程出队及上下文切换；
   - 各调度策略通过 `pick_next` 决定进程选择顺序，通过 `proc_tick` 决定是否触发抢占；
   - 当前运行进程在正常运行期间不属于等待 CPU 的运行队列。

6. 调度基准测试中的作业描述：
   - `arrival`：进程到达时间；
   - `service`：进程实际需要的 CPU 服务时间；
   - `burst_hint`：进程预计需要的 CPU 服务时间；
   - `priority`：进程优先级；
   - 上述时间均以逻辑 tick 为单位。

[GUARANTEE]
必须实现以下静态函数与全局调度类实例：

1. `kern/schedule/default_sched.c`：
   - `static void nonpreemptive_proc_tick(struct run_queue *rq, struct proc_struct *proc);`
   - `static uint32_t SJF_burst_hint(const struct run_queue *rq, const struct proc_struct *proc);`
   - `static struct proc_struct *SJF_pick_next(struct run_queue *rq);`
   - `static struct proc_struct *priority_pick_next(struct run_queue *rq);`
   - `static void priority_rr_tick(struct run_queue *rq, struct proc_struct *proc);`
   - `struct sched_class fifo_sched_class;`
   - `struct sched_class sjf_sched_class;`
   - `struct sched_class priority_sched_class;`
   - `struct sched_class priority_rr_sched_class;`

2. `kern/schedule/default_sched.h`：
   - `extern struct sched_class fifo_sched_class;`
   - `extern struct sched_class sjf_sched_class;`
   - `extern struct sched_class priority_sched_class;`
   - `extern struct sched_class priority_rr_sched_class;`

3. `tools/sched_benchmark.c`：
   - 定义作业描述结构体 `struct job_spec`；
   - 定义作业运行状态结构体 `struct job`；
   - 实现 `check_rr()`、`print_average()`、`run_workload()` 和 `sched_benchmark()`；
   - 基准测试直接调用实际内核调度类的各项回调函数。

4. `Makefile` 与 `kern/schedule/sched.c`：
   - 支持 RR、FIFO、SJF、固定优先级和优先级 RR 的编译期切换；
   - 支持独立的调度基准测试启动模式；
   - 在切换调度策略或基准测试模式后，保证相关目标文件能够正确重新编译。

[SPECIFICATION]
## FIFO（First-In First-Out）
Pre-Condition:
- 运行队列已初始化；
- 所有等待 CPU 的普通进程按照入队顺序组织在双向循环链表中。

Post-Condition:
- 复用 `RR_init`、`RR_enqueue` 和 `RR_dequeue`；
- 复用 `RR_pick_next`，每次选择运行队列中最早入队的进程；
- 使用 `nonpreemptive_proc_tick`，时钟节拍不主动触发时间片抢占；
- 当前进程在主动让出 CPU、阻塞或退出时进入下一次调度；
- 定义调度类名称 `.name = "FIFO_scheduler"`；
- 入队、出队和选择下一进程的时间复杂度均为 O(1)。

## SJF（Shortest Job First）
Pre-Condition:
- 运行队列已初始化；
- 在 SJF 模式下，使用 `proc->lab6_priority` 保存调用者提供的预计 CPU 服务时间。

Post-Condition:
- 复用 RR 的初始化、入队和出队接口；
- `SJF_burst_hint()` 在 `proc->lab6_priority != 0` 时返回该字段值，否则返回 `rq->max_time_slice` 作为默认估计值；
- `SJF_pick_next()` 从队首开始遍历整个运行队列，选取预计 CPU 服务时间最短的进程；
- Case 1（空运行队列）：返回 `NULL`；
- Case 2（存在唯一最短作业）：返回该作业对应的进程控制块；
- Case 3（多个作业预计服务时间相同）：优先选择最早入队的作业，保证相同估计值下的稳定顺序；
- 使用 `nonpreemptive_proc_tick`，已经开始运行的进程不会因新的短作业到达而被时钟节拍抢占；
- 定义调度类名称 `.name = "SJF_scheduler"`；
- 选择下一进程的时间复杂度为 O(n)，其中 n 为运行队列中的进程数量。

## Priority Scheduling（非抢占式固定优先级调度）
Pre-Condition:
- 运行队列已初始化；
- `proc->lab6_priority` 表示进程优先级，数值越大表示优先级越高。

Post-Condition:
- 复用 RR 的初始化、入队和出队接口；
- `priority_pick_next()` 遍历运行队列，选择 `lab6_priority` 最大的进程；
- Case 1（空运行队列）：返回 `NULL`；
- Case 2（存在唯一最高优先级进程）：返回该进程；
- Case 3（存在多个最高优先级进程）：按照入队顺序选择最早入队的进程；
- 使用 `nonpreemptive_proc_tick`，当前进程持续运行至主动让出 CPU、阻塞或退出；
- 定义调度类名称 `.name = "priority_scheduler"`；
- 选择下一进程的时间复杂度为 O(n)。

## Priority Round Robin（优先级时间片轮转调度）
Pre-Condition:
- 运行队列已初始化；
- `proc->lab6_priority` 表示进程优先级；
- 当前进程具有合法的时间片状态。

Post-Condition:
- 复用 `RR_init`、`RR_enqueue` 和 `RR_dequeue`；
- 复用 `priority_pick_next`，优先选择最高优先级进程；
- 相同优先级进程按照 FIFO 顺序进行时间片轮转；
- `priority_rr_tick()` 首先调用 `RR_proc_tick()` 消耗当前进程的剩余时间片；
- 随后调用 `priority_pick_next(rq)` 获取等待队列中的最高优先级进程；
- Case 1（没有更高优先级进程且时间片未耗尽）：允许当前进程继续运行；
- Case 2（当前进程时间片耗尽）：由 RR 时间片处理逻辑设置 `proc->need_resched = 1`；
- Case 3（存在优先级严格高于当前进程的等待进程）：设置 `proc->need_resched = 1`，使内核在安全返回路径进行重新调度；
- 被提前抢占的低优先级进程保留尚未耗尽的时间片；
- 定义调度类名称 `.name = "priority_RR_scheduler"`。

## 调度算法切换机制
Pre-Condition:
- 所有调度类均已按 `struct sched_class` 接口完成定义；
- `sched_init()` 能够根据编译期配置选择调度类。

Post-Condition:
- `make qemu` 或 `make LAB6_SCHED=rr qemu` 启动默认 RR 调度器；
- `make LAB6_SCHED=fifo qemu` 启动 FIFO 调度器；
- `make LAB6_SCHED=sjf qemu` 启动 SJF 调度器；
- `make LAB6_SCHED=priority qemu` 启动固定优先级调度器；
- `make LAB6_SCHED=prio-rr qemu` 启动优先级 RR 调度器；
- 输入非法调度算法名称时，Makefile 应明确报告配置错误；
- 在同一构建目录连续切换调度算法时，通过调度配置依赖重新编译对应目标文件；
- 启动时通过 `sched class: %s` 输出实际选择的调度类名称。

## 调度算法基准测试
Pre-Condition:
- 使用单 CPU、离散逻辑 tick 的测试模型；
- 每个作业仅包含一段 CPU 服务时间；
- 测试过程中忽略上下文切换时间；
- 对参与比较的各项调度算法使用相同的作业到达时间和实际服务时间。

Post-Condition:
- 提供以下三组确定性测试负载，每组分别运行 RR、FIFO、SJF、固定优先级和优先级 RR，共执行 15 组调度测试。

Case 1（batch，同时到达）：
- 进程 A：(arrival=0, service=12, burst_hint=12, priority=1)
- 进程 B：(arrival=0, service=2, burst_hint=2, priority=3)
- 进程 C：(arrival=0, service=1, burst_hint=1, priority=2)
- 用于比较多个长短作业同时到达时，各调度算法的执行顺序和平均周转时间。

Case 2（staggered，错峰到达）：
- 进程 A：(arrival=0, service=10, burst_hint=10, priority=1)
- 进程 B：(arrival=1, service=2, burst_hint=2, priority=3)
- 进程 C：(arrival=1, service=1, burst_hint=1, priority=2)
- 用于比较长作业已经开始运行后，短作业到达时各调度算法的响应能力和抢占行为。

Case 3（wrong-hints，预计运行时间失准）：
- 进程 A：(arrival=0, service=2, burst_hint=9, priority=1)
- 进程 B：(arrival=0, service=9, burst_hint=1, priority=3)
- 进程 C：(arrival=0, service=1, burst_hint=0, priority=2)
- 进程 D：(arrival=0, service=1, burst_hint=0, priority=3)
- 用于验证 SJF 对错误运行时间估计的敏感性、默认估计值回退机制以及相同优先级进程的轮转行为。

## 性能指标计算与正确性验证
Pre-Condition:
- 已记录每个作业的到达时间、首次运行时间、实际 CPU 服务时间及完成时间；
- 所有参与测试的作业均已执行完毕。

Post-Condition:
- 周转时间（Turnaround Time）= 完成时间 - 到达时间；
- 等待时间（Waiting Time）= 周转时间 - 实际 CPU 服务时间；
- 响应时间（Response Time）= 首次运行时间 - 到达时间；
- 分别计算每组负载下各调度算法的平均周转时间、平均等待时间和平均响应时间；
- 使用整数运算计算并输出保留两位小数的平均值，避免在内核中引入浮点运算；
- 使用字符 A、B、C、D 表示对应进程每个逻辑 tick 的运行情况，使用字符 `.` 表示 CPU 空闲；
- 使用 `assert` 将实际运行轨迹与根据调度规则推导出的预期轨迹逐 tick 比较；
- 所有作业完成后，应满足 `rq.proc_num == 0` 且 `pick_next(&rq) == NULL`；
- 全部测试通过后输出 `[Scheduling benchmark] PASS`；
- 根据测试结果分析各调度算法在不同负载下的性能差异、适用场景及潜在饥饿问题。
~~~

- **事实来源**：全部调度类定义、函数签名、链表操作、编译选项及测试负载均核对自 `code/labcodes/lab6/lab6_new` 下的 `kern/schedule/default_sched.c`、`kern/schedule/default_sched.h`、`kern/schedule/sched.c`、`kern/schedule/sched.h`、`kern/process/proc.h`、`libs/list.h`、`Makefile` 与 `tools/sched_benchmark.c`。
- **迭代过程**：初版基准测试尝试使用宿主机编译器直接引用内核 PCB 定义，遇到 RISC-V 原子操作汇编约束问题，随后改为在 QEMU 内核启动阶段直接调用调度类接口。连续切换调度策略时，发现旧目标文件可能导致新配置未生效，随后通过 Makefile 的 `objfile` 函数定位实际目标文件，并引入调度配置依赖，解决增量编译时的策略切换问题。
- **验证映射**：在 QEMU 4.1.1 下完成 5 种调度算法与 3 种测试负载组成的全部 15 组确定性测试，45 项性能指标复算一致。实测同时到达负载下，FIFO、RR 与 SJF 的平均周转时间分别为 `13.67`、`10.00` 和 `6.33` tick。错峰到达负载下，RR 与优先级 RR 的平均响应时间分别为 `3.33` 和 `1.33` tick。全部测试通过后输出 `[RR boundaries] PASS` 与 `[Scheduling benchmark] PASS`，各调度策略的常规内核启动均通过 `init check memory pass.` 检查。

---

## Prompt C：功能模块三（Stride Scheduling 调度算法）与 Challenge 2（2411041-李培涛）

### Prompt C-1：Stride Scheduling 调度算法（功能模块三）

~~~text
[PROMPT]
任务：
在 `code/labcodes/lab6/lab6_new/kern/schedule/default_sched_stride.c` 的 `//lab6 function3 YOUR CODE` 标注区实现完整的 Stride Scheduling 调度算法模块，并通过 `stride_sched_class` 接入 uCore 统一调度器框架。

操作要求：
- 直接修改 `code/labcodes/lab6/lab6_new/kern/schedule/default_sched_stride.c`，并将注释标记 `//lab6 function3 YOUR CODE` 替换为 `//lab6 function3 2411041`；
- 保留文件顶部既有 `#include` 指令，严格遵守工程既有 C 代码风格；
- 不修改成员 A 负责的 `kern/process/proc.c`、`kern/trap/trap.c`，不修改成员 B 负责的 `kern/schedule/default_sched.c`，也不修改共享框架文件 `kern/schedule/sched.c` 与头文件 `kern/schedule/sched.h`、`kern/schedule/default_sched.h`。

输出要求：
- 严格依据当前工程的真实结构体定义、斜堆接口和评分测试断言完成实现；
- 完成后在 `code/labcodes/lab6/lab6_new` 验证 `default_sched_stride.c` 零错误零警告编译通过，并在不污染仓库的隔离临时副本上通过 QEMU 4.1.1 完成单元测试、溢出/零优先级边界测试与 `user/priority.c` 端到端验证。

[RELY]
1. `kern/schedule/sched.h` 调度框架定义：
   - `#define MAX_TIME_SLICE 5`
   - `struct sched_class { const char *name; void (*init)(struct run_queue *rq); void (*enqueue)(struct run_queue *rq, struct proc_struct *proc); void (*dequeue)(struct run_queue *rq, struct proc_struct *proc); struct proc_struct *(*pick_next)(struct run_queue *rq); void (*proc_tick)(struct run_queue *rq, struct proc_struct *proc); };`
   - `struct run_queue { list_entry_t run_list; unsigned int proc_num; int max_time_slice; skew_heap_entry_t *lab6_run_pool; };`
2. `kern/schedule/default_sched.h` 对外声明：
   - `extern struct sched_class stride_sched_class;`
3. `kern/process/proc.h` 中与调度相关的进程控制块字段：
   - `volatile bool need_resched;`
   - `struct run_queue *rq;`
   - `list_entry_t run_link;`
   - `int time_slice;`
   - `skew_heap_entry_t lab6_run_pool;`
   - `uint32_t lab6_stride;`
   - `uint32_t lab6_priority;`
   - 节点转进程宏：`le2proc(le, member)`（即 `to_struct((le), struct proc_struct, member)`）
4. `libs/skew_heap.h` 斜堆优先队列接口与比较约定：
   - `typedef int (*compare_f)(void *a, void *b);`
   - `void skew_heap_init(skew_heap_entry_t *a);`
   - `skew_heap_entry_t *skew_heap_insert(skew_heap_entry_t *a, skew_heap_entry_t *b, compare_f comp);`
   - `skew_heap_entry_t *skew_heap_remove(skew_heap_entry_t *a, skew_heap_entry_t *b, compare_f comp);`
   - `skew_heap_merge` 使用 `if (comp(a, b) == -1)` 判定 `a` 小于 `b` 并置于堆顶。
5. `kern/schedule/sched.c` 调用顺序：
   - `schedule()` 先对可运行的 `current` 调用 `enqueue`，再调用 `next = pick_next()`，非空时紧接着调用 `dequeue(next)`；
   - `sched_class_proc_tick(proc)` 对 `proc == idleproc` 直接置 `proc->need_resched = 1`，否则调用 `sched_class->proc_tick(rq, proc)`。
6. `tools/test_lab6.c` 中 `test_lab6_stride_scheduler()` 的真实断言：
   - `strcmp(stride_sched_class.name, "stride_scheduler") == 0` 且 5 个回调指针非空；
   - 对 `memset` 清零后的 `test_rq` 调用 `init(&test_rq)` 后，`proc_num == 0` 且 `lab6_run_pool == NULL`；
   - 依次入队 `pid=101 (priority=1, stride=0)` 和 `pid=102 (priority=2, stride=100)` 后 `proc_num == 2`；
   - `pick_next(&test_rq)` 返回 `pid=101` 且 `mock_proc1.lab6_stride > 0`；
   - `time_slice=1, need_resched=0` 时调用 `proc_tick` 后 `time_slice == 0 && need_resched == 1`；
   - 依次 `dequeue` 两个进程后 `proc_num == 0 && lab6_run_pool == NULL`。

[GUARANTEE]
必须实现以下静态函数与全局调度类实例（位于 `kern/schedule/default_sched_stride.c`）：
- `static int proc_stride_comp_f(void *a, void *b);`
- `static void stride_init(struct run_queue *rq);`
- `static void stride_enqueue(struct run_queue *rq, struct proc_struct *proc);`
- `static void stride_dequeue(struct run_queue *rq, struct proc_struct *proc);`
- `static struct proc_struct *stride_pick_next(struct run_queue *rq);`
- `static void stride_proc_tick(struct run_queue *rq, struct proc_struct *proc);`
- `struct sched_class stride_sched_class;`

允许添加：模块私有宏（如 `USE_SKEW_HEAP`、`BIG_STRIDE`）；不得改动任何公开函数签名或跨文件接口。

[SPECIFICATION]
## 宏与比较语义（BIG_STRIDE 与 proc_stride_comp_f）
Pre-Condition:
- `a`、`b` 分别指向有效 `struct proc_struct` 的 `lab6_run_pool` 成员；队列内任意两进程的真实 stride 差值不超过 `BIG_STRIDE`。
Post-Condition:
- 定义 `BIG_STRIDE` 为 `0x7FFFFFFFU`（32 位有符号整数最大值），保证任意两进程 stride 差值落入 `int32_t` 表示范围；
- 计算 `int32_t c = (int32_t)(p->lab6_stride - q->lab6_stride)`；
- `c > 0` 返回 `1`，`c == 0` 返回 `0`，`c < 0` 返回 `-1`，在 `uint32_t` 发生无符号回绕溢出时仍给出正确的先后序。

## stride_init
Pre-Condition:
- `rq != NULL`。
Post-Condition:
- 初始化 `rq->run_list` 为空链表，`rq->lab6_run_pool = NULL`，`rq->proc_num = 0`，并显式设置 `rq->max_time_slice = MAX_TIME_SLICE`。

## stride_enqueue
Pre-Condition:
- `rq != NULL`、`proc != NULL`，且 `proc->rq == NULL`（使用 `assert` 校验，防止重复入队）。
Post-Condition:
- 通过 `skew_heap_insert(rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f)` 将进程插入斜堆；
- 若 `proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice`，将 `proc->time_slice` 重置为 `rq->max_time_slice`；
- 设置 `proc->rq = rq` 并递增 `rq->proc_num`。

## stride_dequeue
Pre-Condition:
- `rq != NULL`、`proc != NULL`，且 `proc->rq == rq && rq->proc_num > 0`（使用 `assert` 校验）。
Post-Condition:
- 通过 `skew_heap_remove(rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f)` 移除进程节点；
- 调用 `skew_heap_init(&(proc->lab6_run_pool))` 复位节点指针，将 `proc->rq = NULL` 并递减 `rq->proc_num`。

## stride_pick_next
Pre-Condition:
- `rq != NULL`。
Post-Condition:
- Case 1（空队列 `rq->lab6_run_pool == NULL`）：返回 `NULL`；
- Case 2（非空队列）：取出堆顶进程 `p = le2proc(rq->lab6_run_pool, lab6_run_pool)`；
  - 若 `p->lab6_priority == 0`，取步长 `pass = BIG_STRIDE`（防止除零）；
  - 否则取 `pass = BIG_STRIDE / p->lab6_priority`，若 `pass == 0` 则钳制为 `1`；
  - 执行 `p->lab6_stride += pass` 并返回 `p`。

## stride_proc_tick
Pre-Condition:
- `proc != NULL`。
Post-Condition:
- 若 `proc->time_slice > 0`，将其减 1；
- 若更新后 `proc->time_slice <= 0`，置位 `proc->need_resched = 1`。

## stride_sched_class
Post-Condition:
- `.name = "stride_scheduler"`，各成员指针依次绑定 `stride_init`、`stride_enqueue`、`stride_dequeue`、`stride_pick_next`、`stride_proc_tick`。
~~~

- **事实来源**：全部结构体字段、宏、函数签名与断言均核对自 `code/labcodes/lab6/lab6_new` 下的 `kern/schedule/sched.h`、`kern/schedule/default_sched.h`、`kern/schedule/sched.c`、`kern/schedule/default_sched_stride.c`、`kern/process/proc.h`、`libs/skew_heap.h` 与 `tools/test_lab6.c`。
- **待补信息**：三模块合入后的整机 `make grade`（含 RR 与 Stride 双测试及 `priority` 评分）待成员 A（最终统筹）集成验收后补充实测结果与截图。
- **验证映射**：已在 `code/labcodes/lab6/lab6_new` 验证 `default_sched_stride.c` 编译零警告通过，并在隔离临时副本上通过 QEMU 4.1.1 实测 `test_lab6_stride_scheduler()`、`lab6_priority == 0` 防除零、`uint32_t` 溢出回绕、80 轮 `1:2:5` 确定性调度（`10:20:50`）与 `user/priority.c` 端到端运行（`init check memory pass.`）。
