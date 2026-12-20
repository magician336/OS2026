# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 7: 同步互斥 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-14（`lab7` 骨架导入、实验 2 至 6 代码迁移与分工确定）；三个功能模块、扩展练习与最终集成完成日期【待填写】 |

### 小组分工

练习如何分工？

本次 Lab 7 按小组轮换约定调整最终统筹职责：**最终集成联调、整机验收与报告汇总由 2411041-李培涛（成员 C）统筹负责**。此前的安排是 Lab 2 至 Lab 4 由成员 C 统筹，Lab 5 由成员 B 统筹，Lab 6 由成员 A 统筹，Lab 7 轮换到成员 C。

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2411046-梁家瑞（成员 A） | **功能模块一**：条件变量功能，实现 `kern/sync/monitor.c` 的 `cond_wait()` 与 `cond_signal()`；**扩展练习 Challenge 2**：参考 Linux 的 RCU（Read-Copy-Update，读-复制-更新）机制，在 uCore 中实现简化的 RCU 机制（选做） |
| 2412727-刘蔚霖（成员 B） | **功能模块二**：基于管程的哲学家就餐功能，实现 `kern/sync/check_sync.c` 的 `phi_test_condvar()`、`phi_take_forks_condvar()` 与 `phi_put_forks_condvar()`；**扩展练习 Challenge 1**：在 uCore 中实现简化的死锁和重入探测机制（选做） |
| 2411041-李培涛（成员 C，**本次最终统筹**） | **前期骨架初始化**：创建 `lab7` 分支、导入 `lab7_new` 骨架、迁移本组 Lab 2 至 Lab 6 已验收代码、起草报告与提示词骨架；**功能模块三**：内核同步基础设施（理解题）；**最终统筹与交付**：三个模块的接口集成、整机 `make qemu` 与 `make grade` 联调验收及截图采集、`report.md` 与 `prompt.md` 汇总与提交前检查 |

模块编号与成员的对应关系沿用 Lab 6：成员 A 负责模块一，成员 B 负责模块二，成员 C 负责模块三。两个扩展练习按内容分配：Challenge 1 的死锁探测作用在哲学家就餐这个多个线程竞争共享资源的场景上，交给负责功能模块二的成员 B；Challenge 2 要用信号量和等待队列来实现，交给负责功能模块一的成员 A。扩展练习是选做内容，小组可以协商调整。

实验报告如何分工？

各成员撰写本人负责模块的功能描述、四段式最终提示词（同时追加到 `prompt.md` 中本人名下的章节）、实现迭代过程和对应的问答；由本次最终统筹人**成员 C（2411041-李培涛）**在三个模块合入之后补全实验整体逻辑分析、整机测试与验证（含 `make qemu` 与 `make grade` 的截图）以及实验总结与收获，并完成提交前的核验。

**模块交接契约（重要）：**

- **文件级隔离**：成员 A 只修改 `kern/sync/monitor.c` 中 `//lab7 function1 YOUR CODE` 标注之后的内容；成员 B 只修改 `kern/sync/check_sync.c` 中 `//lab7 function2 YOUR CODE` 标注处。两人在自己完成的标注处按实验手册的要求把 `YOUR CODE` 替换为本人学号。其他文件由成员 C 在集成时处理。
- **三个哲学家函数的参数类型**：实验手册给出的签名是 `phi_test_condvar(i32_t i)`。本工程的 `libs/defs.h` 只定义了 `int32_t`，没有 `i32_t` 这个类型名。评分测试 `tools/test_lab7.h` 用 `typedef void (*test_lab7_phi_fn_t)(int32_t);` 定义的函数指针来调用这三个函数，所以参数类型要写成 `int32_t`。
- **三个哲学家函数的定义位置**：`check_sync.c` 中的 `philosopher_using_condvar()` 调用了 `phi_take_forks_condvar()` 与 `phi_put_forks_condvar()`，而这三个函数是 `static` 函数，必须先定义后使用。框架预留的位置是 `check_sync.c` 第 139 行的 `//lab7 function2 YOUR CODE`，它位于调用点之前。
- **评分注入脚本依赖的锚点**：`tools/inject.py` 要求 `check_sync.c` 中 `#include <assert.h>` 恰好出现一次，并按函数定义的写法定位 `check_sync()`；它还会在 `Makefile` 的 `KINCLUDE +=` 与 `KSRCDIR +=` 两个多行变量末尾各追加一行 `kern/test`。这几处保持框架现有写法。
- **`check_sync()` 需要有人调用**：评分脚本把两组测试的调用插入到 `check_sync()` 的开头，`tools/grade.sh` 再到 QEMU 的串口输出里查找 `[Test 1] Condition Variable: PASS` 与 `[Test 2] Philosopher Monitor: PASS` 两行。实验框架里没有任何地方调用 `check_sync()`，这个调用需要由集成负责人补上。
- **评分测试检查的内容**（来自 `tools/test_lab7.c`）：
  - 条件变量测试：对没有等待者的条件变量调用 `cond_signal()` 之后，`count`、`next_count`、`mutex.value`、`next.value`、条件变量信号量的 `value` 和等待队列都保持不变；两个线程先后进入 `cond_wait()` 之后 `cv.count` 等于 2；每调用一次 `cond_signal()`，`cv.count` 减 1，并且被唤醒的线程醒来时满足 `mutex.value == 0` 与 `next_count == 1`。
  - 哲学家测试：相邻的两个哲学家不能同时处于 `EATING` 状态；`phi_test_condvar()` 只在哲学家处于 `HUNGRY` 且左右两个邻居都不在 `EATING` 时把它置为 `EATING`；被阻塞的哲学家在自己的条件变量上的等待计数等于 1；`phi_put_forks_condvar()` 执行之后，左右两个处于 `HUNGRY` 的邻居都进入 `EATING`。
