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
| 2412727-刘蔚霖（成员 B） | 模块二的首个用户进程创建、ELF 装载与子进程回收。完成双 GDB 分支任务，负责全组接口联调、整机验收和报告汇总。 |
| 2411041-李培涛（成员 C） | 导入 Lab5 骨架，迁移 Lab2 至 Lab4 基线，扩充 `RESTORE_ALL`。完成模块一的系统调用分发和模块四的退出、让出 CPU 与终止进程。 |

---

## 一、实验目的

1. 理解用户态进程与内核线程的本质区别，掌握第一个用户进程从内核态创建、ELF 装载并首次通过 `sret` 切换进入 U 态的完整启动链。
2. 理解 RISC-V 用户态系统调用框架（用户态封装 -> `ecall` 陷入 -> `SAVE_ALL` 切内核栈 -> `exception_handler` -> `syscall` 分发 -> `RESTORE_ALL` 恢复用户栈与 `sscratch` -> `sret` 返回）。
3. 掌握用户进程管理的核心系统调用语义与内核实现，包括 `sys_fork`、`sys_exec`、`sys_exit`、`sys_wait`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir`，理解进程地址空间复制、孤儿进程过继与僵尸回收闭环。
4. 延续 AI 辅助系统开发实践，按四段式结构规范编写提示词并如实记录实现迭代与验证边界。

---

## 二、实验环境

| 成员 | 环境与工具 | AI 编程工具 | 底层模型 | 备注 |
|------|------------|------------|----------|------|
| 2411046-梁家瑞（成员 A） | Windows 11 + WSL、`riscv64-unknown-elf-gcc`、GNU Make、Git | Codex | GPT-5 | AI 仅辅助检查与润色实验报告结构；负责模块三、Challenge 2/1 |
| 2412727-刘蔚霖（成员 B，最终统筹） | macOS（Apple Silicon）+ Docker Ubuntu 24.04/aarch64、RISC-V GCC 13.2.0、GNU Make 4.3、QEMU 4.1.1、双 GDB 15.1 | Codex        GPT-6 | 完成模块二、双 GDB 与整机集成验收 |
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
3. 接入 `copy_mm`、`dup_mmap` 和 `copy_range`，让普通 `fork` 保留各自用户页。再把 `do_wait` 与 `do_exit`、`do_kill` 的唤醒、过继和资源回收衔接起来。
4. 用整机评分和退出后的空闲页数、SLOB 活跃块字节数验证回收。大 BSS 跨多个叶页表，批量 fork 会扩展 SLOB，二者能检验单次 `hello` 启停覆盖不到的资源路径。

---

## 四、实验内容与实现

### 前置工作：骨架搭建、Lab2/3/4 迁移与双向 `RESTORE_ALL` 升级

**负责人：** 2411041-李培涛（成员 C）

**涉及文件：**
- `code/labcodes/lab5/lab5_new/kern/mm/default_pmm.c`（迁移 lab2 First-Fit 分配器，保持 `default_pmm_manager` 名称及骨架内置 `basic_check`/`default_check`）
- `code/labcodes/lab5/lab5_new/kern/mm/pmm.c`（迁移 lab2 `page_init` 与 lab4 `page_insert`/`page_remove`）
- `code/labcodes/lab5/lab5_new/kern/mm/kmalloc.c`（适配 GCC 15.2：第 92 行 `kva2page((void *)kva)` 显式指针转换）
- `code/labcodes/lab5/lab5_new/kern/trap/trapentry.S`（迁移 `__alltraps` 尾部调用，按手册将 `RESTORE_ALL` 升级为 U/S 态双向返回版）
- `code/labcodes/lab5/lab5_new/kern/process/switch.S`（迁移 lab4 `switch_to`）
- `code/labcodes/lab5/lab5_new/kern/schedule/sched.c`（迁移 lab4 `schedule`，补齐 `current->need_resched = 0` 与整链表回绕轮转扫描）
- `code/labcodes/lab5/lab5_new/kern/process/proc.c`（迁移 lab4 `copy_thread`、`proc_run`（切页表后补 `flush_tlb()`）、`cpu_idle`、`proc_init`，并在对应标注区预置 `alloc_proc`/`kernel_thread`/`copy_mm`/`do_fork`/`init_main` 基线）
- `code/labcodes/lab5/lab5_new/Makefile`（第 172 行链接参数由 `--format=default` 改为 `--format=elf64-littleriscv`，解决 multilib GNU ld 2.45 默认回退 `elf32-littleriscv` 导致链接失败与段错误的问题）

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

**功能说明：**
本模块构建“异常入口 -> 系统调用分发 -> 内核语义落地 -> 写回结果并返回用户态”的完整通路。
1. **异常入口与路由（`kern/trap/trap.c`）**：`interrupt_handler` 在保留时钟中断计数的同时，在 `current != NULL` 时置位 `current->need_resched = 1`，为 `spin` 等用户态忙等进程提供抢占触发源；`exception_handler` 在识别 `CAUSE_USER_ECALL` 后先将 `tf->epc += 4` 跳过 `ecall` 指令再调用 `syscall()`，避免返回后重复触发系统调用。对于 U 态触发的缺页、访存越界和非法指令等致命异常（如 `faultread`、`faultreadkernel`、`testbss` 越界写），`exception_handler` 通过 `!trap_in_kernel(tf)` 判定后调用 `do_exit(-E_KILLED)` 终止违规进程，防止用户进程死循环触发异常或越过异常继续执行错误分支。同时在 `CAUSE_BREAKPOINT` 保留内核态 `a7 == 10` 转发 `syscall()` 的兼容分支，兼顾不同 `kernel_execve` 实现路径。
2. **系统调用分发与语义转发（`kern/syscall/syscall.c`）**：严格匹配 `user/libs/syscall.c` 的寄存器约定——`a0` 传入系统调用号，`a1`~`a5` 传入最多 5 个参数，返回值写回 `tf->gpr.a0`。`syscall()` 对编号做 `[0, NUM_SYSCALLS)` 边界检查和函数指针非空检查，非法或未实现编号不 panic，而是写回 `-E_INVAL`。各个 `sys_*` 将参数解包转发到 `do_exit`、`do_fork`、`do_wait`、`do_execve`、`do_yield`、`do_kill`、`current->pid`、`cputchar`；其中 `sys_wait` 在 `store != NULL && current->mm != NULL` 时先通过 `user_mem_check` 校验用户指针写权限，提前拦截内核地址等非法指针；`sys_pgdir` 返回 `0`（适配本工程 Sv39 未提供 `print_pgdir` 的现状，满足 `user/pgdir.c` 验证需求）。

#### 最终提示词

完整四段式提示词见 [`prompt.md`](./prompt.md) 的“Prompt C-1：用户态系统调用模块（模块一）”章节。

#### 实现迭代过程

本模块与骨架迁移合并经历了 2 次编译/验证迭代，过程如下：

##### 第一次迭代（源码实现与编译排障）

**遇到的问题：**
1. `kern/mm/default_pmm.c` 编译报错：`static declaration of 'free_area' follows non-static declaration`。原因：Lab5 骨架 `kern/mm/default_pmm.h` 第 7 行声明了 `extern free_area_t free_area;`，而从 Lab2 迁入的 `default_pmm.c` 将 `free_area` 定义为 `static`，链接性冲突。
2. `kern/mm/kmalloc.c` 第 92 行编译报错：`passing argument 1 of 'kva2page' makes pointer from integer without a cast [-Wint-conversion]`。原因：本机 xPack GCC 15.2 默认将隐式整型转指针视为错误，上游骨架直接写了 `kva2page(kva)`。
3. 链接阶段报错：`target emulation 'elf64-littleriscv' does not match 'elf32-littleriscv'` 并伴随 `ld` 段错误。原因：xPack `riscv-none-elf-ld`（GNU ld 2.45）为 RV32/RV64 multilib 工具链，默认目标格式是 `elf32-littleriscv`；`Makefile` 第 172 行在嵌入二进制用户程序后使用 `--format=default` 恢复格式时错误回退到了 32 位目标。
4. `kern/trap/trap.c` 引用了 `current`、`do_exit`、`PF_EXITING`、`schedule`，骨架原本未包含 `<proc.h>`。

**问题解决策略：**
1. 移除 `default_pmm.c` 中 `free_area` 的 `static` 修饰符，与 `default_pmm.h` 声明对齐。
2. 将 `kmalloc.c:92` 改为 `free_pages(kva2page((void *)kva), 1 << order);`（与本组 Lab4 适配方式一致）。
3. 将 `Makefile:172` 末尾的 `--format=default` 改为显式 `--format=elf64-littleriscv`，与 `-m elf64lriscv` 严格匹配，在原生 64 位和 multilib 工具链上均有效。
4. 在 `trap.c` 头部补充 `#include <proc.h>`；在 `syscall.c` 顶部补充 9 个 `sys_*` 前向声明及 `<error.h>`、`<vmm.h>`。

