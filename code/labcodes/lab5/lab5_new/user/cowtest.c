#include <stdio.h>
#include <ulib.h>

// 独立页分别观察用户写入和 waitpid 的内核写回。
static volatile int value __attribute__((aligned(4096))) = 7;
static int status __attribute__((aligned(4096)));

int main(void)
{
    int child = fork();
    assert(child >= 0);
    if (child == 0)
    {
        assert(value == 7);
        int grandchild = fork();
        assert(grandchild >= 0);
        if (grandchild == 0)
        {
            assert(value == 7);
            value = 11;
            value++;
            exit(value);
        }
        assert(waitpid(grandchild, &status) == 0 && status == 12);
        assert(value == 7);
        value = 19;
        exit(value);
    }
    value = 31;
    int code;
    assert(waitpid(child, &code) == 0 && code == 19);
    assert(value == 31 && *(volatile int *)&status == 0);
    cprintf("cowtest pass.\n");
    return 0;
}