- **评分构建下的时钟中断**：`tools/grade.sh` 用 `DEFS+=-DDEBUG_GRADE` 编译，并给 QEMU 限定 40 秒。迁移后的时钟中断分支在评分构建下不会停机，`print_ticks()` 只打印一行（本组在 Lab 6 已经去掉了评分构建下调用 `panic` 的分支）。在 2026-12-14 的实测中，评分构建的内核运行完 `priority` 用户程序后进入内核监视器并停在那里，直到超时。

---

## 一、实验目的

1. 理解操作系统的同步互斥的设计与实现。
2. 理解同步互斥的底层支撑技术：禁用中断、定时器、等待队列。
3. 在 uCore 中理解信号量（semaphore）机制的具体实现。
4. 理解管程（monitor）机制，在 uCore 内核中增加基于管程的条件变量（condition variable）的支持。
5. 了解经典的进程同步问题，并能使用同步机制解决进程同步问题。
6. 延续 AI 辅助系统开发实践，按四段式结构规范编写提示词，并如实记录迭代排错的过程和验证的范围。

---

## 二、实验环境

你们使用的 AI 工具

| 成员 | 环境与工具 | AI 编程工具 | 底层模型 | 备注 |
|------|------------|------------|----------|------|
| 2411046-梁家瑞（成员 A） | 未使用 AI 编程工具 | 仅用于阅读代码与润色报告结构 | 负责功能模块一与 Challenge 2 |
| 2412727-刘蔚霖（成员 B） | macOS、Docker Ubuntu 24.04.5（aarch64）、RISC-V GCC 13.2.0、GNU Make 4.3、QEMU 4.1.1 | Codex | GPT-6.3 Astra | 功能模块二、Challenge 1 与隔离联调 |
| 2411041-李培涛（成员 C，最终统筹） | Windows 11 + WSL2（Fedora Linux 44）、`riscv64-unknown-elf-gcc`（xPack 15.2.0）、`riscv64-unknown-elf-ld`（GNU ld 2.45）、QEMU 4.1.1 | ZCode | GLM-5.4 | 完成骨架搭建、实验 2 至 6 代码迁移、分工与隔离副本验证 |

代码目录：`code/labcodes/lab7/lab7_new`，目标架构 RISC-V 64（Sv39 分页）。

**说明：**

- **AI 编程工具**：指具体使用的终端工具、编辑器插件、桌面应用或浏览器界面。
- **底层模型**：指该工具使用的大语言模型及版本。
- **编译参数**：xPack 的 GCC 15.2 要求显式声明 CSR 扩展，所以在本机编译时向 `make` 传入 `DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`。QEMU 4.1.1 与工具链不在默认的 PATH 中，需要先加上它们所在的目录。

---

## 三、实验整体逻辑分析

### 2.1 本章节的逻辑主线

【待最终统筹人成员 C 在三个模块集成后，用自己的话补全。实验手册给出的主线是：本实验围绕“同步原语、条件变量与管程、经典同步问题”三条线展开；执行关系是哲学家线程、管程、条件变量、信号量、等待队列、进程睡眠与唤醒、进程调度；其中等待队列、信号量和调度机制由实验框架提供。】

### 2.2 功能的逐步实现

【待最终统筹人成员 C 补全：说明为什么先实现条件变量（功能模块一），再在条件变量之上实现基于管程的哲学家就餐（功能模块二），以及理解等待队列、信号量与调度之间的关系（功能模块三）对前两个模块有什么作用。】

---

## 四、实验内容与实现

### 前置工作：骨架搭建与实验 2 至 6 代码迁移