**结果：**
- 所有内核与用户态编译单元编译通过，无新增警告；
- 链接阶段仅报告 `undefined reference to 'do_execve'` 和 `undefined reference to 'do_wait'`，与模块二尚未合入的预期完全一致。

##### 第二次迭代（QEMU 4.1.1 隔离验证）

使用不提交仓库的临时副本与最小桩（仅提供 `do_wait`/`do_execve` 桩函数），在 RISC-V 64 QEMU 4.1.1 上实测以下路径并全部通过：
- `CAUSE_USER_ECALL` 分发 `SYS_getpid`：`tf.epc` 由 `0x1000` 前移为 `0x1004`，`tf.gpr.a0 == current->pid`；
- 非法系统调用号 `0`、`-1`、`999`：不 panic，均返回 `-E_INVAL`；
- `SYS_putc`（串口实际输出字符 `'!'`）、`SYS_pgdir`（返回 `0`）、`SYS_yield`（置位 `need_resched`）、`SYS_kill(-1)`（返回 `-E_INVAL`）、`SYS_wait` 与 `SYS_exec` 转发；
- 挂载真实用户 `mm` 后调用 `SYS_wait(0, (void *)0xC0000000)`：`user_mem_check` 拦截内核地址并返回 `-E_INVAL`；
- 模拟 U 态 `CAUSE_LOAD_PAGE_FAULT`：`exception_handler` 打印 `Load page fault` 并调用 `do_exit(-E_KILLED)` 终止子进程，退出码确认为 `-E_KILLED`。

