# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 6: 进程调度 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-01（`lab6` 骨架导入与分工）；2026-12-02（成员 C 模块三完成与隔离真机验证）；最终集成完成日期【待填写】 |

### 小组分工

本次 Lab 6 按小组轮换约定调整最终统筹职责：**最终集成联调、整机验收与报告汇总交付由 2411046-梁家瑞（成员 A）统筹负责**（Lab 2–4 由成员 C 统筹，Lab 5 由成员 B 统筹，Lab 6 轮换至成员 A）。

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2411046-梁家瑞（成员 A，**本次最终统筹**） | **功能模块一**：调度器框架准备、代码更新与理解（`kern/process/proc.c` 的 `alloc_proc()` Lab 6 更新、`kern/trap/trap.c` 的 `interrupt_handler()` Lab 6 更新、任务三 6 项调度器框架分析与进程调度流程图）；**最终统筹与交付**：三模块接口集成、整机 `make qemu`（RR / Stride `priority` 实测）与 `make grade` 联调验收及截图采集、`report.md`/`prompt.md` 汇总终审与提交 |
| 2412727-刘蔚霖（成员 B） | **功能模块二**：Round Robin 调度算法（`kern/schedule/default_sched.c` 的 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()`、`RR_proc_tick()` 与 `default_sched_class`，以及模块二全部必答分析题与拓展思考）；**扩展练习 Challenge 1**（FIFO / SJF 等其他基本调度算法实现与定量对比分析，可与小组协作） |
| 2411041-李培涛（成员 C） | **前期骨架初始化**：拉取完整 `lab5` 基线并创建 `lab6` 分支、导入 `lab6_new` 骨架、全量迁移本组 Lab 2/3/4/5 已验收代码（`default_pmm.c`、`pmm.c`、`vmm.c`、`kmalloc.c`、`trapentry.S`、`trap.c`、`syscall.c`、`switch.S`、`proc.c`、`sched.c`、`init.c`、`user/divzero.c`、`Makefile`）、起草 `report.md`/`prompt.md` 骨架与模块交接契约；**功能模块三**：Stride Scheduling 调度算法（`kern/schedule/default_sched_stride.c` 的 `proc_stride_comp_f()`、`stride_init()`、`stride_enqueue()`、`stride_dequeue()`、`stride_pick_next()`、`stride_proc_tick()` 与 `stride_sched_class`，回答 Stride 设计分析、提问 1、提问 2 与比例分配证明）；**扩展练习 Challenge 2**（Linux CFS 调度算法调研与设计思路整理，选做不计入成绩） |

**实验报告分工：** 各成员撰写本人负责模块的功能描述、四段式最终提示词（同步追加至 `prompt.md`）、实现迭代过程、对应理论问答及局部验证记录；由本次最终统筹人**成员 A（2411046-梁家瑞）**在三模块合入后补全实验整体逻辑分析、整机测试与验证（含 `make qemu` 与 `make grade` 截图）以及实验总结与收获，并完成最终核验提交。

**模块交接契约（重要）：**
- **文件级隔离**：三位成员的 Lab 6 核心编码区互不重叠：
  - 成员 A：`kern/process/proc.c` 的 `//lab6 function1-1 YOUR CODE update alloc_proc` 与 `kern/trap/trap.c` 的 `//lab6 function1-2 YOUR CODE update interrupt_handler`（均已预置完整 Lab 5 基线代码以便全工程独立编译检查）；
  - 成员 B：`kern/schedule/default_sched.c` 的 `//lab6 function2 YOUR CODE`；
  - 成员 C：`kern/schedule/default_sched_stride.c` 的 `//lab6 function3 2411041`（已完成）；
  - 完成后请按实验手册要求将对应标注区中的 `YOUR CODE` 替换为本人学号。
- **评分注入脚本契约（`tools/test_lab6.c` 与 `tools/inject.py`）**：
  - `default_sched_class.name` 必须为 `"RR_scheduler"`，`stride_sched_class.name` 必须为 `"stride_scheduler"`；
  - `test_lab6_rr_scheduler()` 会先将局部 `test_rq` 整体 `memset` 为 0，再调用 `default_sched_class.init(&test_rq)` 并断言 `test_rq.max_time_slice == MAX_TIME_SLICE`。因此 `RR_init(rq)` 必须显式初始化 `rq->max_time_slice = MAX_TIME_SLICE`（不可仅依赖 `sched_init()` 设置）；同理建议 `stride_init(rq)` 一并初始化 `rq->max_time_slice = MAX_TIME_SLICE`、`rq->lab6_run_pool = NULL` 与 `rq->proc_num = 0`；
  - `kern/schedule/sched.c` 中的 `#include <default_sched.h>` 行与 `sched_init()` 函数结构不可破坏，`tools/inject.py` 依赖该锚点注入 `test_lab6.h` 与测试调用。
- **完整 Lab 5 基线已就绪**：`code/labcodes/lab6/lab6_new/` 已同步迁入 `lab5` 最终验收版全部代码（含成员 A 的 `copy_range`/`dup_mmap`/`copy_mm`/`do_fork`、成员 B 的 `do_wait`/`load_icode`/`do_execve`/`kernel_execve`/`user_main`/`init_main` 及 `kmalloc.c`/`pmm.c` 内存回收修复、成员 C 的 `RESTORE_ALL`/`exception_handler`/`syscall`/`do_exit`/`do_yield`/`do_kill`），且 `user_main()` 在未定义 `TEST` 时默认装载 `priority` 用户程序。待模块一、二、三全部合入即可直接整机运行 `make qemu` 与 `make grade`。