**负责人：** 2411041-李培涛（成员 C）

#### 分支与骨架

1. 从 `lab6` 分支的最新提交创建 `lab7` 分支。
2. 把课程提供的 `lab7_new` 框架导入到 `code/labcodes/lab7/lab7_new`，共 111 个文件。框架包里还附带了上游“实验五”的一份说明笔记（文件名 `lab5.md`），它与本实验无关，也不属于源码或构建脚本，没有纳入。

#### 迁移来源与方法

迁移的来源是 `lab6` 分支上已经通过整机验收的 `code/labcodes/lab6/lab6_new`。迁移的方法是三方合并：以 `lab6` 原始框架为共同祖先，本组在 Lab 6 结束时的代码为一方，`lab7` 框架为另一方，用 `git merge-file` 逐个文件合并。两方改在不同位置的改动自动合并，改在同一位置的按“保留本组实现、标注行采用 `lab7` 框架的写法”处理。合并后 111 个文件的归属如下：

| 归属 | 文件数 | 说明 |
|------|--------|------|
| 与 `lab7` 原始框架逐字节相同 | 96 | 框架文件原样保留，其中 12 个是 Lab 7 新增的（`kern/sync/` 下的 `check_sync.c`、`monitor.[ch]`、`sem.[ch]`、`wait.[ch]`，`tools/test_lab7.[ch]`，`user/sleep.c`、`user/sleepkill.c`，`kern/debug/stab.h`） |
| 与 Lab 6 最终代码逐字节相同 | 3 | `kern/mm/kmalloc.c`、`kern/schedule/default_sched.c`、`user/divzero.c` |
| 两方都改过，合并或适配后得到 | 12 | 见下表 |

| 合并或适配的文件 | 处理 |
|------|------|
| `kern/mm/default_pmm.c` | 在 `//lab2` 标注处保留本组的 First-Fit 分配器实现；`basic_check()`、`default_check()` 采用 `lab7` 框架的写法 |
| `kern/mm/pmm.c` | 在 `//lab2`、`//LAB4`、`//LAB5` 标注处保留 `page_init()`、`page_insert()`、`page_remove()`、`copy_range()` 的实现；`exit_range()` 保留 Lab 5 修复后的版本（检查整张中间页目录为空才释放它） |
| `kern/mm/vmm.c` | 在 `// LAB5` 标注处保留 `dup_mmap()`；`mm_create()` 按 `lab7` 框架改用信号量 `mm_sem` |
| `kern/process/proc.c` | 保留 Lab 4 至 Lab 6 的全部实现（`copy_thread`、`proc_run`、`cpu_idle`、`alloc_proc`、`do_fork`、`do_wait`、`load_icode`、`do_execve`、`kernel_execve`、`do_exit`、`do_yield`、`do_kill`、`init_main`、`proc_init` 等）；带上 `lab7` 框架新增的 `do_sleep()` |
| `kern/process/switch.S` | 在 `// LAB4` 标注处保留 `switch_to` |
| `kern/schedule/sched.c` | 保留 `lab7` 框架的定时器链表（`add_timer`、`del_timer`、`run_timer_list`）；在 `// LAB4` 标注处保留与调度策略解耦的 `schedule()` |
| `kern/schedule/default_sched_stride.c` | 采用成员 C 在 Lab 6 提交的 Stride 调度器版本，不依赖 Lab 6 对照实验新增的 `stride_list` 字段 |
| `kern/syscall/syscall.c` | 在 `// LAB5` 标注处保留 9 个 `sys_*` 函数与 `syscall()`；`sys_sleep` 与分发表采用 `lab7` 框架的版本 |
| `kern/trap/trapentry.S` | 在 `#lab3` 与 `#lab5` 标注处保留 `__alltraps` 的入口代码和 `RESTORE_ALL` |
| `kern/trap/trap.c` | 在 `// lab3` 与 `// LAB5` 标注处保留 `interrupt_handler()` 与 `exception_handler()`；`TICK_NUM` 采用 `lab7` 框架的值 2 |
| `kern/init/init.c` | 见下面“四处修改”的第 2 项 |
| `Makefile` | 见下面“四处修改”的第 1 项 |

`default_sched_stride.c` 没有采用 `lab6` 分支上的最终版本，原因如下：`lab6` 的最终版本在 Lab 6 的对照实验中改成了用运行期字段 `rq->stride_list` 在斜堆和链表两种存储之间切换，并多导出了一个 `stride_list_sched_class`；这些内容依赖 `lab6` 分支对 `kern/schedule/sched.h` 的扩展，而 `lab7` 框架的 `sched.h` 没有这些字段。成员 C 提交的版本用编译期宏 `USE_SKEW_HEAP` 做同样的切换，可以自包含地编译。

