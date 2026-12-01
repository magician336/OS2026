# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 6: 进程调度 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-01（`lab6` 分支创建、骨架导入、基线迁移与分工确认）；最终集成完成日期【待填写】 |

### 小组分工

本次 Lab 6 按小组轮换约定调整最终统筹职责：**最终集成联调、整机验收与报告汇总交付由 2411046-梁家瑞（成员 A）统筹负责**（Lab 2–4 由成员 C 统筹，Lab 5 由成员 B 统筹，Lab 6 轮换至成员 A）。

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2411046-梁家瑞（成员 A，**本次最终统筹**） | **功能模块一**：调度器框架准备、代码更新与理解（`kern/process/proc.c` 的 `alloc_proc()` Lab 6 更新、`kern/trap/trap.c` 的 `interrupt_handler()` Lab 6 更新、任务三 6 项调度器框架分析与进程调度流程图）；**最终统筹与交付**：待 Lab 5 模块二合入后复核 `proc.c` 依赖函数、三模块接口集成、整机 `make qemu`（RR / Stride `priority` 实测）与 `make grade` 联调验收及截图采集、`report.md`/`prompt.md` 汇总终审与提交 |
| 2412727-刘蔚霖（成员 B） | **功能模块二**：Round Robin 调度算法（`kern/schedule/default_sched.c` 的 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()`、`RR_proc_tick()` 与 `default_sched_class`，以及模块二全部必答分析题与拓展思考）；**Lab 5 依赖同步**：完成 Lab 5 模块二后，将 `do_wait()`/`load_icode()`/`do_execve()`/`kernel_execve()`/`user_main()` 及 `kernel_thread()`/`init_main()` 更新同步迁入 `code/labcodes/lab6/lab6_new/kern/process/proc.c`；**扩展练习 Challenge 1**（FIFO / SJF 等其他基本调度算法实现与定量对比分析，可与小组协作） |
| 2411041-李培涛（成员 C） | **前期骨架初始化**：创建 `lab6` 分支、导入 `lab6_new` 骨架、迁移本组 Lab 2/3/4 与 Lab 5 已合入基线代码（`default_pmm.c`、`pmm.c`、`vmm.c`、`kmalloc.c`、`trapentry.S`、`trap.c`、`syscall.c`、`switch.S`、`proc.c`、`sched.c`、`init.c`、`Makefile`）、起草 `report.md`/`prompt.md` 骨架与模块交接契约；**功能模块三**：Stride Scheduling 调度算法（`kern/schedule/default_sched_stride.c` 的 `proc_stride_comp_f()`、`stride_init()`、`stride_enqueue()`、`stride_dequeue()`、`stride_pick_next()`、`stride_proc_tick()` 与 `stride_sched_class`，回答 Stride 设计分析、提问 1、提问 2 与比例分配证明）；**扩展练习 Challenge 2**（Linux CFS 调度算法调研与设计思路整理，选做不计入成绩） |

**实验报告分工：** 各成员撰写本人负责模块的功能描述、四段式最终提示词（同步追加至 `prompt.md`）、实现迭代过程、对应理论问答及局部验证记录；由本次最终统筹人**成员 A（2411046-梁家瑞）**在三模块与 Lab 5 依赖全部合入后补全实验整体逻辑分析、整机测试与验证（含 `make qemu` 与 `make grade` 截图）以及实验总结与收获，并完成最终核验提交。

**模块交接契约（重要）：**
- **文件级隔离**：三位成员的 Lab 6 核心编码区互不重叠：
  - 成员 A：`kern/process/proc.c` 的 `//lab6 function1-1 YOUR CODE update alloc_proc` 与 `kern/trap/trap.c` 的 `//lab6 function1-2 YOUR CODE update interrupt_handler`（均已预置基线代码以便全工程独立编译检查）；
  - 成员 B：`kern/schedule/default_sched.c` 的 `//lab6 function2 YOUR CODE`；
  - 成员 C：`kern/schedule/default_sched_stride.c` 的 `//lab6 function3 YOUR CODE`；
  - 完成后请按实验手册要求将对应标注区中的 `YOUR CODE` 替换为本人学号。
