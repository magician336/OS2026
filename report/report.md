# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab 5: 用户程序 |
| **小组成员** | 2411046-梁家瑞、2412727-刘蔚霖、2411041-李培涛 |
| **完成日期** | 2026-12-01（骨架导入、分工确认与成员 C 模块一/四完成）；最终集成完成日期【待填写】 |

### 小组分工

本次 Lab5 明确调整最终统筹职责：**2411041-李培涛不再负责最终统筹，最终集成联调、整机验收与报告汇总交付由 2412727-刘蔚霖（成员 B）统筹负责**。

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2411041-李培涛（成员 C） | 前期骨架搭建（创建 `lab5` 分支、导入 `lab5_new` 骨架、迁移 lab2/3/4 基线代码、将 `kern/trap/trapentry.S` 的 `RESTORE_ALL` 扩充为用户态/内核态双向返回版）；**功能模块一**：用户态系统调用（`kern/trap/trap.c` 的 `exception_handler()`，`kern/syscall/syscall.c` 的 `syscall()` 与 9 个 `sys_*` 分发函数）；**功能模块四**：其余系统调用/进程控制（`kern/process/proc.c` 的 `do_exit()`、`do_yield()`、`do_kill()`） |
| 2411046-梁家瑞（成员 A） | **功能模块三**：复制用户进程（`kern/mm/pmm.c` 的 `copy_range()`、`kern/mm/vmm.c` 的 `dup_mmap()`、`kern/process/proc.c` 的 `copy_mm()` 与 `do_fork()`）；**Challenge 2**（说明用户程序何时被预先加载到内存中，与常用操作系统的加载有何区别及原因）；**Challenge 1**（Copy on Write 机制设计分析与状态转换，选做编码） |
| 2412727-刘蔚霖（成员 B，**本次最终统筹**） | **功能模块二**：创建加载第一个用户进程（`kern/process/proc.c` 的 `alloc_proc()`、`kernel_thread()`、`do_wait()`、`init_main()`、`user_main()`、`kernel_execve()`、`do_execve()`、`load_icode()`）；**分支任务**：双重 GDB 调试 `ecall`/`sret` 系统调用与返回流程；**最终统筹与交付**：三模块合入后的接口集成、整机 `make qemu`/`make grade` 联调验收与截图采集、`report.md`/`prompt.md` 汇总终审与提交 |

**实验报告分工：** 各成员撰写本人负责模块的功能描述、四段式最终提示词、实现迭代过程及本模块局部验证证据；由本次统筹人**成员 B（2412727-刘蔚霖）**在三模块合入后补全实验整体逻辑分析、整机测试与验证（含 `make qemu` 和 `make grade` 截图）以及实验总结与收获，并完成最终核验交付。

**模块交接契约（重要）：**
- `kern/process/proc.c` 内已按骨架标注区清晰隔离：`//lab5 function2 YOUR CODE` 归成员 B，`//lab5 function3 2411046` 归成员 A（已完成），`//lab5 function4 2411041` 归成员 C（已完成）。
- `alloc_proc`、`kernel_thread`、`copy_mm`、`do_fork`、`init_main` 处已预置本组 lab4 基线代码并标注“待对应成员按 lab5 更新”，确保仓库在部分模块未合入时所有编译单元可独立编译检查，成员 A/B 拉取分支后直接在各自标注区演进即可。
- 模块一的 `exception_handler` 同时支持标准 `CAUSE_USER_ECALL`（`tf->epc += 4; syscall();`）与 `CAUSE_BREAKPOINT`（内核态且 `a7 == 10` 时转发 `syscall()`），因此成员 B 的 `kernel_execve` 无论采用手册推荐的“构造 trapframe 跳转 `__trapret`”还是传统 `ebreak` 方案均可无缝对接；`sys_wait` 在转发 `do_wait` 前已增加 `user_mem_check` 保护，防止非法内核指针逃逸；`syscall()` 对非法/未实现系统调用号返回 `-E_INVAL` 而非 panic（符合 `tools/test_lab5.c` 断言）。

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
| 2412727-刘蔚霖（成员 B，最终统筹） | 【待填写】 | 【待填写】 | 【待填写】 | 负责模块二、分支任务与最终集成验收 |
| 2411041-李培涛（成员 C） | Windows 11 + WSL、`riscv64-unknown-elf-gcc` (xPack 15.2.0)、`riscv64-unknown-elf-ld` (GNU ld 2.45)、QEMU 4.1.1 | Antigravity | Gemini 4 | 完成骨架搭建、lab2/3/4 迁移与模块一/四实现及隔离验证 |