#### 为适配 `lab7` 框架所做的四处修改

| 序号 | 文件 | 修改 | 原因 |
|------|------|------|------|
| 1 | `Makefile`（链接内核的那一行） | `--format=default` 改为 `--format=elf64-littleriscv` | 本机的 GNU ld 2.45 不接受 `--format=default`；这个写法在 Lab 6 已经在小组的两种工具链上验证过 |
| 2 | `kern/init/init.c` | 加上 `#include <sched.h>` | `kern_init()` 调用了 `sched_init()`；GCC 15.2 把隐式函数声明当作错误 |
| 3 | `kern/trap/trap.c` 的 `IRQ_S_TIMER` 分支 | `sched_class_proc_tick(current)` 改为 `run_timer_list()` | 实验手册要求在时钟中断的处理中接入定时器；`lab7` 框架把 `sched_class_proc_tick` 改成了 `sched.c` 的私有函数，并新增了公开函数 `run_timer_list()`，它先推进定时器链表，再调用 `sched_class_proc_tick` |
| 4 | `kern/process/proc.c` 的 `alloc_proc()` | 删去 `proc->vruntime = 0;` | `vruntime` 是 Lab 6 的 CFS 调度器在 `proc.h` 中新增的字段，`lab7` 框架的 `proc.h` 没有它 |

#### 没有带入的 Lab 6 专属内容

以下内容是 Lab 6 的扩展练习和对照实验的产物，Lab 7 的框架不使用它们，所以没有迁移：`Makefile` 中的 `LAB6_SCHED` 调度器选择机制与 `sched-benchmark` 目标、`kern/schedule/default_sched_cfs.c`、`tools/sched_benchmark.c`、`tools/time_priority.py`、`tools/test_lab6.[ch]`，以及 `kern/debug/Makefile` 和 `kern/process/tools/` 这两个重复的工具目录。`kern/schedule/sched.h` 与 `kern/schedule/default_sched.h` 采用 `lab7` 框架的版本，不包含 `stride_list`、`min_vruntime`、`queued_weight` 这三个运行队列字段和新增的几个调度类声明。

#### 与 `lab5` 分支最新代码的已知差异

`lab5` 分支在 2026-12-01 之后又推送了三项更新：写时复制（Copy-On-Write）、用户页表查看（`sys_pgdir` 的实现）、执行 `exec` 前先释放旧的进程映像。`lab6` 分支上的代码是在这三项更新之前迁入的，没有包含它们。本次迁移以 `lab6` 分支通过整机验收的代码为准，没有合入这三项更新。是否把这三项更新补充到 Lab 7 的代码中，【待小组讨论后决定】。

#### 验证记录（2026-12-14）

为避免在交付目录里留下构建产物，下面的验证都在一个与交付目录内容相同的隔离副本中进行。

**1. 编译单元检查。** 执行 `make -k DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"`，此时两个练习的标注处保持为空。结果：`kern`、`libs`、`user` 下的 58 个编译单元中，57 个生成了目标文件；唯一失败的是 `kern/sync/check_sync.c`，编译器在第 151 行和第 155 行报告 `phi_take_forks_condvar` 与 `phi_put_forks_condvar` 没有声明。这是功能模块二尚未实现造成的，属于预期结果。迁移进来的文件没有错误，也没有警告。编译器报告的其余警告都来自 `lab7` 框架自带的代码：`kern/sync/monitor.h` 的头文件保护宏前后拼写不一致（`__KERN_SYNC_MONITOR_CONDVAR_H__` 与 `__KERN_SYNC_MOINTOR_CONDVAR_H__`），`check_sync.c` 中指针与整数互转，`user/testbss.c` 的数组下标越界。

**2. 启动验证。** 只在隔离副本中，给 `monitor.c` 的 `cond_wait()`、`cond_signal()` 和 `check_sync.c` 的三个哲学家函数各加入一个“一被调用就执行 `panic`”的占位函数，使工程可以链接；这些占位函数没有写入交付目录。然后用 QEMU 4.1.1 启动，命令与 `make qemu` 的参数相同，只是把串口输出写入文件：

```sh
make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"
make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64" build-sleep
make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64" build-sleepkill
qemu-system-riscv64 -machine virt -nographic -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    -serial file:串口输出文件 -monitor none -no-reboot
```

三次运行的结果如下。三次都打印了 `sched class: RR_scheduler`，都以退出码 0 结束，输出中没有任何 `panic` 或断言失败。

