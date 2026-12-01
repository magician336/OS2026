#include <stdio.h>
#include <ulib.h>

int zero;

int
main(void) {
    // C 的除零行为未定义，这里直接执行 divw，检查 RISC-V 规定的结果。
    int value;
    asm volatile ("divw %0, %1, %2" : "=r"(value) : "r"(1), "r"(zero));
    cprintf("value is %d.\n", value);
    assert(value == -1);
    return 0;
}