- **评分注入脚本契约（`tools/test_lab6.c` 与 `tools/inject.py`）**：
  - `default_sched_class.name` 必须为 `"RR_scheduler"`，`stride_sched_class.name` 必须为 `"stride_scheduler"`；
  - `test_lab6_rr_scheduler()` 会先将局部 `test_rq` 整体 `memset` 为 0，再调用 `default_sched_class.init(&test_rq)` 并断言 `test_rq.max_time_slice == MAX_TIME_SLICE`。因此 `RR_init(rq)` 必须显式初始化 `rq->max_time_slice = MAX_TIME_SLICE`（不可仅依赖 `sched_init()` 设置）；同理建议 `stride_init(rq)` 一并初始化 `rq->max_time_slice = MAX_TIME_SLICE`、`rq->lab6_run_pool = NULL` 与 `rq->proc_num = 0`；
  - `kern/schedule/sched.c` 中的 `#include <default_sched.h>` 行与 `sched_init()` 函数结构不可破坏，`tools/inject.py` 依赖该锚点注入 `test_lab6.h` 与测试调用。
- **Lab 5 依赖衔接**：截至 2026-12-01，`lab5` 分支已合入成员 A（模块三）与成员 C（模块一、四）代码，成员 B 的 Lab 5 模块二（`do_wait`/`load_icode`/`do_execve`/`kernel_execve`/`user_main` 及 `kernel_thread`/`init_main` 更新）尚未合入。当前 `code/labcodes/lab6/lab6_new/kern/process/proc.c` 已在对应位置留出清晰标注区，待成员 B 完成 Lab 5 模块二后同步迁入，即可打通 `user/priority.c` 与 `make grade` 整机运行。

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
| 2411046-梁家瑞（成员 A，最终统筹） | 【待填写】 | 【待填写】 | 【待填写】 | 负责功能模块一与最终集成验收 |
| 2412727-刘蔚霖（成员 B） | 【待填写】 | 【待填写】 | 【待填写】 | 负责功能模块二、Lab 5 依赖同步与 Challenge 1 |
| 2411041-李培涛（成员 C） | Windows 11 + WSL、`riscv64-unknown-elf-gcc` (xPack 15.2.0)、`riscv64-unknown-elf-ld` (GNU ld 2.45)、QEMU 4.1.1 | Antigravity | Gemini 4 | 完成 `lab6` 分支与骨架初始化、前序基线迁移；负责功能模块三与 Challenge 2（选做） |

代码目录：`code/labcodes/lab6/lab6_new`，目标架构 RISC-V 64（Sv39 分页）。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

【待最终统筹人成员 A（2411046-梁家瑞）在三模块集成后补全。参考主线：Lab 6 在 Lab 5 打通用户进程创建、系统调用与地址空间管理的基础上，进一步把 `kern/schedule/sched.c` 中的固定 FIFO 调度升级为“调度器框架（`sched_class` + `run_queue`）与具体调度算法（RR / Stride）解耦”的模块化架构，沿着“PCB 与时钟节拍接入调度框架（模块一） -> 基于双向链表的 Round-Robin 调度（模块二） -> 基于斜堆优先队列的 Stride 调度与优先级比例验证（模块三）”逐步展开。】

### 3.2 功能的逐步实现

【待最终统筹人成员 A（2411046-梁家瑞）在三模块集成后补全：结合三个功能模块的依赖顺序，说明为何先补齐 PCB 调度字段与时钟中断 `sched_class_proc_tick` 驱动源，再实现默认 RR 调度验证基本时间片轮转，最后切换至 Stride 调度验证按优先级比例分配 CPU。】