---

## 一、实验目的

1. 理解操作系统的处理器调度管理机制，掌握主动调度与被动抢占调度的触发路径及进程状态转换。
2. 熟悉 uCore 的系统调度器框架（`struct sched_class`、`struct run_queue` 与 `kern/schedule/sched.c`），理解调度通用流程与具体调度策略解耦的设计思想。
3. 基于统一调度框架实现缺省的 Round-Robin（RR）时间片轮转调度算法，分析时间片大小对系统性能的影响。
4. 基于斜堆优先队列实现 Stride Scheduling 调度算法替换缺省调度算法，掌握无符号整数溢出安全比较与按优先级比例分配 CPU 时间的原理。
5. 延续 AI 辅助系统开发实践，按四段式结构规范编写提示词并如实记录迭代排错与验证边界。

---

## 二、实验环境

| 成员 | 环境与工具 | AI 编程工具 | 底层模型 | 备注 |
|------|------------|------------|----------|------|
| 2411046-梁家瑞（成员 A，最终统筹） | Windows 11 + WSL、RISC-V 64 交叉编译工具链、QEMU、Git | Codex | GPT-5 | AI 仅用于阅读代码、检查报告结构和润色 Markdown；负责功能模块一与最终集成统筹 |
| 2412727-刘蔚霖（成员 B） | 【待填写】 | 【待填写】 | 【待填写】 | 负责功能模块二与 Challenge 1 |
| 2411041-李培涛（成员 C） | Windows 11 + WSL、`riscv64-unknown-elf-gcc` (xPack 15.2.0)、`riscv64-unknown-elf-ld` (GNU ld 2.45)、QEMU 4.1.1 | Antigravity | Gemini 4 | 完成 `lab6` 分支与骨架初始化、前序基线迁移、功能模块三实现与隔离真机验证，以及 Challenge 2（选做）设计分析 |

代码目录：`code/labcodes/lab6/lab6_new`，目标架构 RISC-V 64（Sv39 分页）。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

Lab 6 在 Lab 5 打通用户进程创建、系统调用与地址空间管理的基础上，进一步把固定调度逻辑升级为“调度器框架（`sched_class` + `run_queue`）与具体调度算法（RR / Stride）解耦”的模块化架构，沿着“PCB 与时钟节拍接入调度框架（模块一）→ 双向链表实现 RR（模块二）→ 斜堆实现 Stride 并验证优先级比例（模块三）”逐步展开。成员 A 的模块提供共享接入点，成员 B/C 的算法只需实现统一接口即可被框架调用。

### 3.2 功能的逐步实现

1. 先由模块一补齐 PCB 的调度字段与时钟中断 `sched_class_proc_tick` 驱动源，因为 RR 和 Stride 都依赖这些状态与节拍入口。
2. 再实现 RR，验证运行队列和固定时间片轮转。
3. 最后实现 Stride，使用优先级计算步长并验证 CPU 时间比例。
4. 全部模块合入后再进行整机 `make qemu` 与 `make grade`；当前成员 B 的 RR 实现尚未合入，整机验收继续保留待完成状态。

---

## 四、实验内容与实现

### 前置工作：骨架搭建与 Lab 2/3/4/5 基线迁移

**负责人：** 2411041-李培涛（成员 C）

**涉及文件：**
- `code/labcodes/lab6/lab6_new/kern/mm/default_pmm.c`（迁移 Lab 2 First-Fit 分配器，保持非 static `free_area` 与 `default_pmm_manager` 结构定义）
- `code/labcodes/lab6/lab6_new/kern/mm/pmm.c`（迁移 Lab 2 `page_init`、Lab 4 `page_insert`/`page_remove`、Lab 5 成员 A `copy_range` 及成员 B 的 `exit_range` 中间页目录全空检查修复）
- `code/labcodes/lab6/lab6_new/kern/mm/vmm.c`（迁移 Lab 5 成员 A 的 `dup_mmap`）
- `code/labcodes/lab6/lab6_new/kern/mm/kmalloc.c`（同步 Lab 5 成员 B 的 SLOB 活跃字节统计、同页合并与空页归还修复，以及 GCC 15.2 `kva2page((void *)kva)` 适配）
- `code/labcodes/lab6/lab6_new/kern/init/init.c`（补充 `#include <sched.h>`，消除 GCC 15.2 对 `sched_init()` 隐式声明的编译错误）
- `code/labcodes/lab6/lab6_new/kern/trap/trapentry.S`（迁移 Lab 3 `__alltraps` 尾部与 Lab 5 双向返回版 `RESTORE_ALL`）
- `code/labcodes/lab6/lab6_new/kern/trap/trap.c`（迁移 Lab 5 成员 C 的 `exception_handler`，并在 `//lab6 function1-2 YOUR CODE update interrupt_handler` 预置 Lab 3/5 `interrupt_handler` 基线待成员 A 更新）
- `code/labcodes/lab6/lab6_new/kern/syscall/syscall.c`（迁移 Lab 5 成员 C 的 9 个 `sys_*` 与 `syscall()`，保留 Lab 6 新增的 `sys_gettime` 与 `sys_lab6_set_priority` 及其 11 项 `syscalls[]` 分发表）
- `code/labcodes/lab6/lab6_new/kern/process/switch.S`（迁移 Lab 4 `switch_to`）
- `code/labcodes/lab6/lab6_new/kern/schedule/sched.c`（按 Lab 6 调度框架实现解耦版 `schedule()`，依次调用 `sched_class_enqueue`、`sched_class_pick_next`、`sched_class_dequeue` 与 `proc_run`）
- `code/labcodes/lab6/lab6_new/kern/process/proc.c`（全量迁入 Lab 4/5 已验收代码：`copy_thread`/`proc_run`/`cpu_idle`/`proc_init`/`kernel_thread`/`copy_mm`/`do_fork`/`proc_mem_check`/`do_wait`/`load_icode`/`do_execve`/`kernel_execve`/`user_main`（默认装载 `priority`）/`init_main`/`do_exit`/`do_yield`/`do_kill`，保留 Lab 6 `lab6_set_priority`；`alloc_proc` 留待成员 A 按 Lab 6 模块一更新）
- `code/labcodes/lab6/lab6_new/user/divzero.c`（同步 Lab 5 显式 `divw` 修复）
- `code/labcodes/lab6/lab6_new/Makefile`（第 172 行 `--format=default` 调整为 `--format=elf64-littleriscv`，适配 multilib GNU ld 2.45）

