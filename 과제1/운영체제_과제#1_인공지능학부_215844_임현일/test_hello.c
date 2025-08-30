#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>

#define SYS_HELLO 548

int main() {
    long ret = syscall(SYS_HELLO);
    printf("sys_hello returned: %ld\n", ret);
    return 0;
}