---

## 四、实验内容与实现

### 前置工作：骨架搭建与 Lab 2/3/4/5 基线迁移

**负责人：** 2411041-李培涛（成员 C）

**涉及文件：**
- `code/labcodes/lab6/lab6_new/kern/mm/default_pmm.c`（迁移 Lab 2 First-Fit 分配器，保持非 static `free_area` 与 `default_pmm_manager` 结构定义）
- `code/labcodes/lab6/lab6_new/kern/mm/pmm.c`（迁移 Lab 2 `page_init`、Lab 4 `page_insert`/`page_remove` 与 Lab 5 成员 A 的 `copy_range`）
- `code/labcodes/lab6/lab6_new/kern/mm/vmm.c`（迁移 Lab 5 成员 A 的 `dup_mmap`）
- `code/labcodes/lab6/lab6_new/kern/mm/kmalloc.c`（第 92 行 `kva2page((void *)kva)` 适配 GCC 15.2）
- `code/labcodes/lab6/lab6_new/kern/init/init.c`（补充 `#include <sched.h>`，消除 GCC 15.2 对 `sched_init()` 隐式声明的编译错误）
- `code/labcodes/lab6/lab6_new/kern/trap/trapentry.S`（迁移 Lab 3 `__alltraps` 尾部与 Lab 5 双向返回版 `RESTORE_ALL`）
- `code/labcodes/lab6/lab6_new/kern/trap/trap.c`（迁移 Lab 5 成员 C 的 `exception_handler`，并在 `//lab6 function1-2 YOUR CODE update interrupt_handler` 预置 Lab 3/5 `interrupt_handler` 基线待成员 A 更新）
- `code/labcodes/lab6/lab6_new/kern/syscall/syscall.c`（迁移 Lab 5 成员 C 的 9 个 `sys_*` 与 `syscall()`，保留 Lab 6 新增的 `sys_gettime` 与 `sys_lab6_set_priority` 及其 11 项 `syscalls[]` 分发表）
- `code/labcodes/lab6/lab6_new/kern/process/switch.S`（迁移 Lab 4 `switch_to`）
- `code/labcodes/lab6/lab6_new/kern/schedule/sched.c`（按 Lab 6 调度框架实现解耦版 `schedule()`，依次调用 `sched_class_enqueue`、`sched_class_pick_next`、`sched_class_dequeue` 与 `proc_run`）
- `code/labcodes/lab6/lab6_new/kern/process/proc.c`（迁移 Lab 4 `copy_thread`/`proc_run`/`cpu_idle`/`proc_init`、Lab 5 成员 A `copy_mm`/`do_fork`、Lab 5 成员 C `do_exit`/`do_yield`/`do_kill`，保留 Lab 6 `lab6_set_priority`；`alloc_proc` 留待成员 A 按 Lab 6 模块一更新，`do_wait`/`load_icode`/`do_execve`/`kernel_execve`/`user_main` 与 `kernel_thread`/`init_main` 更新留待成员 B 完成 Lab 5 模块二后同步迁入）
- `code/labcodes/lab6/lab6_new/Makefile`（第 172 行 `--format=default` 调整为 `--format=elf64-littleriscv`，适配 multilib GNU ld 2.45）

**初始化编译单元检查（2026-12-01）：**
- 在 WSL 下使用 `riscv64-unknown-elf-gcc` 15.2.0 执行 `make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`，全部内核与用户态 `.c`/`.S` 编译单元均成功编译；
- 最终链接仅报告 3 处预期未定义符号：`default_sched_class`（待成员 B 模块二实现）、`do_execve` 与 `do_wait`（待成员 B Lab 5 模块二同步迁入）。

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

【待成员 A（2411046-梁家瑞）完成后补充，并同步记录至 `prompt.md` 的 Prompt A 章节。】

#### 实现迭代过程

【待成员 A（2411046-梁家瑞）完成后补充。】

