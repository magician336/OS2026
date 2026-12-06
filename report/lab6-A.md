# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 6：进程调度——成员 A 负责部分 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-06 |

### 小组分工

| 成员 | 负责内容 |
|------|----------|
| 2411046-梁家瑞（成员 A，最终统筹） | `alloc_proc`、`interrupt_handler`、调度器框架六项分析、最终集成统筹 |
| 2412727-刘蔚霖（成员 B） | Round-Robin 调度器及 Challenge 1 |
| 2411041-李培涛（成员 C） | Stride 调度器及 Challenge 2 |

本报告只记录成员 A 的实现与分析。成员 B 的 RR 代码缺失部分不在本报告中代做，整机 `make qemu`/`make grade` 等待成员 B 合入后再执行。

---

## 一、实验目的

1. 理解调度器框架如何把通用调度流程与具体调度算法解耦。
2. 为进程控制块初始化 Lab6 的运行队列、时间片和 Stride 字段。
3. 让时钟中断通过统一的 `sched_class_proc_tick` 接口驱动当前调度算法。
4. 理解 RR 和 Stride 如何共享同一组调度器接口，以及如何通过替换调度类切换算法。

---

## 二、实验环境

| 成员 | 环境与工具 | AI 使用范围 |
|------|------------|-------------|
| 2411046-梁家瑞 | Windows 11、WSL、RISC-V 64 交叉编译工具链、QEMU、Git | AI 仅用于阅读代码、检查报告结构和润色 Markdown 表达 |

代码目录：`code/labcodes/lab6/lab6_new`。目标架构为 RISC-V 64，内存管理使用 Sv39。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

Lab6 建立在 Lab5 已完成的用户进程、系统调用、TrapFrame 和页表切换基础上，核心变化是将固定的进程调度逻辑抽象为 `sched_class` 调度类接口，并分别接入 RR 与 Stride 两种算法。调度器框架负责“什么时候需要调度、调用哪个接口、如何切换进程”，具体调度类负责“进程如何入队、出队、选择和消耗时间片”。

成员 A 的模块是框架接入层：`alloc_proc` 为每个新 PCB 准备调度状态；`interrupt_handler` 把时钟节拍转交当前调度类。模块 B 的 RR 使用双向链表实现公平轮转，模块 C 的 Stride 使用斜堆按照 stride 选择进程。三者组合后，用户进程可以在时钟中断驱动下被抢占并重新排队。

### 3.2 功能逐步实现顺序

1. 先迁移并确认 Lab5 的进程、异常、内存和系统调用基线。
2. 再初始化 PCB 调度字段，并让时钟中断能够调用调度器节拍接口；这是所有调度算法共享的基础。
3. 然后实现 RR，验证运行队列、时间片递减和基本轮转。
4. 最后接入 Stride，通过优先级决定步长，验证不同优先级获得的 CPU 比例。
5. 最终由统筹成员在全部模块合入后进行 QEMU 和 grade 整机验收。本次成员 B 的 RR 实现尚未合入，因此最终整机验收暂不宣称完成。

---

## 四、实验内容与实现

### 功能模块一：调度器框架准备、代码更新与理解

**负责人：** 2411046-梁家瑞

#### 4.1 `alloc_proc` 的实现

Lab5 中 `alloc_proc` 已经初始化了 PCB 的通用字段、进程链表和哈希链表。Lab6 新增的字段必须在进程进入调度框架前处于确定状态：

```c
proc->rq = NULL;
list_init(&proc->run_link);
proc->time_slice = 0;
skew_heap_init(&proc->lab6_run_pool);
proc->lab6_stride = 0;
proc->lab6_priority = 1;
```

`rq == NULL` 表示新进程还没有进入任何运行队列；`run_link` 是 RR 链表节点，必须初始化后才能安全入队或出队；`time_slice == 0` 让 RR/Stride 的入队函数在第一次入队时按照队列最大时间片重置；`lab6_run_pool` 是 Stride 斜堆节点，必须初始化为空；`lab6_stride == 0` 是新进程的公平起点；`lab6_priority == 1` 避免未设置优先级时出现零优先级和除零问题。

虽然 `memset` 会将大多数字段置零，但显式初始化链表和斜堆节点更安全，也直接表达了调度器对这些字段的前置要求。

#### 4.2 `interrupt_handler` 的实现

在 `IRQ_S_TIMER` 分支中保留原有的三件事：设置下一次时钟事件、递增 `ticks`、按周期打印 tick。原来的直接赋值 `current->need_resched = 1` 改为：