| 装载的用户程序 | 运行时长 | 关键输出 | 说明 |
|------|------|------|------|
| `sleep` | 10 秒 | `sleep 10 x 100 slices.`、`use 10000 msecs.`、`sleep pass.` | 子进程睡眠 10 次，每次 100 个时钟节拍。时钟每 10 毫秒一个节拍，10 次乘以 100 个节拍正好是 10000 毫秒，说明 `do_sleep()`、定时器链表的推进和到期唤醒都正确 |
| `sleepkill` | 1 秒 | `sleepkill pass.` | 父进程用 `kill` 终止了一个睡在定时器上的子进程 |
| `priority`（默认） | 10 秒 | 五个子进程的 `time 10010`、`stride sched correct result: 1 1 1 1 1` | 在 Round Robin 调度下五个进程平均分配 CPU 时间 |

三次运行都以 `all user-mode processes have quit.` 和 `init check memory pass.` 结束，这是 `init_main()` 中的检查，说明进程全部退出后空闲页数和已分配的内核内存都恢复到了启动用户程序之前的状态。内核随后关机。由于 `lab7` 框架中 `TICK_NUM` 的值是 2，时钟中断每 2 个节拍打印一行 `2 ticks`，所以 10 秒的运行各打印了 500 行。

**3. 评分构建下的观察。** 用 `DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64 -DDEBUG_GRADE"` 编译并启动（没有运行评分注入脚本）。内核运行完 `priority` 用户程序、通过内存检查之后，进入内核监视器并停在提示符 `K> ` 上，直到外部超时结束。这与上面“模块交接契约”中关于评分构建下时钟中断的说明一致。

**4. 没有执行的验证。** `make grade` 需要功能模块一和功能模块二完成后才有意义，本次没有运行。

---

### 功能模块一：条件变量功能

**负责人：** 2411046-梁家瑞（成员 A）

#### 模块功能描述

**需要实现/修改的函数：**

```c
void cond_wait(condvar_t *cvp);    // kern/sync/monitor.c，标注 //lab7 function1 YOUR CODE
void cond_signal(condvar_t *cvp);  // kern/sync/monitor.c，标注 //lab7 function1 YOUR CODE
```

**功能说明：**

这个模块在已经实现的管程和内核信号量的基础上提供条件变量同步机制，使多个内核线程能够围绕某个共享条件进行等待和通知。`cond_wait()` 使当前正在管程中执行、但暂时不能继续执行的线程进入指定条件变量的等待状态，并在被唤醒之后重新获得管程的互斥访问权；`cond_signal()` 向指定条件变量上的等待线程发送一次通知，存在等待者时至多唤醒一个，不存在等待者时保持系统状态不变。条件变量本身不提供互斥保护，它的使用建立在管程互斥访问的基础上。相关的数据结构 `condvar_t`、`monitor_t`，以及 `monitor_init()`、`monitor_free()`，由 `kern/sync/monitor.h` 与 `kern/sync/monitor.c` 的框架部分提供。

#### 最终提示词

本次 AI 只用于阅读同步模块的已有代码、核对实验要求与润色报告结构，没有让 AI 生成或修改内核代码。最终采用的四段式提示如下：

````markdown
[PROMPT]
请阅读本实验已有的 kern/sync/monitor.c、monitor.h、sem.c、wait.c，以及实验报告模板。只分析条件变量模块的代码逻辑和报告组织方式，不生成、不修改任何代码。

[RELY]
分析只能依据上述源文件、评分测试中的条件变量检查，以及实验报告模板；需要明确指出 cond_wait、cond_signal 与 monitor_t、condvar_t、semaphore_t 的关系。

[GUARANTEE]
不得虚构测试结果、不得把成员 B/C 的实现写成成员 A 的工作、不得声称 AI 生成了代码。报告内容要区分已验证内容、成员交接边界和未接入框架的 Challenge 2 设计。

[SPECIFICATION]
请按“实验目的—整体逻辑—核心函数—执行流程—测试边界—操作系统原理—Challenge 2 设计—总结”的顺序给出报告结构建议，并检查术语、函数名和 semaphore/condition variable 的语义是否准确。
````

#### 实现迭代过程

本模块没有使用 AI 生成代码。实现时依据 `monitor.h` 中给出的管程伪代码，手工把条件变量操作映射到已有的 `up()`、`down()` 语义：等待者先登记并释放管程，再阻塞在条件变量信号量上；通知者只有在确有等待者时才唤醒一个等待者，并通过 `next` 信号量让出管程。

AI 协作只用于阅读已有的 `sem.c`、`wait.c` 和 `monitor.h`，以及检查报告结构。阅读过程中确认了两个容易出错的边界：`cond_signal()` 在 `count == 0` 时不能改变任何信号量状态；`cond_wait()` 必须先增加等待计数，再释放 `mutex` 或交给 `next`，最后在醒来后减少等待计数。报告中的测试结论只写入已实际完成的单文件编译结果，未把成员 B 未完成导致的整工程失败写成模块 A 的通过结果。