#### 任务三：调度器框架理解分析

【待成员 A（2411046-梁家瑞）完成后补充上述 6 项分析及调度流程图。】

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

**需要实现/修改的函数：**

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
基于 `libs/skew_heap.h` 提供的斜堆优先队列实现 Stride Scheduling 调度算法并通过 `stride_sched_class` 接入调度框架；利用有符号 32 位差值比较（`BIG_STRIDE = 0x7FFFFFFF`）安全处理无符号 `uint32_t lab6_stride` 回绕溢出；处理 `lab6_priority == 0` 保护、空队列与时间片耗尽重调度，并结合 `user/priority.c` 验证各优先级进程获得的 CPU 时间比例。

#### 最终提示词

【待成员 C（2411041-李培涛）完成后补充，并同步记录至 `prompt.md` 的 Prompt C 章节。】

#### 实现迭代过程

【待成员 C（2411041-李培涛）完成后补充。】

#### 模块三必答问题与理论推导

【待成员 C（2411041-李培涛）完成后补充：
1. 说明提示词如何描述 Stride 调度规则、斜堆数据结构、stride 溢出处理与调度框架接口，并评估 AI 生成结果；
2. 提问 1：证明 `STRIDE_MAX - STRIDE_MIN <= PASS_MAX`；
3. 提问 2：说明 32 位无符号 `lab6_stride` 下 `BIG_STRIDE` 的取值范围及依据；
4. 简要证明或说明：经过足够多时间片后，各进程获得的时间片数目与其优先级成正比。】

---

### 扩展练习 Challenge 1：实现其他基本调度算法

**负责人：** 2412727-刘蔚霖（成员 B，可与小组协作）

【待补充：在 uCore 调度框架下实现 FIFO、SJF 等基本调度算法，设计测试用例定量分析周转时间、等待时间、响应时间等指标差异，并总结适用场景。】

---

### 扩展练习 Challenge 2：Linux 的 CFS 调度算法（选做，不计入成绩）

**负责人：** 2411041-李培涛（成员 C，选做）

【待补充：学习 Linux CFS 调度器核心机制（`vruntime`、权重映射、红黑树/最小虚拟时间选择、调度延迟与最小粒度），视进度给出设计分析或原型实现。】

---

## 五、测试与验证

### 5.1 阶段验证状态（2026-12-01 骨架初始化）

- **已验证**：`code/labcodes/lab6/lab6_new` 全部内核与用户态编译单元在 WSL + `riscv64-unknown-elf-gcc 15.2.0` 下编译通过，无新增错误；链接阶段仅余未实现/待同步的 3 处预期符号（`default_sched_class`、`do_execve`、`do_wait`）。
- **未验证（待三模块与 Lab 5 模块二合入后由最终统筹人成员 A 执行）**：
  - RR 调度器下的 `make qemu` 调度行为验证；
  - Stride 调度器下运行 `user/priority.c`（核对 5 个子进程优先级 `1..5` 的 `acc` 与 `sched result` 比例）；
  - `make grade` 完整评分（RR 单元测试 + Stride 单元测试 + `priority` 端到端测试 + 基础启动检查，满分 60 分）。

### 5.2 整机测试截图

【待最终统筹人成员 A（2411046-梁家瑞）在整机验收通过后，将实测截图存入 `report/images/` 并在此处以相对路径 `./images/...` 引用。】

---

## 六、实验总结与收获

### 对操作系统的理解

【待最终统筹人成员 A（2411046-梁家瑞）汇总三位成员观点，完成：
1. 本实验重要知识点与 OS 原理知识点的含义、关系与差异；
2. OS 原理中重要但本实验未对应的知识点（如多核负载均衡 SMP、实时调度、多级反馈队列 MLFQ、进程亲和性与优先级反转处理等）。】

### AI 协作开发的经验

【待三位成员在完成各自模块后共同汇总补充。】
