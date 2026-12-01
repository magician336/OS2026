# Lab5 Prompt 记录

本文件按成员记录 Lab5 使用 AI 的范围、提示词及验证过程。成员 C 记录骨架迁移和模块一、四，成员 A 记录报告整理，成员 B 记录模块二、双 GDB 和全组集成。

---

## Prompt C：用户态系统调用（模块一）与进程控制（模块四）+ 前置双向 `RESTORE_ALL`（2411041-李培涛）

### Prompt C-1：用户态系统调用模块（功能模块一）与前置 `RESTORE_ALL` 升级

~~~text
[PROMPT]
任务：
在 `code/labcodes/lab5/lab5_new` 中完成 Lab5 前置双向异常返回宏升级与功能模块一（用户态系统调用）：
1. 在 `kern/trap/trapentry.S` 中迁移 lab3 的 `__alltraps` 调用尾部，并将 `RESTORE_ALL` 扩充为支持 U 态 / S 态双向异常返回的完整上下文恢复宏；
2. 在 `kern/trap/trap.c` 中迁移 lab3/lab4 的 `interrupt_handler`（保留时钟中断并在 `current != NULL` 时置位 `current->need_resched = 1`），并实现/更新 `exception_handler(struct trapframe *tf)` 以支持用户态 `ecall` 系统调用路由及用户态非法访存/缺页/非法指令异常终止；
3. 在 `kern/syscall/syscall.c` 中实现 9 个 `sys_*` 处理函数与 `syscall()` 统一分发入口。

操作要求：
- 直接修改项目中的实际文件，而非仅输出代码片段；
- 保留 `trapentry.S` 的 `SAVE_ALL`、`forkrets`、`__trapret` 以及 `trap.c` 的 `idt_init`、`trap_in_kernel`、`print_trapframe`、`trap_dispatch`、`trap` 既有代码；
- 保留 `syscall.c` 既有的 `syscalls[]` 分发表和 `NUM_SYSCALLS` 定义，并在标注区把 `YOUR CODE` 替换为学号 `2411041`；
- 不修改成员 A（模块三）和成员 B（模块二）负责的函数实现。

输出要求：
- 严格依据当前工程的真实头文件、结构体字段与测试断言实现；
- 修改完成后通过 `make` 验证相关编译单元无错误编译通过，并在不污染仓库的前提下用 QEMU 4.1.1 对模块一路径做真机隔离验证。

[RELY]
1. `kern/trap/trapentry.S` 的 `SAVE_ALL` 约定：
   - U 态陷入前 `sscratch` 保存内核栈顶，S 态陷入前 `sscratch == 0`；
   - `SAVE_ALL` 压栈 36 个 `REGBYTES`（`x0..x31` 位于 `0..31`，`sstatus` 位于 `32`，`sepc` 位于 `33`，`stval` 位于 `34`，`scause` 位于 `35`），并将 `sscratch` 清零。
2. `kern/trap/trap.h`：
   - `struct trapframe { struct pushregs gpr; uintptr_t status; uintptr_t epc; uintptr_t tval; uintptr_t cause; };`
   - `bool trap_in_kernel(struct trapframe *tf);`（已实现：`return (tf->status & SSTATUS_SPP) != 0;`）
3. `user/libs/syscall.c` 与 `libs/unistd.h` 的系统调用 ABI：
   - 系统调用号在 `a0`，最多 5 个参数在 `a1..a5`，返回值写回 `a0`；
   - 系统调用号：`SYS_exit(1)`, `SYS_fork(2)`, `SYS_wait(3)`, `SYS_exec(4)`, `SYS_yield(10)`, `SYS_kill(12)`, `SYS_getpid(18)`, `SYS_putc(30)`, `SYS_pgdir(31)`。
4. `kern/process/proc.h` 与 `kern/mm/vmm.h` 可调用接口：
   - `extern struct proc_struct *current;`
   - `int do_exit(int error_code);`
   - `int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf);`
   - `int do_wait(int pid, int *code_store);`
   - `int do_execve(const char *name, size_t len, unsigned char *binary, size_t size);`
   - `int do_yield(void);`
   - `int do_kill(int pid);`
   - `bool user_mem_check(struct mm_struct *mm, uintptr_t start, size_t len, bool write);`
   - `void cputchar(int c);`（`libs/stdio.h`）