**初始化编译单元检查（2026-12-01）：**
- 在 WSL 下使用 `riscv64-unknown-elf-gcc` 15.2.0 执行 `make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`，全部内核与用户态 `.c`/`.S` 编译单元均成功编译；
- 最终链接仅报告 1 处预期未定义符号：`default_sched_class`（待成员 B 模块二在 `kern/schedule/default_sched.c` 中实现）。

---

### 功能模块一：调度器框架准备、代码更新与理解

**负责人：** 2411046-梁家瑞（成员 A，本次最终统筹）

#### 模块功能描述

**需要实现/修改的函数：**

```c
static struct proc_struct *alloc_proc(void);      // kern/process/proc.c (//lab6 function1-1)
static void interrupt_handler(struct trapframe *tf); // kern/trap/trap.c (//lab6 function1-2)
```

**功能说明：**
1. **任务一（更新 `alloc_proc()`）**：在保留前序实验字段初始化（含 Lab 5 的 `exit_code`/`wait_state`/`cptr`/`yptr`/`optr`）的基础上，初始化 Lab 6 新增的调度字段 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride` 与 `lab6_priority`，确保新建进程进入调度框架前具备确定初始状态且不提前入队。
2. **任务二（更新 `interrupt_handler()`）**：保留其他中断分支，在 `IRQ_S_TIMER` 分支续设下一次时钟事件、递增 `ticks`，并在 `current != NULL` 时调用 `sched_class_proc_tick(current)`，把时钟节拍统一交由当前调度类处理。
3. **任务三（理解调度器框架的实现）**：完成以下 6 项分析：
   - 调度类结构体 `struct sched_class` 分析；
   - 运行队列结构体 `struct run_queue` 差异及同时支持链表与斜堆的原因分析；
   - `sched_init()`、`wakeup_proc()`、`schedule()` 在 Lab 6 中的解耦变化分析；
   - 从内核启动到调度器初始化完成的完整流程与 `default_sched_class` 绑定分析；
   - 完整进程调度流程图（时钟中断 -> `proc_tick` -> `schedule()` -> 各调度类接口）与 `need_resched` 作用；
   - 调度算法切换机制分析。

#### 最终提示词

完整四段式提示词见 [`prompt.md`](./prompt.md) 的“Prompt A：调度器框架准备、代码更新与理解”章节；AI 使用范围仅为阅读代码、检查报告结构和润色 Markdown。

#### 实现迭代过程

成员 A 完成 `alloc_proc` 和 `interrupt_handler` 后，执行静态差异检查并核对 `IRQ_S_TIMER -> sched_class_proc_tick -> proc_tick -> need_resched -> schedule` 调用链。若完整链接因 `default_sched_class` 未定义停止，原因是成员 B 的 RR 文件尚未合入，不属于成员 A 模块错误。

#### 任务三：调度器框架理解分析

六项分析和调度流程图已写入本报告，并单独整理在 [`lab6-A.md`](./lab6-A.md)。核心结论是：`sched_class` 提供五个统一接口，`run_queue` 同时容纳 RR 链表和 Stride 斜堆，`schedule` 只调用接口而不依赖算法内部结构，`need_resched` 将抢占请求延迟到安全返回路径处理。

---

### 功能模块二：Round Robin 调度算法

**负责人：** 2412727-刘蔚霖（成员 B）

#### 模块功能描述

实现位于 `kern/process/proc.c`。Lab4 已能调度内核线程。Lab5 在这个基础上，让同一个进程装入用户程序，并从 ELF 入口开始以 U 态执行。以默认的 `hello` 为例，PID 1 的 `initproc` 创建 PID 2，随后等待它退出。PID 2 先以内核线程运行 `user_main`，装入 ELF 后仍使用原来的 PID 和内核栈。

```c
static void RR_init(struct run_queue *rq);                         // kern/schedule/default_sched.c
static void RR_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void RR_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *RR_pick_next(struct run_queue *rq);
static void RR_proc_tick(struct run_queue *rq, struct proc_struct *proc);
struct sched_class default_sched_class;                            // .name = "RR_scheduler"
```

**功能说明：**
基于双向循环链表 `rq->run_list` 实现时间片轮转（Round-Robin）调度策略并通过 `default_sched_class` 接入调度器框架，正确维护 `run_link`、`rq`、`proc_num`、`max_time_slice`、`time_slice` 与 `need_resched` 不变量，妥善处理空队列、重复入队断言、时间片重置及 `idleproc` 边界情况。

原始任务的整理、四段式说明和三次实现与验证记录见 [Prompt B](./prompt.md#member-b-prompt)。

#### 实现迭代过程

1. 对照 `proc.h`、`vmm.c`、`trapentry.S` 和系统调用 ABI 实现模块二。选择直接构造用户 `trapframe` 的路径，令 `sp = USTACKTOP`、`epc = e_entry`、`SPP = 0`。在 QEMU 4.1.1 中拿到 `hello pass.` 和 `init check memory pass.`。
2. 首轮整机评分为 `116/130`。`forktest` 输出通过后，`init_main` 的空闲页断言失败，定位到 SLOB 已空的页仍留在自身空闲链表中。单独检查 `testbss` 日志也发现空闲页断言失败，定位到 `exit_range` 只检查当前 VMA 覆盖的索引，可能提前释放仍含其他叶页表的中间目录。修复 `kern/mm/kmalloc.c` 的整页归还和活跃块计数，以及 `kern/mm/pmm.c` 的整目录判空。
3. `divzero` 的 C 表达式 `1 / zero` 在 GCC 13 优化后输出 0。将用户测试改为显式执行 RV64 `divw` 并断言结果为 -1，保留原评分规则。重新跑整机评分达到 `130/130`；独立复测 `testbss` 和 `forktest` 均通过退出后的内存检查。

#### 模块二必答问题与拓展思考

【待成员 B（2412727-刘蔚霖）完成后补充：
1. 比较一个在 Lab 5 与 Lab 6 中均存在但实现不同的函数（如 `kern/schedule/sched.c` 的 `schedule()`/`wakeup_proc()`），说明改动原因与不修改可能引发的问题；
2. 说明 RR 调度模块各项接口实现、关键链表操作与边界处理；
3. 展示 `make grade` 输出与 QEMU 中观察到的 RR 调度现象；
4. 分析 RR 调度算法的优缺点及时间片大小对系统性能的影响；
5. 拓展思考：如何修改提示词以支持优先级 RR 调度；当前实现是否支持多核调度以及需要增加哪些提示词要求。】

---

### 功能模块三：Stride Scheduling 调度算法

**负责人：** 2411041-李培涛（成员 C）

#### 模块功能描述

**需要实现/修改的函数与结构体：**

```c
static int proc_stride_comp_f(void *a, void *b);                       // kern/schedule/default_sched_stride.c
static void stride_init(struct run_queue *rq);
static void stride_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void stride_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *stride_pick_next(struct run_queue *rq);
static void stride_proc_tick(struct run_queue *rq, struct proc_struct *proc);
struct sched_class stride_sched_class;                                 // .name = "stride_scheduler"
```

**功能说明：**
本模块在 `code/labcodes/lab6/lab6_new/kern/schedule/default_sched_stride.c`（标注区 `//lab6 function3 2411041`）中基于 `libs/skew_heap.h` 提供的斜堆优先队列实现 Stride Scheduling 调度策略，并通过 `stride_sched_class` 接入 `kern/schedule/sched.c` 统一调度框架：
1. **溢出安全比较（`proc_stride_comp_f`）**：通过 `le2proc(a, lab6_run_pool)` 与 `le2proc(b, lab6_run_pool)` 取回两个进程控制块，在 `uint32_t` 模 $2^{32}$ 减法后强转为有符号 `int32_t` 差值 `c = (int32_t)(p->lab6_stride - q->lab6_stride)`，按 `c > 0` / `c == 0` / `c < 0` 分别返回 `1` / `0` / `-1`，严格契合 `skew_heap_merge()` 对 `comp(a, b) == -1` 的约定。
2. **运行队列初始化（`stride_init`）**：初始化 `rq->run_list`，将 `rq->lab6_run_pool = NULL`、`rq->proc_num = 0`，并显式设置 `rq->max_time_slice = MAX_TIME_SLICE`，保证独立单元测试对零初始化 `run_queue` 调用 `init` 后时间片上限有效。
3. **入队与出队（`stride_enqueue` / `stride_dequeue`）**：`stride_enqueue` 断言 `proc->rq == NULL` 防止重复入队，调用 `skew_heap_insert()` 将 `proc->lab6_run_pool` 插入最小斜堆，在 `proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice` 时重置为 `rq->max_time_slice`，并同步设置 `proc->rq = rq` 与 `rq->proc_num++`；`stride_dequeue` 断言 `proc->rq == rq && rq->proc_num > 0`，调用 `skew_heap_remove()` 移出节点后复位 `skew_heap_init(&(proc->lab6_run_pool))`、清空 `proc->rq = NULL` 并 `rq->proc_num--`。
4. **选优与步进更新（`stride_pick_next`）**：队列空（`rq->lab6_run_pool == NULL`）时返回 `NULL`；否则直接以 $O(1)$ 取堆顶 `le2proc(rq->lab6_run_pool, lab6_run_pool)` 为当前最小 stride 进程，并计算步长 `pass`：当 `p->lab6_priority == 0` 时取 `BIG_STRIDE`（防除零），否则取 `BIG_STRIDE / p->lab6_priority`（若超大优先级导致整除为 0 则钳制为 `1`，避免步长为 0 引发饥饿），最后累加 `p->lab6_stride += pass`。由于 `skew_heap_remove()` 仅合并被删节点的左右子树而不比较被删节点本身，先更新堆顶 stride 再由 `schedule()` 出队不会破坏堆序。
5. **时钟节拍处理（`stride_proc_tick`）**：递减正时间片并在 `proc->time_slice <= 0` 时置位 `proc->need_resched = 1`，通知内核在返回路径触发重调度。

