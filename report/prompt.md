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

【待成员 B（2412727-刘蔚霖）完成模块二（`default_sched.c`）及 Challenge 1 后，在此处记录完整提示词与迭代过程。】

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