5. `libs/error.h` 错误码：`-E_INVAL`、`-E_KILLED`；`libs/riscv.h` 异常号：`CAUSE_USER_ECALL`、`CAUSE_SUPERVISOR_ECALL`、`CAUSE_BREAKPOINT`、`CAUSE_ILLEGAL_INSTRUCTION`、`CAUSE_*_ACCESS`、`CAUSE_*_PAGE_FAULT` 等。
6. `kern/mm/pmm.c` 当前未实现 Sv39 的 `print_pgdir()`，而 `user/pgdir.c` 仅检查 `sys_pgdir()` 正常返回。
7. `tools/test_lab5.c` 断言：
   - `CAUSE_USER_ECALL` + `SYS_getpid` 时，`tf.epc` 增加 4 且 `tf.gpr.a0 == current->pid`；
   - `CAUSE_USER_ECALL` + 非法调用号 `0` 时，`tf.gpr.a0 == -E_INVAL`（不得 panic）。

[GUARANTEE]
必须实现或更新的接口：
- `RESTORE_ALL` 宏与 `__alltraps` 尾部调用（`kern/trap/trapentry.S`）
- `static void interrupt_handler(struct trapframe *tf);`（`kern/trap/trap.c`）
- `void exception_handler(struct trapframe *tf);`（`kern/trap/trap.c`，需非 static，供 `tools/test_lab5.c` 直接调用）
- `static int sys_exit(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_fork(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_wait(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_exec(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_yield(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_kill(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_getpid(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_putc(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `static int sys_pgdir(uint64_t arg[]);`（`kern/syscall/syscall.c`）
- `void syscall(void);`（`kern/syscall/syscall.c`）

允许添加：仅限上述文件内的头文件包含与 `static` 前向声明，不改动任何公开函数签名。

[SPECIFICATION]
## RESTORE_ALL (kern/trap/trapentry.S)
Pre-Condition:
- `sp` 指向有效的 36 槽位 `struct trapframe`。
Post-Condition:
- 恢复 `sstatus`、`sepc` 以及 `x1, x3..x31`，最后恢复 `x2(sp)`；
- Case 1（返回 U 态，保存的 `sstatus & SSTATUS_SPP == 0`）：将 `sp + 36 * REGBYTES` 写入 `sscratch`，保证下次用户态陷入内核时 `SAVE_ALL` 能切回内核栈；
- Case 2（返回 S 态，保存的 `sstatus & SSTATUS_SPP != 0`）：不改写 `sscratch`（保持为 0）。

## exception_handler (kern/trap/trap.c)
Pre-Condition:
- `tf` 为当前异常帧；`CAUSE_USER_ECALL` 触发时 `current != NULL` 且 `current->tf == tf`。
Post-Condition:
- Case 1（`CAUSE_USER_ECALL`）：将 `tf->epc += 4`，然后调用 `syscall()`；
- Case 2（`CAUSE_BREAKPOINT` 且 `trap_in_kernel(tf)` 且 `tf->gpr.a7 == 10`）：兼容内核态 `ebreak` 系统调用路径，推进 `tf->epc` 并调用 `syscall()`；
- Case 3（`CAUSE_ILLEGAL_INSTRUCTION` 或普通 `CAUSE_BREAKPOINT` 且位于内核态）：打印异常地址并按 RV64GC 压缩/32 位指令宽度推进 `tf->epc`；
- Case 4（用户态触发缺页、访存越界、地址未对齐、非法指令或其他未处理异常）：打印异常类型并调用 `do_exit(-E_KILLED)` 终止违规用户进程，禁止返回后重复触发异常或继续执行后续代码；
- Case 5（内核态触发不可恢复访存/缺页异常）：打印 `trapframe` 并 `panic`。

## syscall 与 sys_* (kern/syscall/syscall.c)
Pre-Condition:
- `current != NULL` 且 `current->tf != NULL`。
Post-Condition:
- 从 `current->tf->gpr.a0` 读取调用号 `num`，从 `a1..a5` 读取参数数组 `arg[0..4]`；
- Case 1（`0 <= num < NUM_SYSCALLS` 且 `syscalls[num] != NULL`）：调用 `syscalls[num](arg)` 并将返回值写入 `current->tf->gpr.a0`；
- Case 2（编号负数、越界或表项为空）：不得 panic，必须将 `-E_INVAL` 写入 `current->tf->gpr.a0`；
- `sys_fork` 传入 `clone_flags = 0`、`stack = current->tf->gpr.sp`、`tf = current->tf`；
- `sys_wait` 当 `store != NULL && current->mm != NULL` 且 `!user_mem_check(current->mm, (uintptr_t)store, sizeof(int), 1)` 时直接返回 `-E_INVAL`，否则转发 `do_wait(pid, store)`；
- `sys_exec` 将 `arg[0..3]` 依次转为 `(name, len, binary, size)` 转发 `do_execve`；
- `sys_exit`/`sys_yield`/`sys_kill`/`sys_getpid`/`sys_putc`/`sys_pgdir` 分别落地对应内核语义并返回状态码。
~~~

- **事实来源**：全部宏名、结构体字段、函数签名与错误码均核对自 `code/labcodes/lab5/lab5_new` 下的 `kern/trap/trapentry.S`、`kern/trap/trap.h`、`kern/trap/trap.c`、`kern/syscall/syscall.c`、`kern/process/proc.h`、`kern/mm/vmm.h`、`libs/unistd.h`、`libs/error.h`、`libs/riscv.h`、`user/libs/syscall.c`、`tools/test_lab5.c`。
- **后续联调**：模块二接入后，成员 B 用双 GDB 记录了 `hello` 的 `ecall` 和 `sret`，见实验报告第四章。
- **验证映射**：已在 QEMU 4.1.1 隔离自检中实测 `CAUSE_USER_ECALL`（`SYS_getpid`/`SYS_putc`/`SYS_pgdir`/`SYS_yield`/`SYS_kill`/`SYS_wait`/`SYS_exec`）、非法号 `0/-1/999` 返回 `-E_INVAL`、`sys_wait` 拦截内核指针 `0xC0000000`、以及 U 态 `CAUSE_LOAD_PAGE_FAULT` 触发 `do_exit(-E_KILLED)`。

---

### Prompt C-2：其余系统调用与进程控制模块（功能模块四）

~~~text
[PROMPT]
任务：
在 `code/labcodes/lab5/lab5_new/kern/process/proc.c` 的 `//lab5 function4 YOUR CODE` 标注区实现功能模块四的三个进程控制函数：`do_exit`、`do_yield`、`do_kill`，并与调度器、进程树关系链和用户地址空间回收机制保持一致。