#### 最终提示词

完整四段式提示词见 [`prompt.md`](./prompt.md) 的“Prompt C-1：Stride Scheduling 调度算法（功能模块三）”章节。

#### 实现迭代过程

本模块经历了 2 次设计、实现与验证迭代：

##### 第一次迭代（源码实现与仓库编译核验）

1. **依据工程真实接口落地实现**：核对 `kern/schedule/sched.h`、`kern/schedule/default_sched.h`、`kern/process/proc.h`、`libs/skew_heap.h` 与 `tools/test_lab6.c`，在 `default_sched_stride.c` 标注区（已将 `YOUR CODE` 替换为学号 `2411041`）完成全部 6 个函数与 `stride_sched_class`（`.name = "stride_scheduler"`）。同时通过 `#define USE_SKEW_HEAP 1` 保留斜堆主路径与链表回退路径，便于对照分析复杂度差异。
2. **关键边界提前预防**：
   - `tools/test_lab6.c` 的 `test_lab6_stride_scheduler()` 对局部 `test_rq` 执行 `memset(&test_rq, 0, sizeof(test_rq))` 后直接调用 `stride_sched_class.init(&test_rq)`，因此在 `stride_init()` 中显式赋值 `rq->max_time_slice = MAX_TIME_SLICE`，避免后续 `stride_enqueue()` 将进程时间片设为 0；
   - `stride_dequeue()` 移除节点后立即执行 `skew_heap_init(&(proc->lab6_run_pool))` 与 `proc->rq = NULL`，消除悬空父子指针并确保同一进程再次入队时满足 `assert(proc->rq == NULL)`；
   - `stride_pick_next()` 对 `lab6_priority == 0` 采用 `pass = BIG_STRIDE`，避免新创建尚未调用 `lab6_set_priority()` 的进程触发除零异常。
