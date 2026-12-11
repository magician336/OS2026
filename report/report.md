# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 6: 进程调度 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-01（`lab6` 骨架导入与分工）；2026-12-02（成员 C 模块三完成与隔离真机验证）；2026-12-11（两项 Challenge 与整机验收） |

### 小组分工

本次 Lab 6 按小组轮换约定调整最终统筹职责：**最终集成联调、整机验收与报告汇总交付由 2411046-梁家瑞（成员 A）统筹负责**（Lab 2–4 由成员 C 统筹，Lab 5 由成员 B 统筹，Lab 6 轮换至成员 A）。

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2411046-梁家瑞（成员 A，**本次最终统筹**） | **功能模块一**：调度器框架准备、代码更新与理解（`kern/process/proc.c` 的 `alloc_proc()` Lab 6 更新、`kern/trap/trap.c` 的 `interrupt_handler()` Lab 6 更新、任务三 6 项调度器框架分析与进程调度流程图）；**最终统筹与交付**：三模块接口集成、整机 `make qemu`（RR / Stride `priority` 实测）与 `make grade` 联调验收及截图采集、`report.md`/`prompt.md` 汇总终审与提交 |
| 2412727-刘蔚霖（成员 B） | **功能模块二**：Round Robin 调度算法（`kern/schedule/default_sched.c` 的 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()`、`RR_proc_tick()` 与 `default_sched_class`，以及模块二全部必答分析题与拓展思考）；**扩展练习 Challenge 1**（FIFO / SJF 等其他基本调度算法实现与定量对比分析，可与小组协作） |
| 2411041-李培涛（成员 C） | **前期骨架初始化**：拉取完整 `lab5` 基线并创建 `lab6` 分支、导入 `lab6_new` 骨架、全量迁移本组 Lab 2/3/4/5 已验收代码（`default_pmm.c`、`pmm.c`、`vmm.c`、`kmalloc.c`、`trapentry.S`、`trap.c`、`syscall.c`、`switch.S`、`proc.c`、`sched.c`、`init.c`、`user/divzero.c`、`Makefile`）、起草 `report.md`/`prompt.md` 骨架与模块交接契约；**功能模块三**：Stride Scheduling 调度算法（`kern/schedule/default_sched_stride.c` 的 `proc_stride_comp_f()`、`stride_init()`、`stride_enqueue()`、`stride_dequeue()`、`stride_pick_next()`、`stride_proc_tick()` 与 `stride_sched_class`，回答 Stride 设计分析、提问 1、提问 2 与比例分配证明）；**扩展练习 Challenge 2**（Linux CFS 调度算法调研与设计思路整理，选做不计入成绩） |

上述分工记录各成员的原始职责。12 月 11 日的集成以小组分支已有的 A、C 实现为基础，合入 B 的 RR、FIFO 与 SJF，补充两种优先级策略、CFS 内核实现和专项测试。下文将各成员早期的隔离测试与最终整机结果分别注明。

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
| 2412727-刘蔚霖（成员 B） | Apple Silicon macOS + Docker Ubuntu 24.04/aarch64、RISC-V GCC 13.2.0、GNU Make 4.3、GDB 15.1、QEMU 4.1.1 | Codex | GPT-6 | 完成模块二、Challenge 1 与隔离验证 |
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
4. 在同一调度框架中接入 FIFO、SJF、固定优先级、优先级 RR 和经典 CFS 的教学实现。通过逐 tick 轨迹、加权份额、七种策略（含 Stride 的两种实现）的用户态整机运行及课程评分验证，数据见第五节。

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
- `code/labcodes/lab6/lab6_new/kern/trap/trap.c`（迁移 Lab 5 成员 C 的 `exception_handler`，并在 `//lab6 function1-2 YOUR CODE update interrupt_handler` 预置 Lab 3/5 基线，模块一随后接入统一调度节拍）
- `code/labcodes/lab6/lab6_new/kern/syscall/syscall.c`（迁移 Lab 5 成员 C 的 9 个 `sys_*` 与 `syscall()`，保留 Lab 6 新增的 `sys_gettime` 与 `sys_lab6_set_priority` 及其 11 项 `syscalls[]` 分发表）
- `code/labcodes/lab6/lab6_new/kern/process/switch.S`（迁移 Lab 4 `switch_to`）
- `code/labcodes/lab6/lab6_new/kern/schedule/sched.c`（按 Lab 6 调度框架实现解耦版 `schedule()`，依次调用 `sched_class_enqueue`、`sched_class_pick_next`、`sched_class_dequeue` 与 `proc_run`）
- `code/labcodes/lab6/lab6_new/kern/process/proc.c`（全量迁入 Lab 4/5 已验收代码：`copy_thread`/`proc_run`/`cpu_idle`/`proc_init`/`kernel_thread`/`copy_mm`/`do_fork`/`proc_mem_check`/`do_wait`/`load_icode`/`do_execve`/`kernel_execve`/`user_main`（默认装载 `priority`）/`init_main`/`do_exit`/`do_yield`/`do_kill`，保留 Lab 6 `lab6_set_priority`；模块一随后更新 `alloc_proc`）
- `code/labcodes/lab6/lab6_new/user/divzero.c`（同步 Lab 5 显式 `divw` 修复）
- `code/labcodes/lab6/lab6_new/Makefile`（第 172 行 `--format=default` 调整为 `--format=elf64-littleriscv`，适配 multilib GNU ld 2.45）