操作要求：
- 直接修改 `kern/process/proc.c` 的 `function4` 标注区，将 `YOUR CODE` 替换为学号 `2411041`；
- 不修改 `proc.h` 的公开声明，不改动成员 A（`function3`）和成员 B（`function2`）的标注区内容；
- 保留 `set_links`、`remove_links`、`find_proc`、`setup_pgdir`、`put_pgdir` 等既有代码。

输出要求：
- 严格满足下列上下文与行为规格，保证关中断临界区保护与资源释放顺序正确；
- 完成后编译并通过 QEMU 4.1.1 隔离测试验证 `do_yield`、`do_kill`、`do_exit`、孤儿进程过继与用户页回收零泄漏。

[RELY]
1. `kern/process/proc.h`：
   - 状态枚举：`PROC_UNINIT`, `PROC_SLEEPING`, `PROC_RUNNABLE`, `PROC_ZOMBIE`
   - 标志与等待状态：`PF_EXITING`, `WT_CHILD`, `WT_INTERRUPTED`
   - `struct proc_struct` 相关字段：`state`, `pid`, `need_resched`, `parent`, `mm`, `pgdir`, `flags`, `exit_code`, `wait_state`, `cptr`, `yptr`, `optr`
   - 全局指针：`idleproc`, `initproc`, `current`
2. `kern/mm/pmm.h` / `kern/mm/vmm.h` / `libs/riscv.h` / `kern/sync/sync.h` / `kern/schedule/sched.h`：
   - `boot_pgdir_pa`、`lsatp(uintptr_t pgdir)`、`flush_tlb()`
   - `mm_count_dec(struct mm_struct *mm)`、`exit_mmap(struct mm_struct *mm)`、`put_pgdir(struct mm_struct *mm)`、`mm_destroy(struct mm_struct *mm)`
   - `find_proc(int pid)`、`wakeup_proc(struct proc_struct *proc)`、`schedule(void)`
   - `local_intr_save(x)` / `local_intr_restore(x)`
3. `kern/trap/trap.c` 第 140-150 行：
   - 用户态 trap 返回前会检查 `if (current->flags & PF_EXITING) do_exit(-E_KILLED);` 和 `if (current->need_resched) schedule();`。
4. `tools/test_lab5.c` 断言：
   - `do_yield() == 0 && current->need_resched`
   - `do_kill(-1) == -E_INVAL`

[GUARANTEE]
必须实现的接口（`kern/process/proc.c`）：
```c
int do_exit(int error_code);
int do_yield(void);
int do_kill(int pid);
```
不得新增额外全局符号或改动其他模块接口。