3. **仓库编译结果**：在 `code/labcodes/lab6/lab6_new` 执行 `make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`，`kern/schedule/default_sched_stride.c` 一次编译通过且无任何警告；因不越界修改成员 B 的 `default_sched.c`，链接阶段仅报告预期的 `undefined reference to 'default_sched_class'`。

##### 第二次迭代（隔离临时副本 QEMU 4.1.1 真机验证）

为在不修改成员 A/B 负责文件的前提下真机验证 Stride 调度器，在仓库外的临时副本上接入最小临时桩（仅用于本次隔离测试，不提交至仓库：临时将 `sched_init()` 切向 `stride_sched_class`、临时在 `alloc_proc()` 初始化 Lab 6 调度字段、在 `interrupt_handler()` 接入 `sched_class_proc_tick(current)`），使用 WSL + `riscv64-unknown-elf-gcc 15.2.0` + QEMU 4.1.1 执行以下实测并全部通过：

1. **课程评分同款单元测试（对应 `tools/test_lab6.c` 的 `test_lab6_stride_scheduler()`）**：
   - 校验 `stride_sched_class` 名称 `"stride_scheduler"` 与 5 个函数指针非空；
   - 校验空队列 `pick_next` 返回 `NULL`、双进程入队与最小 stride 选择（`pid 101` 优先于 `pid 102` 且 `lab6_stride > 0`）、`proc_tick` 时间片耗尽置位 `need_resched`、依次出队后 `proc_num == 0 && lab6_run_pool == NULL`；
   - 实测输出：`[Test Stride Scheduler] PASS`。
2. **专项边界与溢出回归测试**：
   - **`lab6_priority == 0` 防除零**：入队 `priority = 0` 进程并调用 `pick_next`，无异常且 `lab6_stride` 精确增加 `0x7FFFFFFF`，输出 `[Test Stride priority==0 guard] PASS`；
   - **`uint32_t` 回绕溢出比较**：构造 `wa.lab6_stride = 0xFFFFFFF0U` 与 `wb.lab6_stride = 0x00000010U`（二者模距离为 $-32$），实测首轮选中 `wa`；`wa` 步进回绕超越 `wb` 后重新入队，次轮准确选中 `wb`，输出 `[Test Stride uint32 wrap-around] PASS`；
   - **确定性 80 轮比例调度模拟**：构造优先级 `1:2:5` 的三个进程连续调度 80 次，实测选中次数严格为 `10:20:50`（精确 $1:2:5$），输出 `[Test Stride proportional simulation] PASS`。