代码目录：`code/labcodes/lab5/lab5_new`，目标架构 RISC-V 64（Sv39 分页）。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

【待最终统筹人成员 B（2412727-刘蔚霖）在三模块集成后补全。参考主线：Lab5 围绕“用户态如何获得内核服务（模块一） -> 第一个用户进程如何被创建并首次进入 U 态（模块二） -> 用户进程如何复制自身地址空间与上下文（模块三） -> 进程如何主动让出、被终止、退出并被父进程回收（模块四 + `do_wait`）”四条主线展开，并在 `trapentry.S` 中将上下文恢复升级为支持 U/S 双向栈切换的完整版。】

### 3.2 功能的逐步实现

【待最终统筹人成员 B（2412727-刘蔚霖）在三模块集成后补全：结合四个功能模块的依赖顺序，说明为何先补齐双态 Trap 返回与系统调用框架，再打通首进程装载与进程复制，最后以退出/等待/终止闭合进程生命周期。】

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

##### 第二次迭代（QEMU 4.1.1 隔离真机验证）

使用不提交仓库的临时副本与最小桩（仅提供 `do_wait`/`do_execve` 桩函数），在 RISC-V 64 QEMU 4.1.1 上实测以下路径并全部通过：
- `CAUSE_USER_ECALL` 分发 `SYS_getpid`：`tf.epc` 由 `0x1000` 前移为 `0x1004`，`tf.gpr.a0 == current->pid`；
- 非法系统调用号 `0`、`-1`、`999`：不 panic，均返回 `-E_INVAL`；
- `SYS_putc`（串口实际输出字符 `'!'`）、`SYS_pgdir`（返回 `0`）、`SYS_yield`（置位 `need_resched`）、`SYS_kill(-1)`（返回 `-E_INVAL`）、`SYS_wait` 与 `SYS_exec` 转发；
- 挂载真实用户 `mm` 后调用 `SYS_wait(0, (void *)0xC0000000)`：`user_mem_check` 拦截内核地址并返回 `-E_INVAL`；
- 模拟 U 态 `CAUSE_LOAD_PAGE_FAULT`：`exception_handler` 打印 `Load page fault` 并调用 `do_exit(-E_KILLED)` 终止子进程，退出码确认为 `-E_KILLED`。

**最终结果：**
- ✅ 模块一全部 11 个函数完成并编译通过
- ✅ 隔离真机 QEMU 4.1.1 全部用例通过
- ⏳ 真实用户态 ELF 执行 `ecall`/`sret` 完整闭环与 `make grade` 需待成员 B 模块合入后由最终统筹人成员 B 验收

---

### 功能模块二：创建加载第一个用户进程功能

**负责人：** 2412727-刘蔚霖（成员 B，本次最终统筹）

#### 模块功能描述

**需要实现/修改的函数：**

```c
static struct proc_struct *alloc_proc(void);                                   // kern/process/proc.c
int kernel_thread(int (*fn)(void *), void *arg, uint32_t clone_flags);         // kern/process/proc.c
int do_wait(int pid, int *code_store);                                         // kern/process/proc.c
static int load_icode(unsigned char *binary, size_t size);                     // kern/process/proc.c
int do_execve(const char *name, size_t len, unsigned char *binary, size_t size); // kern/process/proc.c
static int kernel_execve(const char *name, unsigned char *binary, size_t size);  // kern/process/proc.c
static int user_main(void *arg);                                               // kern/process/proc.c
static int init_main(void *arg);                                               // kern/process/proc.c
```