[SPECIFICATION]
## do_exit
Pre-Condition:
- `current` 为当前运行进程，其内核栈与 PCB 在函数返回前仍在使用，不得由本函数直接释放。
Post-Condition:
- Case 1（`current == idleproc` 或 `current == initproc`）：直接 `panic`，禁止系统关键进程退出；
- Case 2（`current->mm != NULL`）：先调用 `lsatp(boot_pgdir_pa)` 与 `flush_tlb()` 切换回内核页表，再调用 `mm_count_dec(mm)`；仅当引用计数归零时依次调用 `exit_mmap(mm)`、`put_pgdir(mm)`、`mm_destroy(mm)`；最后将 `current->mm = NULL`；
- 将 `current->state` 置为 `PROC_ZOMBIE`，`current->exit_code = error_code`；
- 在 `local_intr_save`/`local_intr_restore` 临界区内：
  - 若 `current->parent != NULL && current->parent->wait_state == WT_CHILD`，调用 `wakeup_proc(current->parent)`；
  - 遍历 `current->cptr` 链表，将全部残留子进程摘下并头插到 `initproc->cptr`，更新每个子进程的 `parent = initproc` 及 `yptr`/`optr` 双向指针；若某个过继子进程已是 `PROC_ZOMBIE` 且 `initproc->wait_state == WT_CHILD`，调用 `wakeup_proc(initproc)`；
- 退出临界区后调用 `schedule()`；`do_exit` 永不返回，末尾 `panic` 兜底。

## do_yield
Pre-Condition:
- `current != NULL`。
Post-Condition:
- 将 `current->need_resched = 1`，返回 `0`。

## do_kill
Pre-Condition:
- 传入任意整型 `pid`。
Post-Condition:
- 在关中断临界区内调用 `find_proc(pid)`：
  - Case 1（未找到进程，含 `pid <= 0`）：返回 `-E_INVAL`；
  - Case 2（目标进程尚未置位 `PF_EXITING`）：置位 `proc->flags |= PF_EXITING`；若 `proc->wait_state & WT_INTERRUPTED` 为真则调用 `wakeup_proc(proc)`；返回 `0`；
  - Case 3（目标进程已置位 `PF_EXITING`）：返回 `-E_KILLED`。
~~~

- **事实来源**：核对自 `code/labcodes/lab5/lab5_new` 的 `kern/process/proc.h`、`kern/process/proc.c`、`kern/mm/vmm.h`、`kern/trap/trap.c`、`tools/test_lab5.c`。
- **后续联调**：`do_wait` 接入后，`exit`、`spin`、`forktest` 通过整机评分，`waitkill` 另行运行并通过内存检查。
- **验证映射**：已在 QEMU 4.1.1 隔离自检中实测 `do_yield`、`do_kill(-1)`、唤醒 `WT_CHILD` 沉睡子进程、重复 `do_kill` 返回 `-E_KILLED`、`do_exit` 释放真实用户 `mm` 并保持空闲页数守恒（31585 -> 31585）、以及孙进程自动过继给 `initproc`。

### 提示词与构建迭代记录（成员 C）

本次实现本身一次满足全部行为规格，但在构建与迁移验证中发现并修复了 3 个骨架/工具链适配点：
1. `default_pmm.c` 迁入的 `free_area` 原带 `static`，与 `default_pmm.h` 的 `extern free_area_t free_area;` 冲突 -> 去掉 `static`。
2. `kmalloc.c:92` 传入 `unsigned long` 给 `kva2page(void *)` 在 GCC 15.2 下报 `-Wint-conversion` -> 补强显式 `(void *)kva`。
3. `Makefile:172` 在 `--format=binary $(USER_BINS)` 后使用 `--format=default`，在 multilib GNU ld 2.45 上回退至 `elf32-littleriscv` 引发链接失败/段错误 -> 改为显式 `--format=elf64-littleriscv`。

---

## Prompt A：复制用户进程模块（功能模块三）与 Challenge（2411046-梁家瑞）

### Prompt A-1：实验报告结构检查与文字润色

[PROMPT]

**任务**：按照“实验报告模板.md”检查并润色 Lab5 成员 A 实验报告的结构。报告内容仅覆盖复制用户进程模块、COW 设计分析和用户程序预加载分析。

**操作要求**：不得生成、修改或声称生成实验代码；不得虚构编译、QEMU 或 grade 结果；只调整标题层级、段落顺序和文字表达，保留本人给出的事实与结论。