3. **端到端 `user/priority.c` 真机运行（QEMU 4.1.1）**：
   - 关键串口实测输出：
     ```text
     sched class: stride_scheduler
     ++ setup timer interrupts
     kernel_execve: pid = 2, name = "priority".
     set priority to 6
     main: fork ok,now need to wait pids.
     set priority to 5
     set priority to 4
     set priority to 3
     set priority to 2
     set priority to 1
     child pid 7, acc 1556000, time 2010
     child pid 6, acc 1304000, time 2010
     child pid 5, acc 1036000, time 2010
     child pid 4, acc 780000, time 2010
     child pid 3, acc 516000, time 2010
     main: wait pids over
     sched result: 1 2 2 3 3
     all user-mode processes have quit.
     init check memory pass.
     ```
   - **定量现象分析**：相邻优先级子进程的累计计算量差值高度均匀（`780k - 516k = 264k`、`1036k - 780k = 256k`、`1304k - 1036k = 268k`、`1556k - 1304k = 252k`，均约 `260k`/档），整体呈现精确的 `2 : 3 : 4 : 5 : 6`（约 `520k : 780k : 1040k : 1300k : 1560k`），与实验手册示例 `sched result: 1 1 2 2 3` 规律一致。产生 `+1` 常数偏移的原因在于：`priority.c` 的 5 个子进程在 `fork` 后初始 `lab6_stride = 0`、`lab6_priority = 0`，各自首次运行调用 `lab6_setpriority(i + 1)` 前均消耗了 1 个完整的初始时间片（约 `260k` 次循环）并统一推进到 `BIG_STRIDE`，随后才在有限的 `MAX_TIME = 2000ms`（200 ticks）窗口内按 `1:2:3:4:5` 分配剩余时间片，从而得到 `(1+1):(2+1):(3+1):(4+1):(5+1)`；随运行时间增长，该初始常数项占比趋近于 0，收敛到严格 `1:2:3:4:5`。

**最终结果：**
- ✅ 模块三全部 6 个函数及 `stride_sched_class` 实现完成，`default_sched_stride.c` 零警告编译通过
- ✅ 隔离真机 QEMU 4.1.1 下通过课程同款单元测试、溢出/零优先级边界测试、确定性比例测试与端到端 `user/priority.c` 实测（含 `init check memory pass.`）
- ⏳ 整机 `make grade`（RR + Stride 双调度器评分）需待成员 A（模块一）与成员 B（模块二）合入后，由最终统筹人成员 A 执行整机验收并采集截图

#### 模块三必答问题与理论推导

1. **提示词设计回顾与 AI 生成结果核验**：
   - 在 [`prompt.md`](./prompt.md) 的 `Prompt C-1` 中，`[RELY]` 逐项锁定了 `struct sched_class`、`struct run_queue`、`struct proc_struct`、`MAX_TIME_SLICE`、`libs/skew_heap.h` 的比较函数返回值约定（`comp(a, b) == -1`）以及 `tools/test_lab6.c` 断言契约；`[GUARANTEE]` 明确交付 6 个 `static` 函数与 `stride_sched_class` 且禁止改动其他模块文件；`[SPECIFICATION]` 逐函数规定了斜堆维护、32 位无符号回绕差值比较、`priority == 0` 防除零、空队列返回 `NULL`、`max_time_slice` 初始化与 `time_slice` 耗尽置位 `need_resched`。
   - 核验结果：生成的 `default_sched_stride.c` 完整覆盖上述全部约束，在 QEMU 4.1.1 隔离实测中一次通过全部单元测试与 `user/priority.c` 端到端运行，未出现编译或运行时 bug。

2. **提问 1：证明对每次 Stride 调度步骤均有 $\text{STRIDE\_MAX} - \text{STRIDE\_MIN} \le \text{PASS\_MAX}$**
   - **证明（数学归纳法）**：
     - 令 $\text{PASS\_MAX} = \max_{i} \text{pass}_i$ 表示当前就绪队列中所有可运行进程的最大步长。
     - **初始情形**：所有新建进程初始 `lab6_stride = 0`，此时 $\text{STRIDE\_MAX} - \text{STRIDE\_MIN} = 0 \le \text{PASS\_MAX}$，结论成立。
     - **归纳假设**：假设第 $k$ 次调度前，队列中所有进程的 stride 满足 $\text{STRIDE\_MAX}_k - \text{STRIDE\_MIN}_k \le \text{PASS\_MAX}$。
     - **归纳递推**：第 $k$ 次调度时，Stride 算法必然选取当前 stride 最小的进程 $p^*$（其步进值 $s(p^*) = \text{STRIDE\_MIN}_k$），并将其更新为 $s'(p^*) = \text{STRIDE\_MIN}_k + \text{pass}(p^*)$，其余进程 stride 不变。因此调度后的新极值满足：
       - 新最小值 $\text{STRIDE\_MIN}_{k+1} \ge \text{STRIDE\_MIN}_k$（因为 $\text{pass}(p^*) > 0$ 且其余进程原本均 $\ge \text{STRIDE\_MIN}_k$）；
       - 新最大值 $\text{STRIDE\_MAX}_{k+1} = \max\left(\text{STRIDE\_MAX}_k,\; \text{STRIDE\_MIN}_k + \text{pass}(p^*)\right)$。
     - 于是新的极差为：
       $$\text{STRIDE\_MAX}_{k+1} - \text{STRIDE\_MIN}_{k+1} \le \max\left(\text{STRIDE\_MAX}_k - \text{STRIDE\_MIN}_k,\; \text{pass}(p^*)\right) \le \text{PASS\_MAX}$$
     - 由数学归纳法可知，在任意调度步骤后 $\text{STRIDE\_MAX} - \text{STRIDE\_MIN} \le \text{PASS\_MAX}$ 恒成立。