实现结果：`cond_wait()` 与 `cond_signal()` 已填写在 `kern/sync/monitor.c` 的 `//lab7 function1 2411046` 标注处，成员 A 修改的 `monitor.c` 单独编译通过。

---

### 功能模块二：基于管程的哲学家就餐功能

**负责人：** 2412727-刘蔚霖（成员 B）

#### 模块功能描述

[哲学家就餐实现](../code/labcodes/lab7/lab7_new/kern/sync/check_sync.c)位于 `//lab7 function2 2412727`。三个函数均以 `static void` 定义，参数为 `int32_t i`，与 `tools/test_lab7.h` 的回调类型一致。五个哲学家围成一圈，0 号的左邻是 4 号，右邻是 1 号。

| 函数 | 在管程中做什么 | 返回时的状态 |
|---|---|---|
| `phi_take_forks_condvar` | 通过带探测的 `down(&mtp->mutex)` 进入管程，登记为 `HUNGRY`，调用 `phi_test_condvar(i)`。条件未满足时在自己的 `cv[i]` 上阻塞。 | 自己已获两把叉子，状态为 `EATING`，管程已交出。 |
| `phi_test_condvar` | 调用者已经持有管程。只有本人为 `HUNGRY` 且左右邻居均未进餐，才置为 `EATING`。有等待者时再通知 `cv[i]`。 | 条件不满足时保持原状。成功时，状态记录的两把叉子已一起分配。 |
| `phi_put_forks_condvar` | 进入管程后将自己置为 `THINKING`，依次检查左邻和右邻。 | 自己的两把叉子已释放，两侧符合条件的等待者都得到机会。 |

**为什么要先改状态再通知？** 假设 0 号在进餐，4 号和 1 号都在等它放叉子。0 号先改为 `THINKING`，再检查 4 号。如果 3 号空闲，0 号把 4 号改为 `EATING`，然后通知它。按本组的 Hoare 管程语义，0 号会在 `next` 上等待，4 号从 `cond_wait` 返回时已拥有管程。4 号退出时通过 `up(&mtp->next)` 交还执行权，0 号便能继续检查 1 号。如果 2 号也空闲，1 号和 4 号可以同时进餐。没有通知者等待时，`phi_leave_monitor` 才释放入口 `mutex`。

**互斥和进展。** 唯一能写入 `EATING` 的位置在管程内检查左右邻居，因此相邻两人不能同时占用同一把叉子。饥饿者要么一次获得两把叉子，要么放开管程、空手睡眠，消除了各拿一把再循环等待的情形。实际进餐的 `do_sleep` 在管程外进行。实验没有按等待时长排队，有限次压力测试通过也不能证明任意调度下都不会饥饿。

#### 四段式实现规格与提示词设计

把分工表中的任务按以下四段整理。先固定已有接口和队列交接规则，再用可观察的状态约束实现与验证。

```text
[PROMPT]
完成成员 B 的管程版哲学家就餐和 Challenge 1，解释关键状态变化，并用实际内核线程验证。

[RELY]
沿用 check_sync.c 的 N、LEFT、RIGHT、state_condvar、mtp 和每人一个的 cv[i]。
使用成员 A 的 cond_wait / cond_signal 以及框架的 down / up、等待队列和 kmonitor。
回调参数以 tools/test_lab7.h 中的 int32_t 为准。

[GUARANTEE]
保留评分注入锚点和已有的两轮哲学家测试。相邻线程不得同时进餐，缺叉时阻塞。
在独立副本完成启动联调。故障用例只能在专用测试内核中触发。

[SPECIFICATION]
在标注处先定义 test、take、put。管程内检查双方邻居，先授权后通知，离开时优先交还 next。
探测受监视互斥区的循环等待、同线程重复进入和跨线程重叠，异常时打印 PID、资源及持有者后进入调试监视器。
核对课程两项评分、每个线程的四轮进餐和退出、正常竞争及三种故障。
```

#### 实现迭代与局部验证

1. **基线排查。** 在 `6ec7423` 上，GCC 13.2 报出拿叉与放叉函数的隐式声明警告。原启动路径没有引用 `check_sync`，链接器可以回收未引用的代码段，生成镜像并不能证明这两个函数已实现。将三个定义放在首次调用前，重新编译后两条隐式声明警告消失。
2. **检查管程交接。** 信号量版可以先发放一个许可，随后再执行 `down`。本组条件变量没有等待者时不会保存信号。因此拿叉时先检查状态，已获准就直接离开。交接时同步更新探测器记录，避免把合法的通知与接手误报为两个线程重叠。
3. **区分入口与实现。** 2026-12-20 在成员 B 提交前，用同一份模块代码和课程评分脚本做了以下对照。原入口能运行用户程序并通过内存检查，但串口中没有两项同步测试的输出。按组内分工，正式调用位置由成员 C 集成时确定。