**输出要求**：使用 Markdown，保持“基本信息—目的—环境—整体逻辑—内容与实现—测试—总结”的模板结构。

[RELY]

可以依赖本人提供的四个函数说明、实际代码片段、Challenge 分析、静态检查结果和集成状态；信息不足处保留“待集成验证”，不得自行补造结果。

[GUARANTEE]

必须保留并组织以下章节：`copy_range`、`dup_mmap`、`copy_mm`、`do_fork`、COW 状态转换、用户程序预加载问题、测试边界、重要知识点、未覆盖知识点。

[SPECIFICATION]

#### 报告结构检查与润色

**Pre-Condition**：输入为本人已完成的 Lab5 成员 A 报告草稿和真实验证记录。

**Post-Condition**：报告章节完整、术语统一、函数关系清楚，所有结论均可追溯到本人提供的内容。

- **Case 1**：遇到重复内容时合并表达，但不删除实验要求中的必答项。
- **Case 2**：遇到尚未执行的动态测试时明确标注待验证，不改写成“已通过”。

**Requirements**：AI 使用范围只能体现为实验报告结构检查与文字润色。

### 提示词与构建记录（成员 A）

本次 AI 仅辅助检查和润色实验报告结构，未用于生成或修改代码。成员 A 根据实验指导、真实函数声明和工程数据结构完成代码后，自行核对了 `do_fork -> copy_mm -> dup_mmap -> copy_range` 调用链及失败回滚路径。使用 WSL 登录环境加载现有 RISC-V 工具链后，全部 C/汇编编译单元成功；最终链接仅因成员 B 尚未实现 `do_execve`、`do_wait` 而停止。成员 A 的这次记录截至编译阶段，整机复验结果见实验报告第五章。

---

## Prompt B：创建加载第一个用户进程模块（功能模块二）与最终集成（2412727-刘蔚霖）

<a id="member-b-prompt"></a>

### Prompt B-1 初始任务与四段式对应

下文摘录本轮任务的整理稿。

> 在现有本地项目完成基础上，保留本人完成的内容，保留报告中已完成的的基本内容和方向。以 lab5 分支的分工和已有代码为准，检查现状，完成缺失的实现与报告内容，并验证成员 B 的工作。请用中文简要给出完成内容、文件位置和验证结果。

以下按课程模板整理上述委托和报告中明确的验收要求。

**[PROMPT]** 在用户完成基础上，完成成员 B 的模块二、双 GDB 分支任务与整机集成。检查八个指定函数的实际现状，补齐首个用户程序的装载、上下文切换、退出及回收。补齐 `report.md` 和 `prompt.md` 的实际缺项。

**[RELY]** 以 `lab5` 分支报告及已有代码为准，复用 `proc.c` 中的 Lab4 内核线程基线、成员 A 的复制逻辑、成员 C 的系统调用和退出逻辑。用 `proc.h`、`pmm.c`、`vmm.c`、`trapentry.S`、`user/libs/syscall.c` 和 `tools/grade.sh` 核对接口与评分条件。

**[GUARANTEE]** 保护已有本地工作内容和成员 A、B、C 的实现及报告记录。在实际 QEMU 和 GDB 中采集结果，保留失败现象和环境差异。沿用分支的评分脚本及断言。

**[SPECIFICATION]** 验证启动 `hello`，检查 ELF 段内容、BSS、用户/内核栈切换、非法缓冲区、指定或任意子进程等待、孤儿过继和资源回收。用宿主 GDB 和客体 GDB 记录 `ecall`、`sret` 的翻译与实际执行。运行 `make qemu`、`make grade`。

### 实现与验证迭代（成员 B）

1. 核对分支和函数，沿用 `alloc_proc` 的整块清零与 `kernel_thread` 的 S 态入口；实现 `wait`、ELF 装载、首进程返回，并以 `hello` 和双 GDB 验证。
2. macOS 原环境遇到 OpenSBI 下一跳和 BSD `expr` 不兼容，切换已有 Linux/QEMU 4.1.1 调试环境。GCC 13 需要显式启用 `zifencei`，按交叉编译器实际配置设置 `DEFS`。
3. 首轮评分 `116/130`，串口揭示 `forktest` 的 SLOB 整页回收缺项、`testbss` 的页表目录回收缺项，以及 `divzero` 的 C 未定义行为；修复后重新验证到 `130/130`。另外运行 `forktree`、`waitkill`、`testbss`、`forktest` 和临时 `execprobe` 检查回收与装载回滚。