3. **提问 2：32 位无符号 `lab6_stride` 下 `BIG_STRIDE` 的取值范围与依据**
   - uCore 中 `lab6_stride` 类型为 32 位无符号整数 `uint32_t`，比较函数计算 `(int32_t)(a - b)` 来判断 $a$ 与 $b$ 的真实先后关系。
   - 32 位补码有符号整数 `int32_t` 的表示范围为 $[-2^{31},\; 2^{31}-1] = [-2147483648,\; 2147483647]$。要保证队列中任意两个进程的真实差值 $d = s_a - s_b$（满足 $|d| \le \text{STRIDE\_MAX} - \text{STRIDE\_MIN} \le \text{PASS\_MAX}$）在无符号模 $2^{32}$ 减法后转换为 `int32_t` 仍保持准确符号且不发生跨半区反转，必须满足：
     $$\text{PASS\_MAX} \le 2^{31} - 1 = \text{0x7FFFFFFF}$$
   - 又因为 $\text{pass}_i = \lfloor \text{BIG\_STRIDE} / P_i \rfloor$，当允许的最小有效优先级为 $P_{\min} = 1$ 时，$\text{PASS\_MAX} \le \text{BIG\_STRIDE}$。因此安全取值为：
     $$1 \le \text{BIG\_STRIDE} \le 2^{31} - 1 \quad (\text{即最大安全值为 } \texttt{0x7FFFFFFF})$$
   - 在安全范围内取最大常数 `0x7FFFFFFF` 可以最大程度减小整除 `BIG_STRIDE / priority` 带来的截断误差，使不同优先级之间的步长比例更精确。

4. **简要证明：经过足够多时间片后，各进程获得的时间片数目与其优先级成正比**
   - 设系统中存在一组持续可运行的进程，进程 $i$ 的优先级为 $P_i \ge 1$，步长为 $\text{pass}_i = \frac{\text{BIG\_STRIDE}}{P_i}$（忽略 $\text{BIG\_STRIDE} = 2^{31}-1$ 下的微小取整误差），初始 stride 为 $S_{i,0}$。
   - 假设经过足够长的调度时间后，进程 $i$ 与进程 $j$ 分别获得了 $n_i$ 和 $n_j$ 个时间片（每次被选中使用相同时间片长度 $T = \text{max\_time\_slice}$），则二者当前的真实累计 stride 分别为：
     $$S_i = S_{i,0} + n_i \cdot \frac{\text{BIG\_STRIDE}}{P_i}, \qquad S_j = S_{j,0} + n_j \cdot \frac{\text{BIG\_STRIDE}}{P_j}$$
   - 由提问 1 已证不变量，任意时刻队列中任意两个进程的 stride 之差有上界 $|S_i - S_j| \le \text{PASS\_MAX} \le \text{BIG\_STRIDE}$。代入上式并两边同除以 $\text{BIG\_STRIDE}$ 得：
     $$\left|\frac{n_i}{P_i} - \frac{n_j}{P_j}\right| \le \frac{\text{PASS\_MAX} + |S_{i,0} - S_{j,0}|}{\text{BIG\_STRIDE}} = C$$
     其中 $C$ 是与总调度次数无关的常数（当初始 stride 相同时 $C \le 1$）。
   - 两边同除以 $n_j / P_i$：
     $$\left|\frac{n_i}{n_j} - \frac{P_i}{P_j}\right| \le \frac{C \cdot P_i}{n_j}$$
   - 当运行时间足够长（$n_j \to \infty$）时，误差项 $\frac{C \cdot P_i}{n_j} \to 0$，因此有：
     $$\lim_{n_j \to \infty} \frac{n_i}{n_j} = \frac{P_i}{P_j}$$
   - 这表明经过足够多时间片后，任意两个进程分配到的时间片数目（及 CPU 时间）与其优先级严格成正比。

---

### 扩展练习 Challenge 1：实现其他基本调度算法

**负责人：** 2412727-刘蔚霖（成员 B，可与小组协作）

【待补充：在 uCore 调度框架下实现 FIFO、SJF 等基本调度算法，设计测试用例定量分析周转时间、等待时间、响应时间等指标差异，并总结适用场景。】

---

### 扩展练习 Challenge 2：Linux 的 CFS 调度算法（选做，不计入成绩）

**负责人：** 2411041-李培涛（成员 C，选做）

> 说明：本节为 Linux CFS（Completely Fair Scheduler）调度机制的原理调研与在 uCore `sched_class` 框架下的移植设计分析，未改写当前提交的默认内核代码。

1. **核心机制与与 Stride 的本质联系**：
   - **虚拟运行时间（`vruntime`）**：CFS 为每个任务维护按权重缩放的累计虚拟运行时间：
     $$\Delta \text{vruntime}_i = \Delta t_{\text{actual}} \times \frac{\text{NICE\_0\_LOAD}}{w_i}$$
     其中 $w_i$ 由静态 `nice` 值（$-20 \dots +19$）经 `prio_to_weight[]` 查表映射，相邻 nice 档位权重比约 $1.25$（对应约 $10\%$ CPU 份额差异）。
   - **与 Stride 的对应关系**：若令 $\text{NICE\_0\_LOAD} \leftrightarrow \text{BIG\_STRIDE}$、权重 $w_i \leftrightarrow \text{lab6\_priority}$、每次运行一个固定时间片 $\Delta t = 1$，则 Stride 每次累加 `BIG_STRIDE / priority` 正是 CFS 在固定离散时间片下的特例；区别在于 CFS 按**实际消耗时间**连续累计 `vruntime`，而非仅在选中时一次性预加固定步长，从而更公平地处理主动阻塞（I/O 密集型）任务。