**初始化编译单元检查（2026-12-01）：**
- 在 WSL 下使用 `riscv64-unknown-elf-gcc` 15.2.0 执行 `make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`，全部内核与用户态 `.c`/`.S` 编译单元均成功编译；
- 最终链接仅报告 1 处预期未定义符号：`default_sched_class`（当时尚未合入成员 B 的 RR）。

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

成员 A 完成 `alloc_proc` 和 `interrupt_handler` 后，执行静态差异检查并核对 `IRQ_S_TIMER -> sched_class_proc_tick -> proc_tick -> need_resched -> schedule` 调用链。本次合入 RR 后完成链接。在评分模式中保留每 100 tick 的诊断打印，移除了原 Lab 3 在该处终止内核的语句，使 Lab 6 的 2000 ms 用户程序能够跑完。

#### 任务三：调度器框架理解分析

#### 4.3 调度类结构体分析

`struct sched_class` 是面向接口的调度策略抽象，包含五个函数指针：

| 接口 | 作用 |
|------|------|
| `init` | 初始化运行队列及算法私有状态 |
| `enqueue` | 将可运行进程加入队列，维护 `rq`、节点和计数 |
| `dequeue` | 从队列移除指定进程，恢复节点和所属队列状态 |
| `pick_next` | 按具体策略选择下一个可运行进程 |
| `proc_tick` | 处理一次时钟 tick，消耗时间片并决定是否重调度 |

使用函数指针的原因是通用调度器不需要知道 RR 的链表规则或 Stride 的斜堆规则。新增算法只需提供同样的五个接口，再在 `sched_init` 中绑定即可，降低了算法之间的耦合。

#### 4.4 `run_queue` 的结构和两种数据结构

本组 Lab5 的 schedule 扫描全局进程链表 proc_list，检查进程状态，Lab6 的 `run_queue` 同时包含 `run_list` 和 `lab6_run_pool`。RR 使用 `run_list`：入队到队尾、从队首取出，操作简单并能自然表达时间片轮转。Stride 使用 `lab6_run_pool`：把进程按 `lab6_stride` 组织成斜堆，堆顶就是当前 stride 最小的进程。

两种结构共存并不是同一个算法同时需要两种队列，而是为了让不同调度类复用相同的 `run_queue` 外壳。`proc_num`、`max_time_slice` 等通用字段由框架/算法共同维护，链表节点和斜堆节点则分别由对应算法使用。

#### 4.5 `sched_init`、`wakeup_proc`、`schedule` 的解耦

- `sched_init` 建立全局调度类指针 `sched_class` 和全局运行队列 `rq`，将其绑定到构建时选中的类（默认 RR），再调用该类的 `init`。
- `wakeup_proc` 只负责把进程状态改为 `PROC_RUNNABLE`、清零等待状态，并通过 `sched_class_enqueue` 入队，不直接操作 RR 链表或 Stride 斜堆。
- `schedule` 关中断保护调度临界区，清零当前进程的 `need_resched`；若当前进程仍可运行就入队，然后通过 `pick_next` 选择、`dequeue` 取出下一个进程，最后调用 `proc_run` 完成上下文切换。

因此调度框架只掌握流程，具体算法只掌握队列策略。

#### 4.6 从启动到调度器初始化

`kern_init` 依次初始化控制台、内存、中断和虚拟内存，然后调用 `sched_init()`，再调用 `proc_init()` 创建 `idleproc` 和 `initproc`，之后启动时钟并开启中断。默认构建将 `LAB6_ACTIVE_CLASS` 展开为 `default_sched_class`，设置全局 `rq` 并调用 `default_sched_class.init(rq)`。后续若要使用 Stride，只需将绑定指针切换为 `stride_sched_class` 并保证相应实现已链接。

#### 4.7 完整进程调度流程

```text
时钟硬件到期
      ↓
IRQ_S_TIMER → clock_set_next_event() → ticks++
      ↓
sched_class_proc_tick(current)
      ↓
当前调度类 proc_tick：消耗 time_slice，必要时置 need_resched
      ↓
返回用户态前检查 need_resched
      ├─ 0：恢复上下文并继续当前进程
      └─ 1：schedule()
              ↓
       清零 current->need_resched
              ↓
       当前可运行且不是 idle？→ enqueue(current)
              ↓
       pick_next() → 有候选则 dequeue(next)，否则选 idleproc
              ↓
       next != current 时 proc_run(next) → 切换上下文/页表
```

`need_resched` 是“需要在安全时机重新调度”的延迟标志。中断处理期间不直接完成复杂上下文切换，而是在返回路径检查该标志；这样既避免在中断处理流程中嵌套调度，也允许主动 `yield` 和时间片耗尽复用同一条 `schedule` 路径。