| 运行方式 | 条件变量 | 哲学家管程 | 结果 |
|---|---|---|---|
| 保留分支原有启动流程直接执行 `make grade` | 未执行 | 未执行 | 脚本输出 `0/100` |
| 仅在临时副本的 `init_main` 中，于内存快照之后、创建 `user_main` 之前调用 `check_sync()`，再执行 `make grade` | 50/50 | 50/50 | 脚本输出 `100/100` |

课程测试二覆盖错误状态拒绝、无竞争拿放、左右邻居分别阻塞、放叉后同时允许两邻居进餐，以及 5 个工作线程和 1 个观察线程的压力测试。另一次普通 QEMU 启动逐人核对两轮原有测试，信号量版和管程版各有 5 个线程，每人进餐 4 次，每版各有 5 条退出记录，最后打印 `init check memory pass.`。

在含有 RISC-V 工具链和 `qemu-system-riscv64` 的 Linux 环境执行下列命令。脚本自动复制源码、在副本中补齐缺失的测试入口，并依次运行课程评分、正常竞争、两版哲学家和 Challenge 1 的故障用例。课程评分脚本直接从 `PATH` 查找 QEMU。

```sh
cd code/labcodes/lab7/lab7_new
GCCPREFIX=riscv64-unknown-elf- python3 tools/check_member_b.py
```

---

### 功能模块三：内核同步基础设施（理解题）

**负责人：** 2411041-李培涛（成员 C）

阅读实验框架提供的信号量和等待队列相关代码（`kern/sync/sem.c`、`kern/sync/wait.c`、`kern/sync/sync.h`、`kern/schedule/sched.c`）。假设线程 A 执行 `down(&sem)` 时信号量资源不可用，线程 A 因此进入等待状态；随后线程 B 执行 `up(&sem)`。请分析这一过程中：

1. `semaphore_t` 在其中承担什么作用？
2. `wait_queue_t` 在其中承担什么作用？
3. `down()` 为什么可能导致线程阻塞？
4. `up()` 为什么可能导致等待线程被唤醒？
5. 被唤醒的线程为什么还需要经过调度才能继续运行？

【待成员 C 作答。要求：本题不修改实验框架代码。重点说明信号量、等待队列、线程唤醒和调度之间的关系，并根据 `sem_init()`、`up()`、`down()`、`try_down()`、`wait_queue_init()`、`wait_current_set()`、`wakeup_wait()`、`wakeup_first()` 这些接口，解释一次线程从阻塞到重新获得 CPU 的完整过程。】

---

### 扩展练习 Challenge 1：在 uCore 中实现简化的死锁和重入探测机制

**负责人：** 2412727-刘蔚霖（成员 B，选做）

在 uCore 下实现一种探测机制，能够在多进程或多线程运行同步互斥问题时，动态判断当前系统是否出现了死锁产生的必要条件，是否产生了多个进程进入临界区的情况。如果发现，让系统进入 monitor 状态，并打印出探测信息。

#### 监视对象与判定方法

[探测器](../code/labcodes/lab7/lab7_new/kern/sync/sync_watch.c)给每个受监视的互斥区分配一份 [sync_watch_t](../code/labcodes/lab7/lab7_new/kern/sync/sync_watch.h)。`owner` 保存持有者的 PID，0 表示无人持有。`waiting[pid]` 指向该线程正在申请的独占资源。哲学家代码监视管程内更新共享状态的区间；互不相邻的哲学家可以在管程外同时进餐。

- **循环等待。** 申请独占资源前，如果许可已用完，就登记等待边，再沿“资源 → 持有者 → 持有者正在申请的资源”追踪。遇到空闲资源或没有继续等待的持有者，就按原有信号量语义阻塞。若回到申请者，最后一条申请将闭合等待环，在真正睡眠前报告整条链。独占资源满足互斥，资源由持有者主动释放，环上的每个线程都持有一项资源并请求另一项，因而四个死锁必要条件同时出现。
- **重入与重叠。** 当前线程再次申请自己持有的非递归互斥区，在 `down` 前报告 `reentry`。如果不同线程实际通过了入口，但原持有者还在临界区，报告 `overlap`。普通竞争者在申请时看到别的持有者，仍可等待正常释放。
- **交接和诊断。** `down` 返回时清除等待边。执行 `cond_wait` 或真正唤醒等待者的 `cond_signal` 前撤销当前持有记录，返回后登记新持有者。探测到异常时打印原因、PID、资源名和持有者，循环等待还会打印每条边，随后调用 `kmonitor(NULL)`。本组内核的 `panic` 会先关机，因此这里直接进入调试监视器。