2. **关键工程机制**：
   - **红黑树 + 最左缓存（`rb_root_cached`）**：按 `vruntime` 有序维护可运行任务，插入/删除为 $O(\log N)$，通过 `rb_leftmost` 指针以 $O(1)$ 读取最小 `vruntime` 任务（与 uCore 中用斜堆根实现 $O(1)$ `pick_next` 思路一致，但红黑树最坏复杂度严格 $O(\log N)$ 而斜堆为均摊 $O(\log N)$）。
   - **动态时间片（`sched_latency` 与 `min_granularity`）**：CFS 不使用固定 `MAX_TIME_SLICE`，而是根据活跃任务数 $N$ 和总权重动态计算本次理想运行切片 $\text{slice}_i = \text{period} \times \frac{w_i}{\sum w_j}$，同时以 `min_granularity` 约束下限防止上下文切换抖动。
   - **新任务与唤醒任务防饥饿（`min_vruntime`）**：队列维护单调不减的 `min_vruntime`；新创建或长时间睡眠后唤醒的任务将其 `vruntime` 对齐到 `min_vruntime`（允许有限唤醒补偿 `thresh`），防止刚唤醒进程因历史 `vruntime` 过小而长期独占 CPU。
3. **接入 uCore `sched_class` 的最小扩展设计**：
   - 在 `struct proc_struct` 中增加 `uint64_t vruntime`、`uint32_t weight` 与红黑树节点（或复用 `skew_heap_entry_t` 作为最小堆原型），在 `struct run_queue` 中维护 `uint64_t min_vruntime` 与 `uint64_t total_weight`；
   - 实现 `cfs_init`、`cfs_enqueue`（累加 `total_weight`、校准新入队 `vruntime` 并入堆/树）、`cfs_dequeue`（扣减 `total_weight`、更新 `min_vruntime`）、`cfs_pick_next`（取最小 `vruntime` 任务，不预先叠加整片步长）、`cfs_proc_tick`（每 tick 实增 `vruntime += NICE_0_LOAD / weight`，比较当前任务与队首差值是否超过动态切片并置位 `need_resched`）；
   - 最后在 `sched_init()` 中将 `sched_class` 指向 `cfs_sched_class` 即可复用全部框架逻辑。

---

## 五、测试与验证

### 5.1 阶段验证状态（2026-12-02 成员 C 模块三完成）

- **已验证**：
  1. `code/labcodes/lab6/lab6_new` 全部内核与用户态编译单元（含 `kern/schedule/default_sched_stride.c`）在 WSL + `riscv64-unknown-elf-gcc 15.2.0` 下执行 `make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"` 编译通过，无新增警告；链接阶段仅余待成员 B 实现的 `default_sched_class` 1 处预期符号。
  2. 在不污染仓库的临时副本中接入最小临时桩后，于 RISC-V 64 QEMU 4.1.1 上完成成员 C 模块三的隔离真机验证：通过 `tools/test_lab6.c` 同款 `test_lab6_stride_scheduler()` 断言、`lab6_priority == 0` 防除零测试、`uint32_t` 溢出回绕比较测试、80 轮确定性 `1:2:5` 比例模拟（实测 `10:20:50`），以及 `user/priority.c` 端到端运行（`acc` 为 `516000 / 780000 / 1036000 / 1304000 / 1556000`，`sched result: 1 2 2 3 3`，通过 `all user-mode processes have quit.` 与 `init check memory pass.`）。
- **未验证（待成员 A 模块一与成员 B 模块二合入后由最终统筹人成员 A 执行）**：
  - RR 调度器下的 `make qemu` 调度行为验证；
  - 集成真实模块一/二/三后的整机 `make qemu` 与 `make grade` 完整评分（RR 单元测试 + Stride 单元测试 + `priority` 端到端测试 + 基础启动检查，满分 60 分）及截图采集。

### 5.2 整机测试截图

当前成员 A 的模块一已完成；成员 B 的 RR 模块仍未合入，因此以下整机测试暂不宣称通过。待成员 B 完成并合入后，由成员 A 统一运行 `make qemu`、`make grade`，补充 RR、Stride、`priority` 和基础启动测试结果。

【待最终统筹人成员 A（2411046-梁家瑞）在整机验收通过后，将实测截图存入 `report/images/` 并在此处以相对路径 `./images/...` 引用。】

---

## 六、实验总结与收获

### 对操作系统的理解

【待最终统筹人成员 A（2411046-梁家瑞）汇总三位成员观点，完成：
1. 本实验重要知识点与 OS 原理知识点的含义、关系与差异；
2. OS 原理中重要但本实验未对应的知识点（如多核负载均衡 SMP、实时调度、多级反馈队列 MLFQ、进程亲和性与优先级反转处理等）。】

### AI 协作开发的经验

【待三位成员在完成各自模块后共同汇总补充。】
