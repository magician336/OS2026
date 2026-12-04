# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 5: 用户程序 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-01（成员模块集成与整机验收） |

### 小组分工

| 成员 | 负责的练习与交付 |
|------|------------------|
| 2411046-梁家瑞（成员 A） | 模块三的用户进程复制，含 `copy_range`、`dup_mmap`、`copy_mm`、`do_fork`。Challenge 1 完成 COW 机制设计，Challenge 2 分析用户程序预加载。 |
| 2412727-刘蔚霖（成员 B） | 模块二的首个用户进程创建、ELF 装载与子进程回收。完成双 GDB 调试、全组联调、整机验收与报告汇总，在集成阶段补齐 COW 编码与回归验证。 |
| 2411041-李培涛（成员 C） | 导入 Lab5 骨架，迁移 Lab2 至 Lab4 基线，扩充 `RESTORE_ALL`。完成模块一的系统调用分发和模块四的退出、让出 CPU 与终止进程。 |

---

## 一、实验目的

1. 理解用户态进程与内核线程的本质区别，掌握第一个用户进程从内核态创建、ELF 装载并首次通过 `sret` 切换进入 U 态的完整启动链。
2. 理解 RISC-V 用户态系统调用框架（用户态封装 -> `ecall` 陷入 -> `SAVE_ALL` 切内核栈 -> `exception_handler` -> `syscall` 分发 -> `RESTORE_ALL` 恢复用户栈与 `sscratch` -> `sret` 返回）。
3. 掌握用户进程管理的核心系统调用语义与内核实现，包括 `sys_fork`、`sys_exec`、`sys_exit`、`sys_wait`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir`，理解进程地址空间复制、孤儿进程过继与僵尸回收闭环。
4. 延续 AI 辅助系统开发实践，按四段式记录提示词，用代码、断点记录和测试输出核对实现。

---

## 二、实验环境

| 成员 | 环境与工具 | AI 编程工具 | 底层模型 | 备注 |
|------|------------|------------|----------|------|
| 2411046-梁家瑞（成员 A） | Windows 11 + WSL、`riscv64-unknown-elf-gcc`、GNU Make、Git | Codex | GPT-5 | 模块三、COW 设计与用户程序预加载分析 |
| 2412727-刘蔚霖（成员 B，最终统筹） | macOS（Apple Silicon）+ Docker Ubuntu 24.04/aarch64、RISC-V GCC 13.2.0、GNU Make 4.3、QEMU 4.1.1、双 GDB 15.1 | Codex | GPT-6 | 完成模块二、双 GDB 与整机集成验收 |
| 2411041-李培涛（成员 C） | Windows 11 + WSL、`riscv64-unknown-elf-gcc` (xPack 15.2.0)、`riscv64-unknown-elf-ld` (GNU ld 2.45)、QEMU 4.1.1 | Antigravity | Gemini 4 | 完成骨架搭建、lab2/3/4 迁移与模块一/四实现及隔离验证 |

代码目录：`code/labcodes/lab5/lab5_new`，目标架构 RISC-V 64（Sv39 分页）。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

`proc_init` 创建 `idleproc` 和 `initproc`。调度到 `initproc` 后，它创建 `user_main` 内核线程。线程通过 `kernel_execve` 加载链接进内核的用户 ELF，经 `forkrets → __trapret → sret` 进入 U 态。用户程序通过 `ecall` 请求服务，陷入时 `SAVE_ALL` 借助 `sscratch` 切回该进程的内核栈。系统调用号来自 `a0`，返回值也写回 `a0`，`RESTORE_ALL` 恢复用户上下文之后继续执行。

`fork` 为子进程建立独立的用户映射并复制上下文，父进程得到子 PID，子进程得到 0。时钟中断和 `yield` 提供重新调度的时机，`kill` 标记退出并在需要时唤醒等待中的进程。`do_exit` 释放地址空间、留下退出码并过继孤儿，`do_wait` 才能安全地回收离开 CPU 的子进程内核栈和 PCB。最终由 `initproc` 收完所有后代并核对资源。

### 3.2 功能的逐步实现

1. 先确立 `SAVE_ALL` 与 `RESTORE_ALL` 的双栈约定，并核对用户封装、Trap 和分发的寄存器 ABI。首个用户程序和后续系统调用共用同一套返回路径。
2. 复用 Lab4 的内核线程创建路径，打通 `user_main → load_icode`。ELF 入口、用户栈和 `sstatus.SPP` 配齐后，用 `hello` 验证首次进入 U 态及系统调用往返。
3. 接入 `copy_mm`、`dup_mmap` 和 `copy_range`，让父子进程使用独立页表，并在写入时分离共享的数据页。再把 `do_wait` 与 `do_exit`、`do_kill` 的唤醒、过继和资源回收衔接起来。
4. 用整机评分和退出后的空闲页数、SLOB 活跃块字节数验证回收。大 BSS 跨多个叶页表，批量 fork 会扩展 SLOB，二者能检验单次 `hello` 启停覆盖不到的资源路径。

---

## 四、实验内容与实现

### 前置工作：骨架搭建、Lab2/3/4 迁移与双向 `RESTORE_ALL` 升级

**负责人：** 2411041-李培涛（成员 C）

**涉及文件：**
- `code/labcodes/lab5/lab5_new/kern/mm/default_pmm.c`（迁移 lab2 First-Fit 分配器，保持 `default_pmm_manager` 名称及骨架内置 `basic_check`/`default_check`）
- `code/labcodes/lab5/lab5_new/kern/mm/pmm.c`（迁移 lab2 `page_init` 与 lab4 `page_insert`/`page_remove`）
- `code/labcodes/lab5/lab5_new/kern/mm/kmalloc.c`（按页归还 SLOB 空闲块，大块申请向上取整到足够的连续页数）
- `code/labcodes/lab5/lab5_new/kern/trap/trapentry.S`（迁移 `__alltraps` 尾部调用，按手册将 `RESTORE_ALL` 升级为 U/S 态双向返回版）
- `code/labcodes/lab5/lab5_new/kern/process/switch.S`（迁移 lab4 `switch_to`）
- `code/labcodes/lab5/lab5_new/kern/schedule/sched.c`（迁移 lab4 `schedule`，补齐 `current->need_resched = 0` 与整链表回绕轮转扫描）
- `code/labcodes/lab5/lab5_new/kern/process/proc.c`（迁移 lab4 `copy_thread`、`proc_run`（切页表后补 `flush_tlb()`）、`cpu_idle`、`proc_init`，并在对应标注区预置 `alloc_proc`/`kernel_thread`/`copy_mm`/`do_fork`/`init_main` 基线）
- `code/labcodes/lab5/lab5_new/Makefile`（用 `--format=elf64-littleriscv` 链接 RV64 内核，用 `--format=binary` 嵌入用户程序）

**双向 `RESTORE_ALL` 关键设计说明：**
Lab3 的 `RESTORE_ALL` 假定系统只在 S 态运行，不维护 `sscratch`。Lab5 引入 U 态用户栈后，`SAVE_ALL` 约定：U 态运行时 `sscratch` 必须保存该进程的内核栈顶，S 态运行时 `sscratch` 为 0。因此在 `RESTORE_ALL` 恢复通用寄存器前，读取保存的 `sstatus`（偏移 `32*REGBYTES`）并检测 `SSTATUS_SPP`：
- 若 `SPP == 0`（返回 U 态），计算退栈后的内核栈顶 `sp + 36*REGBYTES` 并写入 `sscratch`，这样下一次 U 态陷入时 `SAVE_ALL` 的 `csrrw sp, sscratch, sp` 即可原子切换回内核栈；
- 若 `SPP != 0`（返回 S 态），保持 `sscratch` 为 0，直接恢复 `sstatus`、`sepc` 与通用寄存器，最后恢复 `x2 (sp)` 并执行 `sret`。

---

### 功能模块一：用户态系统调用功能

**负责人：** 2411041-李培涛（成员 C）

#### 模块功能描述

**需要实现/修改的函数：**

```c
void exception_handler(struct trapframe *tf);           // kern/trap/trap.c
void syscall(void);                                     // kern/syscall/syscall.c
static int sys_exit(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_fork(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_wait(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_exec(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_yield(uint64_t arg[]);                   // kern/syscall/syscall.c
static int sys_kill(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_getpid(uint64_t arg[]);                  // kern/syscall/syscall.c
static int sys_putc(uint64_t arg[]);                    // kern/syscall/syscall.c
static int sys_pgdir(uint64_t arg[]);                   // kern/syscall/syscall.c
```

用户程序把调用号放入 `a0`，参数放入 `a1` 至 `a5` 后执行 `ecall`。异常处理器将保存的 `epc` 前移 4 字节，`syscall()` 查表分发并把返回值写回陷阱帧的 `a0`。非法调用号返回 `-E_INVAL`。用户进程发生 COW 写故障时，内核分离映射并重试原指令；对越界访问等致命异常，内核终止该进程并通知父进程。

时钟中断置位 `need_resched`。内核在返回用户态前检查这个标志，忙等的用户进程也能交出 CPU。

#### 最终提示词

完整四段式提示词见 [`prompt.md`](../../../report/prompt.md) 的“Prompt C-1：用户态系统调用模块（模块一）”章节。

#### 实现与验证

`sys_fork` 取当前陷阱帧作为子进程的初始上下文。`sys_wait` 检查退出码缓冲区后转入 `do_wait`。课程评分中的 `Syscall` 内核检查验证了调用号分发和返回值；双 GDB 观测记录了用户进程第一次执行 `getpid` 时的寄存器变化。

`sys_pgdir` 从当前 `satp` 指向的 Sv39 根页表开始，打印有效用户叶项的虚拟地址范围、物理起址和权限。用 `make build-pgdir`、`make qemu` 运行 PID 2，再用 GDB 从客体物理内存读取该进程的页表，逐项核对了全部 256 条映射。ELF 入口 `0x800020` 所在页 `[0x00800000, 0x00801000)` 映射到 `0x804a7000`，权限为 `r-x`。其余 255 页是可读写的栈页，栈底保护页 `0x7ff00000` 没有映射。

---

### 功能模块二：创建和加载第一个用户进程

**负责人：** 2412727-刘蔚霖（成员 B，本次最终统筹）

#### 模块功能描述

实现位于 `kern/process/proc.c`。Lab4 已能调度内核线程。Lab5 在这个基础上，让同一个进程装入用户程序，并从 ELF 入口开始以 U 态执行。以默认的 `hello` 为例，PID 1 的 `initproc` 创建 PID 2，随后等待它退出。PID 2 先以内核线程运行 `user_main`，装入 ELF 后仍使用原来的 PID 和内核栈。

| 函数 | 实现要点 | 验证依据 |
|------|----------|----------|
| `alloc_proc` | 沿用整块清零初始化，退出码、等待状态和亲属链初值均为零，再设置 `PROC_UNINIT`、初始 PID 和内核页表。 | 对照源码核对初值，评分中的 Process Create 另行检查 idle 和 init 的状态及父子关系。 |
| `kernel_thread` | 把入口函数和参数存入 `s0/s1`，令内核线程首次返回到 S 态的 `kernel_thread_entry`。 | 工程的 `entry.S` 取出两者并调用入口，启动日志显示后续的 PID 2 成功运行。 |
| `init_main` | 创建 `user_main`，循环调用 `do_wait(0, NULL)`，收完后代后核对进程数、空闲页数和 SLOB 活跃块字节数。 | `hello`、`forktree` 和 `forktest` 退出后均打印 `init check memory pass.`。 |
| `user_main` | 默认选择嵌入的 `hello`，评分构建则按 `TEST`、`TESTSTART`、`TESTSIZE` 选择对应 ELF。 | 默认启动行显示 `name = "hello"`，评分逐个运行 13 个用户程序。 |
| `kernel_execve` | 装载成功后关闭中断，将当前陷阱帧交给 `forkrets → __trapret`。 | 双 GDB 在首次返回用户态的 `sret` 前看到 `SPP=0`，在返回后命中 `_start`。 |
| `do_execve` | 校验输入，把用户传入的程序名和 ELF 保存到内核。ELF 校验通过后，先切回内核页表并释放对旧地址空间的引用，再建立新映像。 | `execprobe` 核对无效指针和错误入口的返回值，随后在同一 PID 中换入 `hello`。 |
| `load_icode` | 校验 ELF 头和装载段，逐页清零后复制文件内容，设置页权限，保留栈底保护页。陷阱帧中的 `epc` 取 ELF 入口，`sp` 取 `USTACKTOP`。 | `testbss` 检查大 BSS 的初值。GDB 在新程序入口测得 `pc=0x800020`、`sp=0x80000000`。 |
| `do_wait` | 支持等待任意或指定子进程。子进程仍在运行时，父进程以 `WT_CHILD` 睡眠。找到僵尸后写回退出码、摘链并释放内核栈与 PCB。 | `exit` 校验指定子进程的退出码及重复等待，`badarg` 检查无效退出码指针。 |

#### 提示词与协作记录

任务说明、四段式提示词和实现记录见 [Prompt B](../../../report/prompt.md#member-b-prompt)。

#### 装载与回收

ELF 格式、装载段和入口都在旧映像仍可运行时校验。校验通过后，内核先切换到启动页表，放下当前进程对旧 `mm` 的引用，引用计数归零时回收旧映射。随后分配新页表、装载各段并设置用户栈。此时若分配失败，内核清理已分配的资源，父进程通过 `waitpid` 取得退出错误码。`initproc` 收完后代后核对进程链表、空闲页数和 SLOB 占用量。多个 VMA 共用一个中间页目录时，`exit_range` 在全部目录项清空后释放目录页。

---

### 功能模块三：复制用户进程功能

**负责人：** 2411046-梁家瑞（成员 A）

#### 模块功能描述

**需要实现/修改的函数：**

```c
int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share); // kern/mm/pmm.c
int dup_mmap(struct mm_struct *to, struct mm_struct *from);                         // kern/mm/vmm.c
static int copy_mm(uint32_t clone_flags, struct proc_struct *proc);                 // kern/process/proc.c
int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf);           // kern/process/proc.c
```

`do_fork` 为子进程分配 PCB 和内核栈，复制寄存器上下文。普通 `fork` 经 `copy_mm → dup_mmap → copy_range` 建立独立页表与 VMA；父子共享物理页，写时复制。带 `CLONE_VM` 的内核线程直接共享 `mm`，由 `mm_count` 记录持有者数量。

#### 最终提示词

报告结构与表述的协作记录见 [Prompt A-1](../../../report/prompt.md)。

#### 地址空间和返回值

1. `dup_mmap` 复制 VMA 的范围和逻辑权限。`copy_range` 保留真正只读页的权限，并把原有可写映射转换成 COW 映射。
2. `copy_thread` 把子进程陷阱帧中的 `a0` 置零；父进程从 `do_fork` 得到子 PID。
3. 页表和内核栈准备完毕后，内核才分配 PID 并登记父子关系。中途分配失败时，`exit_mmap` 解除子进程已建立的映射，随后释放页目录、内核栈和 PCB。

---

### 功能模块四：其余系统调用功能

**负责人：** 2411041-李培涛（成员 C）

#### 模块功能描述

**需要实现/修改的函数：**

```c
int do_exit(int error_code);    // kern/process/proc.c
int do_yield(void);             // kern/process/proc.c
int do_kill(int pid);           // kern/process/proc.c
```

`do_exit` 切回内核页表，释放当前进程的地址空间引用，记录退出码并转为 `PROC_ZOMBIE`。它唤醒等待中的父进程，把仍在运行或等待回收的子进程过继给 `initproc`。父进程调用 `do_wait` 后才释放僵尸进程的内核栈和 PCB。

`do_yield` 设置 `need_resched`，进程在返回用户态前让出 CPU。`do_kill` 设置 `PF_EXITING` 并唤醒处于可中断等待的目标，使目标进程能继续执行退出路径。

#### 最终提示词

进程控制模块的四段式提示词见 [Prompt C-2](../../../report/prompt.md)。

#### 实现与验证

`exit` 校验父进程取得的退出码，`spin` 校验忙等进程可被终止，`waitkill` 覆盖等待中的进程被终止。三个程序退出后均完成进程和内存回收。

---

### 分支任务：双重 GDB 调试系统调用以及返回

**负责人：** 2412727-刘蔚霖（成员 B）

本次选取 `hello` 的 `getpid()`。用户封装把系统调用号 18 放在 `a0`，内核把 PID 写回同一个寄存器。通过同一次运行的两个调试会话，可以把客体寄存器的变化与 QEMU 内部的翻译和异常处理对应起来。

#### 客体 GDB 观察首进程、陷入和返回

内层使用 `gdb-multiarch bin/kernel` 连接 QEMU。首次命中 `__trapret` 末尾的 `sret` 时，`sepc=0x800020`、`SPP=0`。继续到 `0x800020` 的硬件断点，用户栈顶为 `0x80000000`。随后在 `a0 == 18` 时截取同一次系统调用的客体记录。

```text
getpid before ecall: pc=0x8000a0 a0=18 sp=0x7fffff50
trap entry: pc=0xffffffffc0200f2c scause=8 sepc=0x8000a0 sp=0x7fffff50 SPP=0
stack swap: sp=0xffffffffc04a6000 sscratch=0x7fffff50
dispatch: tf.epc=0x8000a4 tf.sp=0x7fffff50 tf.a0=18 sscratch=0x0
syscall sret: sepc=0x8000a4 a0=2 sp=0x7fffff50 sscratch=0xffffffffc04a6000
U after sret: pc=0x8000a4 a0=2 sp=0x7fffff50
```

在 `__alltraps` 入口，硬件已经保存了 `sepc`，而 `sp` 仍指向用户栈。执行 `csrrw sp,sscratch,sp` 后，`sp` 才变为该进程的内核栈顶。`exception_handler` 将陷阱帧中的 PC 从 `0x8000a0` 前移到 `0x8000a4`，越过一条四字节的 `ecall`。最后一次断点确认 `sret` 返回到了这条指令之后，用户栈指针恢复，`a0` 中的值从调用号 18 变为 PID 2。

#### 宿主 GDB 观察 QEMU 翻译和执行

外层使用原生 GDB 调试带符号、按 `-O0` 构建的 QEMU 4.1.1。下列输出来自与客体记录相同的 QEMU 进程。

```text
TCG trans_sret: pc=0xffffffffc0200ff2
TCG trans_ecall: pc=0x8000a0
TCG generate_exception: pc=0x8000a0 exception=8
RUN riscv_raise_exception: pc=0x8000a0 priv=0 a0=18 exception=8
RUN delegated trap: from=0 scause=8 sepc=0x8000a0 pc=0xffffffffc0200f2c SPP=0
RUN helper_sret: from=1 pc=0xffffffffc0200ff2 sepc=0x8000a4 SPP=0 sp=0x7fffff50 sscratch=0xffffffffc04a6000 a0=2
RUN helper_sret: to=0 retpc=0x8000a4 SIE=1
```

翻译时，`trans_ecall` 调用 `generate_exception` 生成触发异常的代码，`trans_sret` 为返回指令生成对 `helper_sret` 的调用。运行到用户的 `ecall` 后，`riscv_raise_exception` 报告异常 8，`riscv_cpu_do_interrupt` 把异常委派给 S 态，入口 PC 与客体的 `__alltraps` 地址吻合。返回时，`helper_sret` 根据 `SPP=0` 恢复 U 态，返回地址与客体最终停下的 PC 均为 `0x8000a4`。

Lab2 和 Lab5 都由 TCG 把 RISC-V 指令翻译成宿主机可执行的代码。Lab2 跟踪 `sd ra,8(sp)` 执行时如何在软件 TLB 未命中后查询页表，Lab5 则跟踪 `ecall` 和 `sret` 对应的代码如何触发异常并恢复用户态。

#### 复现方法

1. 在宿主 GDB 中启动带 `-S -gdb tcp:127.0.0.1:1245` 的 QEMU。翻译断点设在 `trans_ecall`、`trans_sret`，用 `ctx->base.pc_next` 筛选客体地址。执行阶段断在 `riscv_raise_exception`、`cpu_helper.c:566` 和 `helper_sret`。
2. 在客体 GDB 中执行 `target remote 127.0.0.1:1245`。用 `riscv64-unknown-elf-objdump -d` 分别在 `obj/__user_hello.out` 和 `bin/kernel` 定位本次构建的 `ecall`、`sret`。本次客体条件断点为 `hbreak *0x8000a0 if $a0 == 18`。
3. 沿 `__alltraps → syscall → __trapret` 设置断点，最后停在用户 `ecall` 的下一条指令。外层命中断点后继续运行 QEMU，内层才能到达下一个观测点。

源码参考 [QEMU 4.1.1 特权指令翻译](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/insn_trans/trans_privileged.inc.c)、[异常委派](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/cpu_helper.c)和 [`helper_sret`](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/op_helper.c)。

---

### 扩展练习 Challenge 1：Copy on Write（COW）机制

成员 A 完成机制设计，集成阶段将 COW 接入普通 `fork`。在 Sv39 页表项中，软件保留位 `PTE_COW` 记录“该映射允许写时复制”。代码页保留原来的只读、可执行权限。

| 时机 | 页表和物理页的变化 |
|---|---|
| 父进程执行 `fork` | 子页表引用相同物理页，引用计数加一。原有可写页的父、子 PTE 均清除 `PTE_W` 并设置 `PTE_COW`，随后刷新父映射的 TLB。 |
| 多个进程仍共享该页，某进程首次写入 | 写缺页处理器分配新页，复制 4 KiB 内容，将写入者的 PTE 指向新页并恢复可写。其他进程继续看到原内容。 |
| 只有一个进程仍引用该页 | 内核清除 COW 标志，在原物理页上恢复写权限。两条路径均保留 `epc`，返回后重试原指令。 |
| 内核向用户缓冲区写入退出码 | `prepare_user_write` 先分离涉及的 COW 页，再由 `do_wait` 写入退出码、回收子进程。 |
| 进程退出 | 每解除一条映射，物理页引用计数减一；计数归零即归还物理页。 |

#### Dirty COW 在本实验中的适用性

Dirty COW（CVE-2016-5195）是 Linux 处理私有只读映射时的竞态。本应落在私有副本上的修改可能写回受保护的文件页。[Ubuntu 安全公告](https://ubuntu.com/security/CVE-2016-5195)

Lab5 的 `load_icode` 把 ELF 段复制到新分配的物理页，系统调用表也没有提供文件映射接口，因此当前 uCore 无法原样模拟这个 Linux 漏洞。在本实验中，可以通过 `fork` 检验只读代码页能否保持只读，以及父子进程对私有数据的修改能否彼此隔离。

防止同类错误，需要保证写权限检查和最终写入针对同一映射。若映射在处理期间发生变化，就要重新核验。Lab5 的用户态写缺页和内核向用户缓冲区写回数据都先经 `user_mem_check` 核对区域权限。对标有 `PTE_COW` 的页，`resolve_cow_page` 在单核关中断期间检查引用计数并更新页表。仍有其他持有者时先复制，独占时才原地恢复写权限。真正的只读代码页没有 COW 标志。

在 QEMU 中运行第 5.3 节的测试时，启动自检 `check_cow()` 对共享代码页请求 COW 分离，得到 `-E_INVAL`。对可写数据页执行分离后，通过子页表对应的物理页把 17 改成 23，父页表对应的原页仍为 17。自检还确认最后一个持有者复用原页，释放后空闲页数恢复。随后，用户态 `cowtest` 核对父、子、孙各自的值 31、19、12 和两次 `waitpid` 结果，输出 `cowtest pass.`，最终内存检查通过。

---

### 扩展练习 Challenge 2：用户程序预加载机制分析

**负责人：** 2411046-梁家瑞（成员 A）

链接器先生成用户 ELF，再把 ELF 的字节和起止符号嵌入内核镜像。QEMU 将内核装入物理内存时，所有嵌入的程序也一同进入内存。本次默认构建中，`nm` 给出的 `_binary_obj___user_hello_out_start` 为 `0xffffffffc025e0e8`，映像大小为 `0x8790` 字节。调度到 `user_main` 时，`load_icode` 才按 ELF 程序头建立进程自己的用户映射，随后从 `0x800020` 开始执行。

常用操作系统在 `exec` 时从文件系统选择可执行文件，建立文件映射，再按访问需求从页缓存或磁盘调页。Lab5 通过静态嵌入简化了文件读取路径，程序集合在构建时确定，整个集合占用内核镜像空间。

---

## 五、测试与验证

### 5.1 默认启动

在实验代码目录运行以下命令。工具链为 RISC-V GCC 13.2.0，模拟器为 QEMU 4.1.1，使用其默认 OpenSBI v0.4。

```sh
export QEMU=/opt/qemu-build/riscv64-softmmu/qemu-system-riscv64
export DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"
make clean
make -j4
make qemu
```

默认启动时，内核先输出 `check_cow() succeeded!`。随后 PID 2 从内核线程转入 `hello`，程序读到的 PID 与内核装载时记录的 PID 一致。

```text
kernel_execve: pid = 2, name = "hello".
Hello world!!.
I am process 2.
hello pass.
all user-mode processes have quit.
init check memory pass.
```

![图 1　QEMU 启动时 COW 自检通过，hello 退出后内存检查通过](../../../report/images/lab5-make-qemu.png)

### 5.2 课程评分

```sh
make GDB=gdb-multiarch GRADE_TMP="$(mktemp -d)" grade
```

评分脚本注入 Process Create、Syscall 和 Process Control 三项内核检查，分别构建并运行 13 个课程用户程序。每个程序的行为检查 7 分，通用输出检查 3 分。

| 课程用例 | 验证内容 | 结果 |
|---|---|---|
| `badsegment`、`divzero`、`softint`、`faultread`、`faultreadkernel` | 用户态异常与访问权限 | 50/50 |
| `hello`、`testbss`、`pgdir` | 程序装载、BSS 和系统调用 | 30/30 |
| `yield`、`badarg`、`exit`、`spin`、`forktest` | 调度、参数校验、等待与进程回收 | 50/50 |
| **合计** | **26 项检查均为 OK** | **130/130** |

![图 2　课程评分的末三项检查通过，总分 130/130](../../../report/images/lab5-make-grade.png)

课程原版 `divzero.c` 用 `1 / zero` 观察硬件除法。Makefile 对该编译单元启用 `-fnon-call-exceptions`。在当前 GCC 版本的反汇编中可见 `divw`，QEMU 输出 `value is -1.`，进程退出后内存检查通过。

### 5.3 扩展与回归测试

```sh
make build-cowtest
make qemu
```

```text
kernel_execve: pid = 2, name = "cowtest".
cowtest pass.
all user-mode processes have quit.
init check memory pass.
```

| 检查 | 最终构建的观测结果 |
|---|---|
| COW 分配失败回滚 | 在验证副本中令分配器报告零个空闲页。共享页的写分离返回 `-E_NO_MEM`，两个 PTE、原页内容和引用计数均保持原值；恢复分配后，分离及回收检查通过。 |
| 退出与回收 | 单独运行 `waitkill`、`forktree`、`testbss` 和 `forktest`，四次串口均输出 `init check memory pass.`。 |
| ELF 装载与失败回收 | `execprobe` 校验非法缓冲区和无效入口的返回值，随后 PID 2 成功换入 `hello`。另在验证副本中让子进程装载新栈的第二页时分配失败。分配新地址空间前已观察到 `current->mm == NULL` 且 `satp` 指向内核页表；父进程收到 `-E_NO_MEM`，最终内存检查通过。 |
| 内核分配器 | 9 个近页和跨页尺寸的实际用页数符合预期。最大 `size_t` 申请返回 `NULL`；释放后空闲页数和 SLOB 计数恢复。 |

---

## 六、实验总结与收获

### 对操作系统的理解

首个用户程序能否运行取决于 ELF 入口、请求的页权限和特权状态能否同时满足。双 GDB 里同一个 `ecall` 的用户 PC 先写到 `sepc`，由客体内核前移 4 字节，再由 `sret` 使用新的地址返回。两个栈通过 `sscratch` 交接，使陷入时仍可在可信的内核栈上处理请求。用户态参数还要经过 VMA 与 PTE 检查，进程私有页和内核对象则需要分别核对生命周期。

程序装载和进程复制有不同的成本。装载 ELF 要建立映射、填入文件数据并清零 BSS。普通 `fork` 可以复用现有物理页，把复制成本推迟到首次写入。进程退出时，页引用计数决定了哪些物理页可以归还。

### 操作系统原理中重要但本实验未覆盖的知识点

- **文件映射与按需调页**。通用操作系统可以在访问可执行文件的某一页时才从页缓存或磁盘取得内容。Lab5 的 ELF 随内核镜像进入内存，`load_icode` 在程序启动前就分配并填充各装载段。
- **多核页表同步**。多个 CPU 同时使用同一地址空间时，撤销写权限还需要使其他核缓存的旧 TLB 项失效。Lab5 在单核上更新 COW 映射并刷新本核 TLB，没有跨核失效确认过程。
- **进程的文件资源**。完整的 `fork` 还涉及继承文件描述符、共享打开文件的偏移量，以及退出时释放引用。Lab5 复制了执行上下文和内存映射，进程结构中没有文件描述符表。

### AI 协作开发的经验

成员 A 根据页表和进程结构实现复制路径，并用 AI 整理报告。成员 C 从系统调用的寄存器约定出发核对分发与返回值。集成 COW 时，我们将设计拆成两种可检查的结果：在内核中比较物理页号、引用计数和权限，在用户态分别读写同一虚拟地址并传回退出码。两组观察把页表变化与程序实际看到的数据联系起来。