本实现面向单核 uCore，更新和遍历记录时保存并关闭本地中断，阻塞交给原有信号量。每个 PID 最多一条等待边，追踪长度为 k 的等待链需 O(k) 时间。探测范围限于接入接口的独占资源。多实例资源、一般条件谓词和跨核等待都超出这个模型。

#### QEMU 用例与实测

[测试内核代码](../code/labcodes/lab7/lab7_new/tools/test_sync_watch.c)由[复验脚本](../code/labcodes/lab7/lab7_new/tools/check_member_b.py)复制进临时构建目录。正常用例检查资源归还，三种故障分别启动独立镜像。脚本检查诊断文字、内核监视器欢迎信息和 `K>` 提示符后结束对应的 QEMU 进程。

| 用例 | 线程操作 | 实测 |
|---|---|---|
| 普通竞争 | 父线程持 A，子线程持 B 并等待 A。父线程释放 A，随后回收子线程。 | 两个资源的持有者归零，两个许可均恢复为 1，输出 `contention resolved`。 |
| 循环等待 | 在相同起点，父线程继续申请 B。 | 打印下方两条等待边，进入 `K>`。 |
| 重入 | PID 1 持 A 后再次申请 A。 | `reentry: pid=1 resource=fork-A owner=1`，进入 `K>`。 |
| 跨线程重叠 | 故意给同一互斥区两个许可，PID 1 尚未离开时 PID 2 也通过入口。 | `overlap: pid=2 resource=fork-A owner=1`，进入 `K>`。 |

循环等待场景的串口节选如下。

```text
[sync-watch] circular wait: pid=1 resource=fork-B owner=2
  pid 1 waits for fork-B held by pid 2
  pid 2 waits for fork-A held by pid 1
Welcome to the kernel debug monitor!!
Type 'help' for a list of commands.
K>
```

---

### 扩展练习 Challenge 2：参考 Linux 的 RCU 机制，在 uCore 中实现简化的 RCU 机制

**负责人：** 2411046-梁家瑞（成员 A，选做）

在 uCore 下实现 Linux 的 RCU 同步互斥机制的简化版本，要求有实验报告说明设计思路，并提供测试用例。

#### 设计思路

RCU（Read-Copy-Update）适合“读多写少”的共享数据：读者进入读侧临界区时只增加读者计数，不取得写锁；写者复制旧对象，在副本上完成修改后发布新指针；旧对象不能立即释放，必须等待已经进入读侧临界区的读者全部退出，这个等待过程称为宽限期（grace period）。

在 uCore 中实现简化版本时，可以设计 `rcu_read_lock()`、`rcu_read_unlock()`、`rcu_assign_pointer()` 和 `synchronize_rcu()` 四个接口。读者计数使用原子操作；发布指针使用临界区保护；`synchronize_rcu()` 记录调用时的活跃读者数并等待其归零，然后再允许回收旧副本。为了避免在本实验未提供的内存回收器、并发原子原语和构建入口上扩展文件，Challenge 2 仅完成设计说明和测试方案，没有把未被框架引用的伪接口冒充为已集成代码。

建议测试覆盖：

1. 没有读者时，写者更新后旧副本可以在宽限期结束后回收。
2. 一个读者持有旧副本时，写者发布新副本，但旧副本不能提前释放。
3. 多个读者重叠进入和退出时，写者必须等待最后一个旧读者离开。
4. 新读者只能看到旧版本或已发布的新版本，不能读到半更新对象。
5. 连续两次更新不会把已经发布的新对象错误地回收。

---

## 五、测试与验证

骨架阶段的验证（编译单元检查、隔离副本启动验证、评分构建下的观察）记录在“四、实验内容与实现”的“前置工作”一节中。

**整机测试：**

- 【待成员 C 在三个模块集成后补充：`make qemu` 的编译与运行输出截图，包括哲学家就餐的运行结果。】
- 【待成员 C 补充：`make grade` 的评分结果截图，两行 `PASS` 与 `Total Score`。】

截图保存到 `report/images/` 之后，在这一节用相对路径引用，例如 `![测试结果截图](./images/test_result.png)`。

---

## 六、实验总结与收获

### 对操作系统的理解

1. 【待补充：列出本实验中重要的知识点，以及与对应的操作系统原理中的知识点，并简要说明二者的含义、关系和差异。】
2. 【待补充：列出操作系统原理中很重要、但在本实验中没有对应上的知识点。】

### AI 协作开发的经验

【待各成员补充：写出在与 AI 协作过程中实际收获的经验或者感悟。】

---