**功能说明：**
负责将系统从内核线程阶段推进到首个用户程序真正运行在 U 态：`alloc_proc` 补充初始化 `exit_code`/`wait_state`/`cptr`/`yptr`/`optr`；`init_main` 创建 `user_main` 并循环调用 `do_wait(0, NULL)` 回收全部用户进程及校验内存守恒；`user_main` 通过 `KERNEL_EXECVE` 宏调用 `kernel_execve`；`do_execve` 清理旧 `mm` 并调用 `load_icode` 解析 ELF、建立用户虚拟内存布局、页表和用户栈并构造 U 态 `trapframe`；`kernel_execve` 将控制流送入 `__trapret` 完成首次 `S -> U` 特权级切换。

#### 最终提示词

【待成员 B（2412727-刘蔚霖）完成后补充，并同步记录至 `prompt.md` 的 Prompt B 章节。】

#### 实现迭代过程

【待成员 B（2412727-刘蔚霖）完成后补充。】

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

已执行 `git diff --check` 并核对 `do_fork -> copy_mm -> dup_mmap -> copy_range` 调用链。首次构建因非登录 shell 未加载交叉编译器路径而停止；改用 WSL 登录环境加载现有工具链后，全部 C/汇编编译单元成功，最终链接仅因成员 B 尚未实现 `do_execve`、`do_wait` 而停止。待成员 B 模块就绪后进行整机验证。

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

##### 第一次迭代（设计与隔离真机验证）

本模块代码一次编译通过，随后在 RISC-V 64 QEMU 4.1.1 隔离验证中实测覆盖全部核心路径与边界条件：
- `do_yield()` 返回 `0` 且 `current->need_resched == 1`；
- `do_kill(-1)` 返回 `-E_INVAL`；
- 创建子线程 `child` 及孙线程 `grandchild`，给 `child` 挂载真实用户 `mm`（分配页目录、映射 `UTEXT` 物理页）并让 `child` 进入 `PROC_SLEEPING`/`WT_CHILD` 等待态；
- 对 `child` 调用 `do_kill(cpid)`：首次返回 `0`、`PF_EXITING` 置位且 `child` 被唤醒为 `PROC_RUNNABLE`；二次调用 `do_kill(cpid)` 返回 `-E_KILLED`；
- `child` 被唤醒后调用 `do_exit(0x1234)`：成功释放用户 `mm`、状态变为 `PROC_ZOMBIE`、`exit_code == 0x1234`、唤醒等待中的父进程，并将 `grandchild` 正确过继至 `initproc`（`grandchild->parent == initproc`）；
- 待 `grandchild` 也通过 `do_exit(0x5678)` 退出并回收两者 PCB/内核栈后，系统空闲页数前后严格一致：`Free pages before=31585, after=31585`，确认 `do_exit` 无任何页表或用户页泄漏。

**最终结果：**
- ✅ `do_exit`、`do_yield`、`do_kill` 实现完成并编译通过
- ✅ 隔离真机 QEMU 4.1.1 全部状态迁移、唤醒、孤儿过继与物理页守恒验证通过
- ⏳ 与模块二 `do_wait` 及用户态 `exit`/`spin`/`waitkill`/`yield` 的联调验收待成员 B 模块合入后由最终统筹人成员 B 执行

---

### 分支任务：双重 GDB 调试系统调用以及返回

**负责人：** 2412727-刘蔚霖（成员 B）

【待三模块合入后，由成员 B 在真实用户程序上执行双重 GDB 观测 `ecall`/`sret` 与 QEMU TCG 翻译流程并补充记录。】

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