#### 4.8 调度算法切换机制

切换算法的最小修改是：新增一个实现 `struct sched_class` 五个接口的源文件，在构建系统中加入该文件，并将 `sched_init` 中的 `sched_class` 指针绑定到新类。通用的 `wakeup_proc`、`schedule`、时钟中断转发和进程切换代码不需要理解算法细节。若要在运行期间动态切换，还需要处理旧队列中的进程迁移、节点格式、时间片和算法私有状态，当前实验的静态绑定不涉及这些复杂情况。

本版用 `make LAB6_SCHED=stride qemu` 切换到 Stride，同一构建目录的配置依赖会触发调度器重新编译。成员 A 的原始阶段记录见 [lab6-A.md](./lab6-A.md)。

---

### 功能模块二：Round Robin 调度算法

**负责人：** 2412727-刘蔚霖（成员 B）

#### 模块功能描述

实现位于 [`kern/schedule/default_sched.c`](../code/labcodes/lab6/lab6_new/kern/schedule/default_sched.c)，标注为 `//lab6 function2 2412727`。RR 使用双向循环链表组织所有等待 CPU 的进程。框架通过 `default_sched_class` 调用下列接口。

```c
static void RR_init(struct run_queue *rq);                         // kern/schedule/default_sched.c
static void RR_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void RR_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *RR_pick_next(struct run_queue *rq);
static void RR_proc_tick(struct run_queue *rq, struct proc_struct *proc);
struct sched_class default_sched_class;                            // .name = "RR_scheduler"
```

| 接口 | 实现及边界处理 |
|------|----------------|
| `RR_init` | 将链表哨兵初始化为自环，清零 `proc_num` 和斜堆根，显式设置 `max_time_slice = MAX_TIME_SLICE`（5）。课程单测直接调用此接口初始化独立队列。 |
| `RR_enqueue` | 断言进程非 `idleproc`、`proc->rq == NULL` 且 `run_link` 处于空链状态，防止重复入队。`list_add_before` 把进程插到哨兵之前，即队尾。仅当余量小于等于 0 或超过上限时补满，然后同步设置 `rq` 并递增 `proc_num`。 |
| `RR_dequeue` | 断言节点已链接且属于指定队列。`list_del_init` 摘除节点并恢复自环，清空 `proc->rq`，递减 `proc_num`。运行中的进程因此可在下一次调度时重新入队。 |
| `RR_pick_next` | 空队列返回 `NULL`。有进程时取哨兵的下一节点，用 `le2proc` 转回 PCB，将实际出队交给框架。 |
| `RR_proc_tick` | 仅对正余量减一，余量为零或无效时设置 `need_resched`。框架在 `sched_class_proc_tick` 中单独处理空闲进程，使其在有就绪任务时有机会退出空闲循环。 |