**最终结果：**
- ✅ 模块一全部 11 个函数完成并编译通过
- ✅ QEMU 4.1.1 隔离用例全部通过
- 集成后，成员 B 用真实用户程序 `hello` 验证了系统调用往返，断点记录见本章双 GDB 分支任务。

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
| `do_execve` | 校验名字和映像缓冲区。装载新程序期间保留旧地址空间，成功后释放旧 `mm` 的引用。 | 临时用例 `execprobe` 覆盖非法缓冲区、错误入口回滚及同 PID 成功换入 `hello`。 |
| `load_icode` | 校验 ELF 头和装载段，逐页清零后复制文件内容，设置页权限，保留栈底保护页。陷阱帧中的 `epc` 取 ELF 入口，`sp` 取 `USTACKTOP`。 | `testbss` 检查大 BSS 的初值。GDB 在新程序入口测得 `pc=0x800020`、`sp=0x80000000`。 |
| `do_wait` | 支持等待任意或指定子进程。子进程仍在运行时，父进程以 `WT_CHILD` 睡眠。找到僵尸后写回退出码、摘链并释放内核栈与 PCB。 | `exit` 校验指定子进程的退出码及重复等待，`badarg` 检查无效退出码指针。 |

#### 提示词与协作记录

原始任务的整理、四段式说明和三次实现与验证记录见 [Prompt B](./prompt.md#member-b-prompt)。

#### 实现迭代过程

1. 对照 `proc.h`、`vmm.c`、`trapentry.S` 和系统调用 ABI 实现模块二。选择直接构造用户 `trapframe` 的路径，令 `sp = USTACKTOP`、`epc = e_entry`、`SPP = 0`。在 QEMU 4.1.1 中拿到 `hello pass.` 和 `init check memory pass.`。
2. 首轮整机评分为 `116/130`。`forktest` 输出通过后，`init_main` 的空闲页断言失败，定位到 SLOB 已空的页仍留在自身空闲链表中。单独检查 `testbss` 日志也发现空闲页断言失败，定位到 `exit_range` 只检查当前 VMA 覆盖的索引，可能提前释放仍含其他叶页表的中间目录。修复 `kern/mm/kmalloc.c` 的整页归还和活跃块计数，以及 `kern/mm/pmm.c` 的整目录判空。
3. `divzero` 的 C 表达式 `1 / zero` 在 GCC 13 优化后输出 0。将用户测试改为显式执行 RV64 `divw` 并断言结果为 -1，保留原评分规则。重新跑整机评分达到 `130/130`；独立复测 `testbss` 和 `forktest` 均通过退出后的内存检查。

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

**功能说明：**
负责在父进程调用 `fork` 时完整复制其进程控制块、内核栈、执行上下文和用户虚拟地址空间：`do_fork` 组织整条创建链路，检查 `current->wait_state == 0`，使用 `set_links` 维护父子兄弟关系并妥善处理失败回滚；`copy_mm` 区分 `CLONE_VM`（共享 `mm` 并递增 `mm_count`）与普通 `fork`（`mm_create` + `setup_pgdir` + `dup_mmap`），同时兼容 `current->mm == NULL` 的内核线程路径；`dup_mmap` 按 VMA 粒度复制虚拟地址区间；`copy_range` 按页粒度复制源页物理内容并在目标页表中以一致权限建立独立映射。

#### 最终提示词

成员 A 未使用 AI 生成或修改实验代码。AI 仅用于依据“实验报告模板.md”检查章节完整性、调整 Markdown 标题层级和润色文字表达。对应的四段式提示词已同步记录至 [`prompt.md`](./prompt.md) 的“Prompt A-1：实验报告结构检查与文字润色”章节，成员 A 的完整实现说明见 [`lab5-A.md`](./lab5-A.md)。

#### 实现迭代过程

成员 A 根据实验指导、真实函数声明和工程数据结构完成代码并进行了静态核验，主要处理了以下边界：

1. `copy_range` 的 `share` 参数是 COW 扩展接口，Lab5 必做路径仍采用逐页独立复制，避免在缺少 COW 缺页处理时错误共享可写页；
2. 新物理页分配成功但 `page_insert` 失败时，在本层立即释放该页；已经建立的部分映射由 `copy_mm` 的统一回滚释放；
3. `copy_mm` 按 `mm_create -> setup_pgdir -> dup_mmap` 的逆序执行 `exit_mmap -> put_pgdir -> mm_destroy`，防止失败路径泄漏；
4. `do_fork` 在资源全部准备完成后才在关中断区内登记 PID、哈希表和父子关系，故此前失败只需释放 `mm`、内核栈和 PCB。

已执行 `git diff --check` 并核对 `do_fork -> copy_mm -> dup_mmap -> copy_range` 调用链。首次构建因非登录 shell 未加载交叉编译器路径而停止；改用 WSL 登录环境加载现有工具链后，全部 C/汇编编译单元成功，当时的链接停在尚缺的 `do_execve` 和 `do_wait`。接入模块二后，`exit` 和 `forktest` 分别验证了父子进程返回与批量创建、回收。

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

**功能说明：**
本模块将用户进程退出、主动让出 CPU 与异步终止三类进程控制动作落入内核进程状态机，与模块二的 `do_wait` 共同闭合进程生命周期：
1. **`do_exit(int error_code)`**：禁止 `idleproc` 和 `initproc` 退出；先回收当前进程的用户地址空间（若有 `current->mm != NULL`，必须先 `lsatp(boot_pgdir_pa)` 并 `flush_tlb()` 切回内核页表，再递减 `mm_count`，归零时依次执行 `exit_mmap` -> `put_pgdir` -> `mm_destroy`，最后置 `current->mm = NULL`）；将自身标记为 `PROC_ZOMBIE` 并记录 `exit_code`；在 `local_intr_save`/`local_intr_restore` 关中断临界区内唤醒处于 `WT_CHILD` 的父进程，并将 `current->cptr` 链上的所有残留子进程过继到 `initproc`（维护 `cptr`/`yptr`/`optr`/`parent` 双向兄弟与父子指针；若过继的子进程已处于 `PROC_ZOMBIE` 且 `initproc->wait_state == WT_CHILD`，同步唤醒 `initproc`）；最后调用 `schedule()` 永不返回（末尾 `panic` 兜底）。当前进程的内核栈与 PCB 由父进程在 `do_wait` 中最终释放。
2. **`do_yield(void)`**：置位 `current->need_resched = 1` 并返回 `0`，系统调用返回用户态前在 `trap()` 中触发 `schedule()`。
3. **`do_kill(int pid)`**：在关中断临界区内按 `find_proc(pid)` 查找目标进程；未找到返回 `-E_INVAL`；若目标已标记 `PF_EXITING` 返回 `-E_KILLED`；否则置位 `proc->flags |= PF_EXITING`，并在目标处于可中断等待态（`proc->wait_state & WT_INTERRUPTED`）时调用 `wakeup_proc(proc)` 唤醒它，使其在返回用户态前于 `trap()` 检查到 `PF_EXITING` 并进入 `do_exit(-E_KILLED)`。

#### 最终提示词

完整四段式提示词见 [`prompt.md`](./prompt.md) 的“Prompt C-2：其余系统调用与进程控制模块（模块四）”章节。

#### 实现迭代过程

##### 第一次迭代（设计与隔离验证）

本模块代码一次编译通过，随后在 RISC-V 64 QEMU 4.1.1 隔离验证中实测覆盖全部核心路径与边界条件：
- `do_yield()` 返回 `0` 且 `current->need_resched == 1`；
- `do_kill(-1)` 返回 `-E_INVAL`；
- 创建子线程 `child` 及孙线程 `grandchild`，给 `child` 挂载真实用户 `mm`（分配页目录、映射 `UTEXT` 物理页）并让 `child` 进入 `PROC_SLEEPING`/`WT_CHILD` 等待态；
- 对 `child` 调用 `do_kill(cpid)`：首次返回 `0`、`PF_EXITING` 置位且 `child` 被唤醒为 `PROC_RUNNABLE`；二次调用 `do_kill(cpid)` 返回 `-E_KILLED`；
- `child` 被唤醒后调用 `do_exit(0x1234)`：成功释放用户 `mm`、状态变为 `PROC_ZOMBIE`、`exit_code == 0x1234`、唤醒等待中的父进程，并将 `grandchild` 正确过继至 `initproc`（`grandchild->parent == initproc`）；
- 待 `grandchild` 也通过 `do_exit(0x5678)` 退出并回收两者 PCB/内核栈后，系统空闲页数前后严格一致：`Free pages before=31585, after=31585`，确认 `do_exit` 无任何页表或用户页泄漏。

**最终结果：**
- ✅ `do_exit`、`do_yield`、`do_kill` 实现完成并编译通过
- ✅ QEMU 4.1.1 隔离测试通过，覆盖状态迁移、唤醒、孤儿过继与物理页守恒
- 集成后，`exit`、`spin` 和 `yield` 通过整机评分，`waitkill` 在单独运行时也通过退出后的内存检查。

---

### 分支任务：双重 GDB 调试系统调用以及返回

**负责人：** 2412727-刘蔚霖（成员 B）

本次选取 `hello` 的 `getpid()`。用户封装把系统调用号 18 放在 `a0`，内核把 PID 写回同一个寄存器。通过同一次运行的两个调试会话，可以把客体寄存器的变化与 QEMU 内部的翻译和异常处理对应起来。

#### 客体 GDB 观察首进程、陷入和返回

内层使用 `gdb-multiarch bin/kernel` 连接 QEMU。首次命中 `__trapret` 末尾的 `sret` 时，`sepc=0x800020`、`SPP=0`。继续到 `0x800020` 的硬件断点，用户栈顶为 `0x80000000`。随后在 `a0 == 18` 时截取同一次系统调用的客体记录。

```text
getpid before ecall: pc=0x8000a0 a0=18 sp=0x7fffff50
trap entry: pc=0xffffffffc0200ed8 scause=8 sepc=0x8000a0 sp=0x7fffff50 SPP=0
stack swap: sp=0xffffffffc049b000 sscratch=0x7fffff50
dispatch: tf.epc=0x8000a4 tf.sp=0x7fffff50 tf.a0=18 sscratch=0x0
syscall sret: sepc=0x8000a4 a0=2 sp=0x7fffff50 sscratch=0xffffffffc049b000
U after sret: pc=0x8000a4 a0=2 sp=0x7fffff50
```

在 `__alltraps` 入口，硬件已经保存了 `sepc`，而 `sp` 仍指向用户栈。执行 `csrrw sp,sscratch,sp` 后，`sp` 才变为该进程的内核栈顶。`exception_handler` 将陷阱帧中的 PC 从 `0x8000a0` 前移到 `0x8000a4`，越过一条四字节的 `ecall`。最后一次断点确认 `sret` 返回到了这条指令之后，用户栈指针恢复，`a0` 中的值从调用号 18 变为 PID 2。

#### 宿主 GDB 观察 QEMU 翻译和执行

外层使用原生 GDB 调试带符号、按 `-O0` 构建的 QEMU 4.1.1。下列输出来自与客体记录相同的 QEMU 进程。

```text
TCG trans_ecall: pc=0x8000a0
TCG generate_exception: pc=0x8000a0 exception=8
RUN riscv_raise_exception: pc=0x8000a0 priv=0 a0=18 exception=8
RUN delegated trap: from=0 scause=8 sepc=0x8000a0 pc=0xffffffffc0200ed8 SPP=0
RUN helper_sret: from=1 pc=0xffffffffc0200f9e sepc=0x8000a4 SPP=0 sp=0x7fffff50 sscratch=0xffffffffc049b000 a0=2
RUN helper_sret: to=0 retpc=0x8000a4 SIE=1
```

翻译时，`trans_ecall` 调用 `generate_exception` 生成触发异常的代码，`trans_sret` 为返回指令生成对 `helper_sret` 的调用。运行到用户的 `ecall` 后，`riscv_raise_exception` 报告异常 8，`riscv_cpu_do_interrupt` 把异常委派给 S 态，入口 PC 与客体的 `__alltraps` 地址吻合。返回时，`helper_sret` 根据 `SPP=0` 恢复 U 态，返回地址与客体最终停下的 PC 均为 `0x8000a4`。

#### 复现方法

1. 在宿主 GDB 中启动带 `-S -gdb tcp:127.0.0.1:1245` 的 QEMU。翻译断点设在 `trans_ecall`、`trans_sret`，用 `ctx->base.pc_next` 筛选客体地址。执行阶段断在 `riscv_raise_exception`、`cpu_helper.c:566` 和 `helper_sret`。
2. 在客体 GDB 中执行 `target remote 127.0.0.1:1245`。用 `riscv64-unknown-elf-objdump -d` 分别在 `obj/__user_hello.out` 和 `bin/kernel` 定位本次构建的 `ecall`、`sret`。本次客体条件断点为 `hbreak *0x8000a0 if $a0 == 18`。
3. 沿 `__alltraps → syscall → __trapret` 设置断点，最后停在用户 `ecall` 的下一条指令。外层命中断点后继续运行 QEMU，内层才能到达下一个观测点。

源码参考 [QEMU 4.1.1 特权指令翻译](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/insn_trans/trans_privileged.inc.c)、[异常委派](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/cpu_helper.c)和 [`helper_sret`](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/op_helper.c)。

---

### 扩展练习 Challenge 1：Copy on Write（COW）机制

**负责人：** 2411046-梁家瑞（成员 A，选做/设计分析）

本次完成机制设计分析，未将选做 COW 编码混入必做提交。`fork` 时应让父子 PTE 共同指向原物理页，把原本可写的映射改为只读并设置软件 COW 标志，同时增加物理页引用计数。读访问继续共享；第一次写访问触发 store page fault：若引用计数大于 1，则分配新页、复制内容、让故障进程 PTE 指向新页并恢复写权限，旧页引用计数减一；若引用计数等于 1，则无需复制，只需清除 COW 标志并恢复写权限。退出或解除映射时引用计数减一，归零才释放物理页。

COW 状态可概括为“独占可写 -> fork 后共享只读 -> 写故障 -> 写者独占可写，其他进程继续共享只读”。实现还必须在父页表降权后刷新 TLB，并原子保护引用计数检查、页复制和 PTE 替换。测试应覆盖父写、子写、双方先后写、多次 fork、只读页、退出回收、低内存失败和连续写不重复复制。本次没有完成 COW 编码及动态验证，不声称该选做功能已实现。

---

### 扩展练习 Challenge 2：用户程序预加载机制分析

**负责人：** 2411046-梁家瑞（成员 A）

Lab5 的用户程序在构建内核时就被编译为二进制，再由链接过程作为数据嵌入内核镜像，并形成 `_binary_obj___user_*_out_start`、`_size` 等符号。QEMU 将内核镜像装入物理内存时，用户程序字节已随内核一起进入内存；之后 `user_main -> kernel_execve -> do_execve -> load_icode` 从这些内核符号取得 ELF 内容，复制到新建的用户页中，而不是从磁盘文件读取。

常用操作系统通常由 `exec` 经文件系统打开可执行文件、建立文件映射，并经常采用按需分页，页面在首次访问时才从文件或页缓存装入。Lab5 的程序集合编译时固定并随内核整体驻留；常用系统则运行时动态选择文件并可延迟装入。原因是本实验尚未实现完整文件系统，采用嵌入方式可以把重点放在 ELF 装载、特权级切换、系统调用和进程生命周期上，代价是镜像变大、程序不能动态增删、内存利用率也低于按需加载。

---

## 五、测试与验证

### 5.1 模块级验证

#### 成员 A（2411046-梁家瑞）：静态核验与构建边界（2026-12-01）

- `git diff --check` 通过，成员 A 的 `function3` 标注均已将 `YOUR CODE` 替换为 `2411046`；
- 静态核对普通 `fork` 独立复制、`CLONE_VM` 共享、`mm_count`、子进程 `pgdir`、父子返回值和失败回滚路径；
- 使用 WSL 登录环境中的现有 RISC-V 工具链完成编译，全部 C/汇编编译单元成功；当时尚缺 `do_execve` 和 `do_wait`，链接停在这两个符号。模块集成后的运行结果见 5.2 和 5.3 节。

#### 成员 C（2411041-李培涛）：编译与 QEMU 4.1.1 隔离实测（2026-12-01）

1. **模块二接入前的构建命令**（`code/labcodes/lab5/lab5_new`）：
   ```sh
   make clean
   make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"
   ```
   实测结果：全部内核与用户态 `.c`/`.S` 文件编译通过（仅上游 `user/testbss.c:29` 故意越界写触发 GCC 15 `-Warray-bounds` 警告）；当时链接阶段仅提示缺少 `do_execve` 与 `do_wait`，成员 C 与前置迁移符号全部解析无误。

2. **临时副本隔离运行（QEMU 4.1.1，不提交桩文件）**：
   在临时副本中以最小 `do_wait`/`do_execve` 桩替代模块二未合入符号并在 QEMU 上自检，实际串口关键输出如下：
   ```text
   memory management: default_pmm_manager
   physical memory map: memory: 0x0000000080000000, [0000000080000000, 0000000087ffffff].
   check_alloc_page() succeeded!
   check_pgdir() succeeded!
   check_boot_pgdir() succeeded!
   use SLOB allocator
   kmalloc_init() succeeded!
   check_vma_struct() succeeded!
   check_vmm() succeeded.
   ++ setup timer interrupts

   === [Member C Verification] Start ===
   !
   [Member C] Module 1 (exception_handler + syscall + sys_*) PASS
   Load page fault
   [Member C] Free pages before=31585, after=31585
   [Member C] Module 4 (do_yield + do_kill + do_exit + orphan + mm free + fault kill) PASS
   === [Member C Verification] ALL PASSED ===
   ```
   这次隔离运行验证了异常分发、退出、唤醒和孤儿过继。子线程及孙线程回收前后均有 31585 个空闲页。真实用户 ELF 的陷入与返回随后由成员 B 用双 GDB 观测。

#### 成员 B（2412727-刘蔚霖）：局部回归与动态验证（2026-12-01）

- `exit` 验证阻塞等待、按 PID 读取退出码、重复等待失败；`badarg` 验证非法退出码指针；`waitkill` 和 `forktree` 在同一环境单独运行，用户后代全部退出并通过内存检查。
- 在临时副本中额外运行 `execprobe`。非法地址返回 `-E_INVAL`；将有效 ELF 的入口改为未映射地址后返回 `-E_INVAL_ELF`，原程序继续运行；恢复入口后，用同一个 PID 成功运行新映像 `hello`，最后通过 `init check memory pass.`。
- `testbss` 和 `forktest` 在评分外再次独立启动，均打印 `init check memory pass.`。大 BSS 的多页表回收和 32 子进程的 PCB 批量回收均通过检查。

### 5.2 整机启动与资源回收

成员 B 在 Ubuntu 24.04/aarch64 使用 RISC-V GCC 13.2.0、QEMU 4.1.1 和默认 OpenSBI v0.4 进行验收。macOS 上的 QEMU 11.1.2 使用默认 OpenSBI 1.8.1 时，工程原有启动参数使固件下一跳为 0。在 Linux 中将 `riscv64-unknown-elf-gcc` 所在目录加入 `PATH` 后执行以下命令。工作目录为 `code/labcodes/lab5/lab5_new`。

```sh
export QEMU=/opt/qemu-build/riscv64-softmmu/qemu-system-riscv64
export DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"
make -j4
make qemu
```

```text
kernel_execve: pid = 2, name = "hello".
Hello world!!.
I am process 2.
hello pass.
all user-mode processes have quit.
init check memory pass.
```

前三行串起了同一个 PID 的两个执行阶段。内核装载 `hello` 时记录 PID 2，用户程序调用 `getpid()` 后也读到 2。最后一行出现在 `init_main` 的进程数、链表和内存计数断言之后，此时用户进程已全部回收。

![图 1　QEMU 中 hello 以 PID 2 运行，退出后内核内存检查通过](./images/lab5-make-qemu.png)

### 5.3 整机评分

在同一环境下运行 `make GDB=gdb-multiarch GRADE_TMP="$(mktemp -d)" grade`。评分脚本在临时副本中注入 Process Create、Syscall 和 Process Control 三项内核检查，并逐个构建、运行 13 个用户程序。每个程序的行为检查占 7 分，通用输出检查占 3 分。

```text
forktest:                (s)
  -check result:                             OK
  -check output:                             OK
Total Score: 130/130
```

![图 2　make grade 的末三项测试通过，总分 130/130](./images/lab5-make-grade.png)

`testbss` 的评分项检查 BSS 初值及越界写时的输出。首轮运行已经出现预期输出，但随后的内核空闲页断言仍然失败。修复页表回收后，单独启动 `testbss`，串口继续输出到 `init check memory pass.`。这一步验证了用户程序结束后的资源状态。

---

## 六、实验总结与收获

### 对操作系统的理解

首个用户程序能否运行取决于 ELF 入口、请求的页权限和特权状态能否同时满足。双 GDB 里同一个 `ecall` 的用户 PC 先写到 `sepc`，由客体内核前移 4 字节，再由 `sret` 使用新的地址返回。两个栈通过 `sscratch` 交接，使陷入时仍可在可信的内核栈上处理请求。用户态参数还要经过 VMA 与 PTE 检查，进程私有页和内核对象则需要分别核对生命周期。

本实验的 ELF 由链接器嵌入内核，装载时立即分配用户页。普通 `fork` 逐页复制，进程管理在单核环境运行。文件系统按需分页、编码并验证 COW、多核同步和完整信号机制属于这里尚未覆盖的实现。

### AI 协作开发的经验

成员 C 先核对真实 ABI 和评分断言，再用隔离 QEMU 验证异常分发、退出与过继。成员 A 依据实际接口完成地址空间复制与失败回滚，AI 辅助整理报告。成员 B 集成时用真实串口日志区分固件未启动、用户用例未达到预期和退出后资源回收失败。首轮 `testbss` 已满足评分脚本里的输出匹配，但完整串口仍有内存断言失败。保留宿主、客体与串口观测，以及评分和独立回归两组结果，才能把实现结论追溯到具体步骤。