```c
if (current != NULL) {
    sched_class_proc_tick(current);
}
```

这样中断处理函数不再写死某种调度算法。`sched_class_proc_tick` 对普通进程调用当前调度类的 `proc_tick`，由 RR 或 Stride 自己减少时间片并决定是否设置 `need_resched`；对 idle 进程则直接设置重调度标志。时钟中断的硬件事实和调度策略因此被分离。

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

Lab5 的运行队列主要是固定链表，Lab6 的 `run_queue` 同时包含 `run_list` 和 `lab6_run_pool`。RR 使用 `run_list`：入队到队尾、从队首取出，操作简单并能自然表达时间片轮转。Stride 使用 `lab6_run_pool`：把进程按 `lab6_stride` 组织成斜堆，堆顶就是当前 stride 最小的进程。

两种结构共存并不是同一个算法同时需要两种队列，而是为了让不同调度类复用相同的 `run_queue` 外壳。`proc_num`、`max_time_slice` 等通用字段由框架/算法共同维护，链表节点和斜堆节点则分别由对应算法使用。

#### 4.5 `sched_init`、`wakeup_proc`、`schedule` 的解耦

- `sched_init` 建立全局调度类指针 `sched_class` 和全局运行队列 `rq`，将其绑定到 `default_sched_class`，再调用该类的 `init`。
- `wakeup_proc` 只负责把进程状态改为 `PROC_RUNNABLE`、清零等待状态，并通过 `sched_class_enqueue` 入队，不直接操作 RR 链表或 Stride 斜堆。
- `schedule` 关中断保护调度临界区，清零当前进程的 `need_resched`；若当前进程仍可运行就入队，然后通过 `pick_next` 选择、`dequeue` 取出下一个进程，最后调用 `proc_run` 完成上下文切换。

因此调度框架只掌握流程，具体算法只掌握队列策略。

#### 4.6 从启动到调度器初始化

`kern_init` 依次初始化控制台、内存、中断和虚拟内存，然后调用 `sched_init()`，再调用 `proc_init()` 创建 `idleproc` 和 `initproc`，之后启动时钟并开启中断。`sched_init` 中将 `sched_class = &default_sched_class`，设置全局 `rq` 并调用 `default_sched_class.init(rq)`。后续若要使用 Stride，只需将绑定指针切换为 `stride_sched_class` 并保证相应实现已链接。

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
异常返回前检查 need_resched
      ├─ 0：恢复上下文并继续当前进程
      └─ 1：schedule()
              ↓
       清零 current->need_resched
              ↓
       当前可运行？→ enqueue(current)
              ↓
       pick_next() → dequeue(next)
              ↓
       proc_run(next) → 切换上下文/页表 → 新进程运行