入队、出队、选取与更新节拍均为 $O(1)$。当一个时间片用完，陷阱返回路径检查 `need_resched` 并调用 `schedule()`。仍可运行的进程回到队尾，由队首进程接下来运行。参见[课程 RR 实现说明](http://oslab.mobisys.top/lab2026/_book/lab6/lab6_3_4_RR.html)。

#### 最终提示词

成员 B 开发时记录的完整四段式规格如下。

~~~text
[PROMPT]
在独立的 lab6 工作目录中完成 2412727 负责的 Round Robin 调度器与 Challenge 1。将成员 B 章节中误留的 Lab 5 内容改为本次实现、课程问答及实测记录。把功能模块二标注换成学号，并保留其他成员的实验工作。

[RELY]
- sched.h 定义五个 sched_class 回调、run_queue 和 MAX_TIME_SLICE=5。proc.h 定义 run_link、rq、time_slice、need_resched、lab6_priority 与 le2proc。
- sched.c 在关本地中断的调度流程中先将可运行的当前进程入队，再选取、出队和切换。框架屏蔽 idleproc 入队，并单独处理对其发出的 tick。
- libs/list.h 提供哨兵自环、尾插、摘除后重置、判断空链表及取得下一节点的操作。
- tools/test_lab6.c 清零局部队列后直接调用 init，要求类名 RR_scheduler、五个回调存在、max_time_slice 为 MAX_TIME_SLICE。tools/inject.py 依赖 sched.c 中的 default_sched.h 引用和 sched_init 函数。
- 成员 A 负责 alloc_proc 调度字段及 IRQ_S_TIMER 转交节拍，成员 C 负责已实现的 Stride。

[GUARANTEE]
- 在 default_sched.c 实现 RR_init、RR_enqueue、RR_dequeue、RR_pick_next、RR_proc_tick 与 default_sched_class，保留通用调度接口及队列一致性检查。未选择扩展策略时用 RR。
- 在同一框架实现非抢占的 FIFO、SJF，添加可复现的同负载对照。保留课程评分脚本与注入点，任何用于试验的成员 A 代码仅在外部副本补齐。
- 保存实际课程评分和 QEMU 结果，分别注明模块一基线与临时接入后的结果。报告回答手册中模块二的全部问题，并说明 Challenge 1 的指标与各策略的适用场景。

[SPECIFICATION]
- RR_init 创建空循环链表，将 proc_num 和斜堆根清零，设置 MAX_TIME_SLICE。RR_enqueue 要求节点未挂链且不属于任何队列，将其插到队尾，仅在时间片为非正数或超过上限时补满，同时维护 rq 和 proc_num。
- RR_dequeue 验证节点归属，摘除、恢复节点自环并清除 rq、减少计数。RR_pick_next 只读取队首，空队列返回 NULL。RR_proc_tick 只递减正余量，时间片耗尽时标记 need_resched。框架处理 idleproc。
- FIFO 选择队首，SJF 扫描就绪队列选择最低的非零 burst 估计，未设置时使用队列时间片作为回退值，相同估计按到达顺序。两者在计时器节拍上均不抢占。用编译选项切换，并确认在同一构建目录切换后实际启用预期策略。
- 使用同一组作业描述比较 RR、FIFO 与 SJF，覆盖同时到达、错峰到达及估计失准。输出单 CPU 运行轨迹、平均周转、平均等待与平均响应。另用 QEMU 启动常规内核观察 RR 的真实时间片耗尽和进程轮转。
~~~

#### 实现迭代过程

1. 对照 `sched.c` 和 `tools/test_lab6.c`，明确了选取与出队是两个调用，评分会独立构造就绪队列。实现五个回调，保留有效余量，并验证队首选取与节点复用。
2. 在成员 A 的模块一仍为 Lab 5 基线时，加入本模块后能构建，两项调度器单测通过。首个真实进程入队时触发 `list_empty(&proc->run_link)` 断言，证实 PCB 基线只清零了节点。在隔离副本初始化调度节点、将定时器节拍转交 `sched_class_proc_tick(current)`，并移除原来会在 `DEBUG_GRADE` 下于第 100 个节拍提前停止的实验三调用。正式模块一由成员 A 集成。
3. 基准测试初版尝试用宿主编译器直接包含 PCB 定义，编译遇到 RISC-V 原子汇编约束。将基准改成可选的 QEMU 启动模式，直接调用内核中的三个策略。切换测试随后复现了旧目标文件沿用上一策略的问题，修正为用 Makefile 的 `objfile` 函数定位调度器目标，并将策略配置纳入其依赖。

#### 模块二必答问题与拓展思考

1. **Lab 5 与 Lab 6 的 `schedule()`。** Lab 5 在关中断区内从当前进程的全局 `proc_list` 节点往后回绕扫描，遇到第一个 `PROC_RUNNABLE` 就切换。Lab 6 清除当前进程的重调度标记后，把仍可运行的当前进程交给策略入队，再调用 `pick_next` 与 `dequeue`，队列为空时选择 `idleproc`。唤醒的非当前进程也由 `wakeup_proc()` 入队。若保留旧扫描，RR 队列与 Stride 斜堆都会被绕过，选择顺序会取决于全局进程链表。已选进程若仍留在就绪队列，下次重新入队还会破坏节点归属并触发断言。

2. **RR 的各项接口与链表操作。** 上表给出了五项接口的前后状态。一个正在等待 CPU 的非空闲进程在队列中恰好有一个节点，运行中或阻塞的进程不在队列中。`pick_next` 而后 `dequeue` 的顺序使同一框架也能接入 FIFO、SJF 与 Stride。

3. **课程评分和 QEMU。** 12 月 11 日，默认 RR 和切换后的 Stride 分别执行完整课程评分，均为 `60/60`。RR 下五个子进程的工作量接近，`priority` 输出 `1 1 1 1 1`。确定性轨迹 `AAAAABBCAAAAAAA` 中，A 连续运行五个 tick 后，B 和 C 依次获得 CPU，随后 A 完成。第五节保留两种测试的运行记录。

4. **优缺点与时间片选择。** RR 队列结构简单，持续就绪的进程依顺序获得 CPU。设队前有 $n$ 个进程，每个最多占用 $q$ 个 tick，在不计切换开销且没有额外插队的模型里，约在 $nq$ 个 tick 内轮到该进程。较小的 $q$ 有助于就绪任务更快获得首次服务，但增加上下文切换、缓存和 TLB 工作集扰动。较大的 $q$ 减少切换，CPU 密集任务可连续运行更久，短任务的响应等待可能接近 FIFO。本实验 `q = 5`、`gettime_msec()` 每 tick 加 10 ms，名义时间片约 50 ms。RR 提供同等的轮转机会，无法表达优先级，也没有利用预计的 CPU burst 长度来降低平均周转时间。

5. **拓展思考。** 支持优先级 RR 时，可在提示词中交代优先级范围、较大值优先、每个优先级使用各自的 FIFO 队列、同级按时间片轮转，以及高优先级唤醒在哪个安全返回点触发抢占。还应明确优先级更新时原子地迁移就绪节点与计数，规定老化阈值来缓解低优先级饥饿。验收至少覆盖同级轮转、高优先级唤醒、动态改级及低优先级持续等待。当前只使用一个 `current`、一个 `idleproc` 和一个就绪队列，关本地中断只保护本 hart，因此是单核实现。多核提示词应再指定每 hart 的当前进程、空闲进程、运行队列与定时器，用队列自旋锁和统一加锁顺序保护跨核迁移，保证一个进程至多被一个 hart 运行，并规定亲和性、负载均衡、跨核唤醒 IPI 和并发运行测试。

验收范围按[课程练习原文](http://oslab.mobisys.top/lab2026/_book/lab6/lab6_2_1_exercises.html)核对。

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

1. **依据工程真实接口落地实现**：核对 `kern/schedule/sched.h`、`kern/schedule/default_sched.h`、`kern/process/proc.h`、`libs/skew_heap.h` 与 `tools/test_lab6.c`，在 `default_sched_stride.c` 标注区（已将 `YOUR CODE` 替换为学号 `2411041`）完成全部 6 个函数与 `stride_sched_class`（`.name = "stride_scheduler"`）。同时通过 `#define USE_SKEW_HEAP 1` 保留斜堆主路径与链表回退路径，便于对照分析复杂度差异。最终版本把两条路径分别注册为 `stride` 和 `stride-list`，可直接从命令行切换。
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
   - **隔离运行的解释。** 五个子进程的累计工作量随权重递增。短窗口中启动次序、首次选中时的默认权重、最后一次采样与整数舍入都会影响显示值。仅凭这组终值无法把偏差归因于每个子进程都多执行了一个完整时间片。第五节使用最终集成内核，并另以固定权重、持续就绪的任务核对分配规律。

**最终结果：**
- ✅ 模块三全部 6 个函数及 `stride_sched_class` 实现完成，`default_sched_stride.c` 零警告编译通过
- ✅ 隔离真机 QEMU 4.1.1 下通过课程同款单元测试、溢出/零优先级边界测试、确定性比例测试与端到端 `user/priority.c` 实测（含 `init check memory pass.`）
- 最终合入 A、B 后的整机验收与证据见第五节。

#### 模块三必答问题与理论推导

1. **提示词设计回顾与 AI 生成结果核验**：
   - 在 [`prompt.md`](./prompt.md) 的 `Prompt C-1` 中，`[RELY]` 逐项锁定了 `struct sched_class`、`struct run_queue`、`struct proc_struct`、`MAX_TIME_SLICE`、`libs/skew_heap.h` 的比较函数返回值约定（`comp(a, b) == -1`）以及 `tools/test_lab6.c` 断言契约；`[GUARANTEE]` 明确交付 6 个 `static` 函数与 `stride_sched_class` 且禁止改动其他模块文件；`[SPECIFICATION]` 逐函数规定了斜堆维护、32 位无符号回绕差值比较、`priority == 0` 防除零、空队列返回 `NULL`、`max_time_slice` 初始化与 `time_slice` 耗尽置位 `need_resched`。
   - 核验结果：生成的 `default_sched_stride.c` 完整覆盖上述全部约束，在 QEMU 4.1.1 隔离实测中一次通过全部单元测试与 `user/priority.c` 端到端运行，未出现编译或运行时 bug。

2. **提问 1：证明对每次 Stride 调度步骤均有 $\text{STRIDE\_MAX} - \text{STRIDE\_MIN} \le \text{PASS\_MAX}$**
   - **证明（数学归纳法）**：
     - 令 $\text{PASS\_MAX} = \max_{i} \text{pass}_i$ 表示这组持续就绪、初始 stride 相同且权重固定的进程中的最大步长。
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
   - 实际代码使用整数步长，长期份额正比于步长的倒数；对实验中的小整数权重，这近似于优先级之比。结论要求竞争者持续就绪且每次选中能用完整时间片。阻塞、刚创建或动态改权重时需单独分析。

---

### 扩展练习 Challenge 1：实现其他基本调度算法

**负责人：** 2412727-刘蔚霖（成员 B，可与小组协作）

在 [`default_sched.c`](../code/labcodes/lab6/lab6_new/kern/schedule/default_sched.c) 增加非抢占的 FIFO 和 SJF 两个 `sched_class`，与 RR 共用队列初始化、尾部插入及出队逻辑。FIFO 始终选队首，选取为 $O(1)$。SJF 在选择时线性扫描就绪队列，取预计 CPU burst 最短的进程，同值按先入队顺序，选取为 $O(n)$。SJF 模式把现有 `lab6_priority` 值解释为调用者提供的估计 tick 数，内部零值以 `MAX_TIME_SLICE` 作为默认估计。用户系统调用会先把 0 归一为 1；基准直接设置 PCB，覆盖内部的零值回退。该值只影响下一次选取，首次运行前尚未设置的进程采用其初始值。两种策略的时钟回调都不发起抢占，进程结束、阻塞或主动让出 CPU 时由通用框架重新选择。

新增的固定优先级（`priority`）选数值最大的就绪进程，同级先到先服务。优先级 RR（`prio-rr`）复用这一选择和 RR 时间片；节拍回调发现更高优先级任务时请求重新调度，同级以五个 tick 轮转。两者都扫描链表选取候选，适合小队列。严格优先级可表达紧急程度，持续高优先级负载可能让低优先级任务饥饿。

在 `code/labcodes/lab6/lab6_new` 运行以下命令。`GCCPREFIX`、`QEMU` 和编译参数按本机工具链设置。省略 `LAB6_SCHED` 时选择 RR。

~~~sh
make LAB6_SCHED=fifo qemu
make LAB6_SCHED=sjf qemu
make LAB6_SCHED=priority qemu
make LAB6_SCHED=prio-rr qemu
make sched-benchmark
~~~

[`tools/sched_benchmark.c`](../code/labcodes/lab6/lab6_new/tools/sched_benchmark.c) 在 QEMU 中用相同的确定性输入调用实际内核回调。每个字符表示单 CPU 的一个逻辑 tick，测试不计切换成本。周转时间为完成时刻减到达时刻，等待时间为周转减服务时间，响应时间为首次执行时刻减到达时刻。测试进程均只有一个 CPU burst。

- **同时到达（batch）**。A、B、C 都在 tick 0 到达，实际和估计时长均为 12、2、1 tick。
- **错峰到达（staggered）**。A 在 tick 0 到达，时长 10 tick。B、C 在 tick 1 到达，时长 2、1 tick，估计均准确。
- **估计失准（wrong-hints）**。A、B、C、D 都在 tick 0 到达，实际时长为 2、9、1、1 tick，提交的估计值分别为 9、1、0、0。C 与 D 采用默认估计，且 C 先入队。

三组作业的优先级按 A、B、C、D 依次设为 1、3、2、3，仅有三个作业时用前三项。SJF 读取独立的估计值。

| 负载 | 策略 | QEMU 输出的运行轨迹 | 平均周转 | 平均等待 | 平均响应 |
|------|------|---------------------|---------:|---------:|---------:|
| 同时到达 | RR | `AAAAABBCAAAAAAA` | 10.00 | 5.00 | 4.00 |
| 同时到达 | FIFO | `AAAAAAAAAAAABBC` | 13.67 | 8.67 | 8.67 |
| 同时到达 | SJF | `CBBAAAAAAAAAAAA` | 6.33 | 1.33 | 1.33 |
| 错峰到达 | RR | `AAAAABBCAAAAA` | 8.67 | 4.33 | 3.33 |
| 错峰到达 | FIFO | `AAAAAAAAAABBC` | 11.00 | 6.67 | 6.67 |
| 错峰到达 | SJF | `AAAAAAAAAACBB` | 10.67 | 6.33 | 6.33 |
| 估计失准 | RR | `AABBBBBCDBBBB` | 8.00 | 4.75 | 4.25 |
| 估计失准 | FIFO | `AABBBBBBBBBCD` | 9.50 | 6.25 | 6.25 |
| 估计失准 | SJF | `BBBBBBBBBCDAA` | 10.75 | 7.50 | 7.50 |
| 同时到达 | 固定优先级 | `BBCAAAAAAAAAAAA` | 6.67 | 1.67 | 1.67 |
| 错峰到达 | 固定优先级 | `AAAAAAAAAABBC` | 11.00 | 6.67 | 6.67 |
| 估计失准 | 固定优先级 | `BBBBBBBBBDCAA` | 10.75 | 7.50 | 7.50 |
| 同时到达 | 优先级 RR | `BBCAAAAAAAAAAAA` | 6.67 | 1.67 | 1.67 |
| 错峰到达 | 优先级 RR | `AABBCAAAAAAAA` | 6.67 | 2.33 | 1.33 |
| 估计失准 | 优先级 RR | `BBBBBDBBBBCAA` | 10.00 | 6.75 | 6.50 |

在错峰负载中，普通 RR 的平均响应为 3.33 tick，优先级 RR 为 1.33 tick。轨迹开头的 `AA` 表明第二个 tick 到来时才检查到高优先级任务。估计失准负载中的 B、D 同级，优先级 RR 让 D 在 B 的第一个时间片后得到服务。

FIFO 适合强调先来先服务、执行时间相近的简单批处理。长任务先到时，后续短任务容易一起等待。SJF 适合可合理估计执行时间且重视平均周转的批处理。本例同时到达时，SJF 的平均周转由 FIFO 的 13.67 降到 6.33 tick。错峰时第一个长任务已经运行，非抢占 SJF 要等它结束。估计失准时，SJF 的平均周转反而比 FIFO 多 1.25 tick，且持续有较短任务到来时要考虑长任务饥饿。RR 适合重视响应的分时负载，错峰用例中的平均响应为 3.33 tick。实际系统的切换开销还需单独测量。

---

### 扩展练习 Challenge 2：在 uCore 实现经典 CFS 的公平调度

成员 C 在前期报告中整理了虚拟运行时间、队列下界和权重的设计。本次把这些机制接入 uCore 的五个调度接口。核心实现见 [default_sched_cfs.c](../code/labcodes/lab6/lab6_new/kern/schedule/default_sched_cfs.c)，可用 `make LAB6_SCHED=cfs qemu` 启动。

| 问题 | 本实验的实现 |
|------|-------------|
| 怎样判断谁应先运行？ | 每个 PCB 保存 `vruntime`。等待 CPU 的任务按它进入最小斜堆，`pick_next` 读堆根，`dequeue` 摘除。重复查看堆根不会产生费用。 |
| 如何按权重分配 CPU？ | 按实际收到的每个运行 tick 增加 `floor(2^32 / weight)`。权重 2 的进程每 tick 只增加权重 1 的一半，因此可以多运行才能追平。采用宽整数累加，零权重按 1 处理。各进程通过现有系统调用设置自己的权重。 |
| 什么时候换人？ | 有竞争者时，以 `max(5, 活跃进程数)` 为周期，将其按“当前权重 / 总权重”分配，理想片长向下取整且至少一 tick。运行达到本次片长后置 `need_resched`。独占 CPU 时照常记账。 |
| 新建或刚被唤醒怎么办？ | 当前任务与堆首中较小的虚拟时间推动单调的 `min_vruntime`。入队时取进程原值与下界中较大者，既保留已消费的 CPU，也限制长睡后因旧值过小而独占 CPU。 |
| 如何对应经典 Linux CFS？ | 共同点是按权重折算实际运行时间，优先选择虚拟时间最小的实体。Linux 文档描述红黑树和细粒度运行时间，本实验复用已有斜堆和 10 ms 教学 tick，使用单核、进程级权重；一个 tick 以内的短任务运行时间无法细分。参见 [Linux 内核 CFS 设计说明](https://docs.kernel.org/scheduler/sched-design-CFS.html)。 |

验收采用两种负载。连续就绪的三个任务以 1、2、5 为权重，在 800 个确定性 tick 中分别获得 100、200、500 个 tick。第二组令一个进程睡眠，让另一个独占 CPU 推进下界，再让睡眠进程与新进程入队；断言两者都从当前下界参与竞争，并检查空队列、零权重、运行中改权重和片长耗尽。最后启动真正的用户程序 `priority`，它在 CFS 下观察到递增的工作量，见下表。

## 五、测试与验证

2026-12-11 在 RISC-V GCC 13.2.0、QEMU 4.1.1、GDB 15.1 环境中使用最终集成源码运行。普通启动执行默认用户程序 `user/priority.c`。专项基准在 QEMU 内直接调用同一套调度类，以可控的任务和 tick 检查行为。课程评分由仓库自带脚本在独立的临时副本中注入和执行。

### 5.1 两次课程评分

| 实际内核配置 | RR 单测 | Stride 单测 | priority 与基础启动检查 | 总分 |
|---|---|---|---|---|
| RR（默认） | OK | OK | OK | **60/60** |
| Stride | OK | OK | OK | **60/60** |

评分脚本检查 RR 和 Stride 接口、程序跑完以及内存检查等输出。两项 Challenge 另由专项基准验证。以下图片截取自原始日志的排版视图，逐行可复制的内容见 [验证输出.txt](./验证输出.txt)。

![RR 与 Stride 的两次完整评分输出](./images/lab6-grade.png)

### 5.2 七种策略、八种配置的整机启动

每个子进程在第一次运行时将权重设为 1–5，在计算循环中每完成 4000 次检查一次全局时间，到期后用退出状态返回累计工作量 `acc`。父进程等待回收后，将各自 `acc` 相对于第一个子进程做整数近似。`sched result` 衡量此次有限窗口内的工作量，记录某一次运行即可；内核专项测试另外按实际调度 tick 统计份额。

| 策略 | 本次 `sched result` | 启动至退出的结果 |
|------|--------------------|------------------|
| RR | 1 1 1 1 1 | 五个子进程完成，内存检查通过 |
| Stride（斜堆） | 1 2 2 3 3 | 同上；五个 `acc` 均随权重递增 |
| Stride（链表扫描） | 1 2 2 3 4 | 同上；五个 `acc` 均随权重递增 |
| CFS | 1 2 3 4 5 | 同上；五个 `acc` 均随权重递增 |
| FIFO、SJF、非抢占固定优先级（分别启动） | 三次均为 1 0 0 0 0 | 三次均完成回收并通过内存检查 |
| 优先级 RR | 1 39 0 0 0 | 五个子进程完成，内存检查通过 |

三种非抢占策略下，首个子进程能连续运行到全局截止时间，后续进程各执行至少 4000 次才检查时间，归一化后可能显示 0。优先级 RR 下，新子进程均以默认优先级 1 入队，在真正获得 CPU 后才运行设置优先级的系统调用；本次 PID 4 先将优先级升到 2，长时间领先于仍以 1 等待的子进程。Challenge 1 的确定性基准直接在入队前设置优先级，从而能够单独验证同级轮转与跨级抢占。

![RR、Stride 和 CFS 运行 priority 的实际串口输出](./images/lab6-qemu.png)

### 5.3 手册中的链表 Stride 计时对照

[优先队列小节](http://oslab.mobisys.top/lab2026/_book/lab6/lab6_3_5_2_priority_queue.html)还建议实现链表扫描版 Stride，比较它和 RR 运行同一份 `priority` 的用时。斜堆版额外作为对照。三份镜像分别预编译，每轮轮换首个运行的策略。宿主使用单调时钟，从读到串口的 `kernel_execve: ... "priority"` 起计，到父进程打印 `main: wait pids over` 为止，单位为毫秒；编译、开机和最后的内存检查不计入该区间。

| 预编译镜像 | 第 1 轮 | 第 2 轮 | 第 3 轮 | 中位数（ms） |
|---|---:|---:|---:|---:|
| RR | 2430.0 | 2491.1 | 2424.0 | 2430.0 |
| Stride 链表扫描 | 2505.3 | 2467.7 | 2467.6 | 2467.7 |
| Stride 斜堆 | 2500.7 | 2467.8 | 2493.9 | 2493.9 |

这组小负载有五个子进程，退出条件取决于全局客机时间，观测到的三个时间区间存在重叠。它能验证两种 Stride 实现均能完成同一程序；仅凭三轮墙钟时间，无法得出哪种实现在大规模队列中更快的结论。代码层面的区别可以直接检查：链表版选最小值要扫描就绪任务，成本为 O(n)；斜堆版读根为 O(1)，入队和移除堆根的成本为均摊 O(log n)。两者的 800 tick 权重测试都得到 100、200、500。

在代码目录下，用相同的工具链编译并保留三个镜像，即可复现表格。脚本还会核对实际启动的调度类及程序退出结果。

~~~sh
images=$(mktemp -d)
for policy in rr stride-list stride; do
    make LAB6_SCHED="$policy" && cp bin/ucore.img "$images/$policy.img" || exit 1
done
python3 tools/time_priority.py "$images"
~~~

### 5.4 课程评分与调度基准复现命令

在仓库根目录进入代码目录。在已配置课程工具链的环境运行：

~~~sh
cd code/labcodes/lab6/lab6_new
make grade
make LAB6_SCHED=stride grade
make sched-benchmark
for policy in rr fifo sjf priority prio-rr stride stride-list cfs; do
    make LAB6_SCHED="$policy" qemu || break
done
~~~

本次使用的工具链前缀为 `riscv64-unknown-elf-`，编译器参数为 `-march=rv64imac_zicsr_zifencei -mabi=lp64`。在使用相同 GCC 的环境，可向 make 传入 `GCCPREFIX=riscv64-unknown-elf-`、`CC="riscv64-unknown-elf-gcc -march=rv64imac_zicsr_zifencei -mabi=lp64"`、`QEMU=/path/to/qemu-system-riscv64` 和 `GDB=gdb-multiarch`。每个参数按本机安装位置填写。基准预期以 `[Scheduling benchmark] PASS` 结束；普通启动预期打印 `init check memory pass.`。编译全套用户程序时，旧用例 `user/testbss.c` 的故意越界访问会触发 GCC 告警。

## 六、实验总结与收获

| OS 原理 | 如何在本实验观察 |
|---------|------------------|
| 机制与策略分离 | 时钟、唤醒、上下文切换复用同一条框架路径。切换调度类之后，同一批作业出现不同的执行轨迹。 |
| 响应、等待与周转 | 同时到达、时长已知时，SJF 将平均周转从 FIFO 的 13.67 降到 6.33 tick。估计错误时，SJF 反而升到 10.75，超过 FIFO 的 9.50。 |
| 抢占与上下文切换 | tick 仅设置标记，返回用户态或内核主动调度时才选人。若仍选中当前进程，调度决策无需实际切换上下文。 |
| 公平的度量 | RR 平分轮转机会，Stride 按选中次数计费，教学 CFS 按运行 tick 计费。频繁提前让出 CPU 时，选中次数与实际运行时间可能不同。 |

本实验没有覆盖多核负载均衡与跨核队列同步、实时任务的截止期保证、持锁时的优先级继承。提高优先级能改变同一 CPU 上的执行次序，单靠它无法保证任务总在期限内完成。

AI 协作中的两个具体问题是首个真实进程入队时链表节点尚未初始化，以及在同一目录更改编译选项后遗留旧调度器目标文件。前者通过 PCB 初始化、独立单测与整机启动分别核对；后者把构建选项写入调度目标依赖，再从基准模式连续切换八种构建配置。评分模式原有的定时停止也会掩盖用户程序的最终行为，本版持续运行至进程回收后才完成检查。各模块所用提示词见第四节及其引用。

课程依据：[实验练习](http://oslab.mobisys.top/lab2026/_book/lab6/lab6_2_1_exercises.html)、[实验报告要求](http://oslab.mobisys.top/lab2026/_book/lab6/lab6_5_labs_requirement.html)。