### 5.1 模块级局部验证（已完成部分）

#### 成员 A（2411046-梁家瑞）：静态核验与构建边界（2026-12-01）

- `git diff --check` 通过，成员 A 的 `function3` 标注均已将 `YOUR CODE` 替换为 `2411046`；
- 静态核对普通 `fork` 独立复制、`CLONE_VM` 共享、`mm_count`、子进程 `pgdir`、父子返回值和失败回滚路径；
- 使用 WSL 登录环境中的现有 RISC-V 工具链完成编译，全部 C/汇编编译单元成功；最终链接仅因成员 B 尚未实现 `do_execve`、`do_wait` 而停止，故不虚构 QEMU/grade 结果，动态验证待成员 B 模块就绪后由最终统筹人完成。

#### 成员 C（2411041-李培涛）：编译与 QEMU 4.1.1 隔离实测（2026-12-01）

1. **仓库原状构建命令**（`code/labcodes/lab5/lab5_new`）：
   ```sh
   make clean
   make DEFS="-march=rv64imac_zicsr_zifencei -mabi=lp64"
   ```
   实测结果：全部内核与用户态 `.c`/`.S` 文件编译通过（仅上游 `user/testbss.c:29` 故意越界写触发 GCC 15 `-Warray-bounds` 警告）；链接阶段仅提示缺少成员 B 尚未实现的 `do_execve` 与 `do_wait`，成员 C 与前置迁移符号全部解析无误。

2. **临时副本隔离真机运行（QEMU 4.1.1，不提交桩文件）**：
   在临时副本中以最小 `do_wait`/`do_execve` 桩替代模块二未合入符号并运行真机自检，实际串口关键输出如下：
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
   **验证边界说明**：以上实测证明了 lab2/3/4 迁移基线、`exception_handler`、`syscall` 分发与非法号拦截、`sys_*` 转发与用户指针校验、`do_yield`/`do_kill`/`do_exit` 状态机、孤儿过继以及用户地址空间回收零泄漏在 RISC-V 64 真实 QEMU 4.1.1 下成立；成员 A 的模块三已完成并通过编译单元检查，但真实用户态程序（`hello`/`exit`/`spin`/`forktest` 等）通过硬件 `ecall`/`sret` 穿越 `RESTORE_ALL`/`SAVE_ALL` 以及 `make grade` 整机评分尚未运行，需待成员 B 合入模块二后由统筹人成员 B 统一验收。

### 5.2 整机集成验证（`make qemu` 与 `make grade`）

【待最终统筹人成员 B（2412727-刘蔚霖）完成模块二并合入后运行 `make qemu` 和 `make grade`，粘贴真实输出并在 `report/images/` 中保存并引用对应测试截图。】

---

## 六、实验总结与收获

### 对操作系统的理解

【待最终统筹人成员 B（2412727-刘蔚霖）在集成验收后汇总三位成员体会，补充：
1. 本实验重要知识点（特权级切换、用户栈/内核栈双栈切换与 `sscratch`、系统调用 ABI、ELF 装载、进程地址空间复制、僵尸/孤儿进程回收）与 OS 原理的对应关系与差异；
2. OS 原理中重要但本实验未覆盖的知识点（如从磁盘文件系统按需分页加载、真正的 COW、多核同步与抢占式调度策略、信号机制等）。】

### AI 协作开发的经验

【待最终统筹人成员 B（2412727-刘蔚霖）汇总各成员协作经验。成员 C 阶段性记录：在模块一与模块四实现前先逐行核对 `tools/test_lab5.c` 和 `user/libs/syscall.c` 的真实断言，提前规避了“非法系统调用号 panic 导致评分失败”“`sys_pgdir` 调用未定义 `print_pgdir` 导致链接失败”以及“multilib `ld --format=default` 回退 32 位目标”三类隐蔽问题，并通过临时副本隔离桩在 QEMU 4.1.1 上完成了可复核的真机验证。】