```

`need_resched` 是“需要在安全时机重新调度”的延迟标志。中断处理期间不直接完成复杂上下文切换，而是在返回路径检查该标志；这样既避免在中断处理流程中嵌套调度，也允许主动 `yield` 和时间片耗尽复用同一条 `schedule` 路径。

#### 4.8 调度算法切换机制

切换算法的最小修改是：新增一个实现 `struct sched_class` 五个接口的源文件，在构建系统中加入该文件，并将 `sched_init` 中的 `sched_class` 指针绑定到新类。通用的 `wakeup_proc`、`schedule`、时钟中断转发和进程切换代码不需要理解算法细节。若要在运行期间动态切换，还需要处理旧队列中的进程迁移、节点格式、时间片和算法私有状态，当前实验的静态绑定不涉及这些复杂情况。

#### 4.9 行为规格（spec）

- `alloc_proc`：返回的 PCB 必须保留 Lab5 初始化语义；调度字段必须可安全入队、出队和比较；新进程不能提前属于任何运行队列。
- `interrupt_handler`：对 `IRQ_S_TIMER` 必须继续设置下一事件并递增 tick；`current != NULL` 时调用统一节拍接口；不能删除其他中断分支，也不能在此写死 RR 或 Stride。
- 框架分析：必须说明五个调度类接口、两种运行队列结构、初始化/唤醒/调度解耦、启动初始化链路、`need_resched` 流程和算法切换方法。

#### 4.10 最终提示词

本模块代码由本人根据实际代码和实验要求完成。AI 只用于阅读代码、检查报告结构和润色报告，不用于生成或修改代码。按 Lab0.5 四段式规范记录如下：

````markdown
[PROMPT]
任务：阅读 Lab6 工程和成员 A 负责的实验要求，按照实验报告模板检查并润色成员 A 报告的结构。报告覆盖 alloc_proc、interrupt_handler、调度器框架六项分析、实现迭代和验证边界。
操作要求：只检查代码理解和报告结构，不生成或修改实验代码；不改变本人提供的事实，不把待完成的成员 B RR 测试写成已通过。
输出要求：保持 Markdown 报告结构，补齐目的、环境、整体逻辑、模块实现、spec、测试边界、知识点和 AI 使用说明。

[RELY]
依赖实际工程中的 proc_struct、run_queue、sched_class、sched_init、wakeup_proc、schedule、interrupt_handler、tools/test_lab6.c 和本人执行的构建记录；信息不足处保留待验证说明。

[GUARANTEE]
必须保留并组织 alloc_proc、interrupt_handler、struct sched_class、struct run_queue、sched_init、wakeup_proc、schedule、need_resched、调度流程和算法切换章节。

[SPECIFICATION]
Pre-Condition：输入为本人完成的代码说明、真实工程接口和真实测试记录。
Post-Condition：报告结构完整，代码职责和调度流程准确，未虚构 RR、QEMU 或 grade 结果。
Case 1：缺少动态测试结果时明确标注“等待成员 B 合入后验证”。
Case 2：发现代码或字段说明与工程不一致时以工程真实定义为准并保留问题说明。
Requirements：AI 使用范围只能体现为阅读代码、检查报告结构和润色 Markdown 表达。
````

#### 4.11 实现迭代与问题解决

1. 初始骨架的 `alloc_proc` 只初始化 Lab5 字段，调度字段虽因 `memset` 为零，但 `run_link` 和 `lab6_run_pool` 没有显式初始化，存在后续链表/斜堆操作依赖未初始化节点的问题。解决方法是按结构体语义补齐 `list_init`、`skew_heap_init`、队列指针、时间片、stride 和默认优先级。
2. 初始 `interrupt_handler` 在时钟中断中直接设置 `need_resched`，无法让调度类消耗时间片。解决方法是保留时钟维护逻辑，将调度动作改为调用 `sched_class_proc_tick(current)`。
3. 第一次尝试构建时发现工作目录/WSL shell 未正确加载交叉工具链，重新使用登录 shell 后确认工具链可用；完整链接若仍因成员 B 的 `default_sched_class` 缺失停止，属于跨模块未合入，不归因于成员 A 的两个函数。

---

## 五、测试与验证

### 5.1 已完成

- `git diff --check` 应无格式错误；
- 已检查两个 `lab6 function1` 标注均替换为 `2411046`；
- `alloc_proc` 与 `interrupt_handler` 所在编译单元可独立参与工程编译；
- 静态核对 `IRQ_S_TIMER -> sched_class_proc_tick -> proc_tick -> need_resched -> schedule` 调用链。

### 5.2 当前集成边界

成员 B 的 `default_sched.c` 仍为骨架占位，因此当前分支暂不能完成完整链接、`make qemu` 和 `make grade`。成员 C 的 Stride 模块已有隔离验证记录；待成员 B 合入 RR 后，应由成员 A 统筹执行 RR 单元测试、Stride 单元测试、`priority` 用户程序和 `make grade`，再补充截图。

![Lab6 整机测试结果（待成员 B 合入后补充）](./images/lab6-full-test.png)

---

## 六、实验总结与收获

### 对操作系统的理解

本实验把原理课中的“调度策略”和“调度机制”拆成了可运行的接口。`schedule`、中断返回路径和 `proc_run` 属于机制，负责保证调度能安全发生；RR、Stride 属于策略，负责决定谁进入 CPU。函数指针调度类使两者之间形成稳定边界。

重要知识点包括：PCB 调度字段初始化、运行队列不变量、时间片与抢占、`need_resched` 延迟调度、关中断临界区、RR 的公平轮转、Stride 的优先级比例以及斜堆优先队列。实验中的 `run_queue` 是单核教学实现，真实操作系统还要处理多核负载均衡、CPU 亲和性、锁竞争和 TLB/缓存一致性。

OS 原理中本实验没有覆盖或没有完整实现的内容包括多级反馈队列、实时调度、SMP 负载均衡、优先级反转、调度组、CPU 亲和性和动态算法切换。

### AI 协作开发说明

AI 只用于阅读代码、检查报告结构和润色 Markdown 表达，没有用于生成或修改实验代码，也没有代替本人给出成员 B 的测试结论。

