#include <linux/kernel.h>
#include <linux/syscalls.h>

SYSCALL_DEFINE0(hello) {
    printk(KERN_INFO "Hello, Hyeonil!\n");
    printk(KERN_INFO "Student ID: 215844\n");
    return 0;
}
