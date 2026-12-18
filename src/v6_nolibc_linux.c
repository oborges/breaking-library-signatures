/* v6_nolibc_linux.c  --  (LINUX ONLY) FREESTANDING, raw syscalls, no libc.
 *
 * Build:  cc -nostdlib -static -ffreestanding -fno-stack-protector -O2 \
 *            -o build/v6_nolibc src/v6_nolibc_linux.c
 *
 * STATIC SIGNATURE:  {}  -- no PLT, no GOT imports, no undefined symbols, no
 * crossings of the .text boundary at all. The ONLY interactions with the outside
 * world are the raw kernel syscalls write(2) and exit(2): the irreducible floor
 * discussed in the README. You cannot remove these without not doing I/O.
 *
 * For simplicity this variant computes isqrt(16) with no argv parsing (getting
 * argv without the C runtime needs stack asm and is beside the point here).
 * macOS does not permit stable raw syscalls from user code, so this is Linux-only
 * and is built inside the container image, not on the Mac.
 */
#include <stddef.h>

#if defined(__x86_64__)
static long sys_write(long fd, const void *buf, long n) {
    long ret;
    register long rdx asm("rdx") = n;
    asm volatile("syscall" : "=a"(ret)
                 : "a"(1), "D"(fd), "S"(buf), "r"(rdx)
                 : "rcx", "r11", "memory");
    return ret;
}
__attribute__((noreturn)) static void sys_exit(long code) {
    asm volatile("syscall" : : "a"(60), "D"(code) : "memory");
    __builtin_unreachable();
}
#elif defined(__aarch64__)
static long sys_write(long fd, const void *buf, long n) {
    register long x0 asm("x0") = fd;
    register long x1 asm("x1") = (long) buf;
    register long x2 asm("x2") = n;
    register long x8 asm("x8") = 64;       /* __NR_write */
    asm volatile("svc #0" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x8) : "memory");
    return x0;
}
__attribute__((noreturn)) static void sys_exit(long code) {
    register long x0 asm("x0") = code;
    register long x8 asm("x8") = 94;       /* __NR_exit_group */
    asm volatile("svc #0" : : "r"(x0), "r"(x8) : "memory");
    __builtin_unreachable();
}
#else
#error "v6 supports x86_64 and aarch64 Linux only"
#endif

static long my_isqrt(long n) {
    if (n <= 0) return 0;
    long x = n, y = (x + 1) / 2;
    while (y < x) { x = y; y = (x + n / x) / 2; }
    return x;
}
static int my_itoa(long v, char *out) {
    char tmp[32]; int i = 0;
    unsigned long u = (unsigned long) v;
    if (u == 0) tmp[i++] = '0';
    while (u) { tmp[i++] = (char)('0' + (u % 10)); u /= 10; }
    int j = 0;
    while (i) out[j++] = tmp[--i];
    return j;
}

void _start(void) {
    long n = 16;
    long r = my_isqrt(n);
    char buf[64]; int p = 0;
    p += my_itoa(n, buf + p);
    buf[p++] = ' ';
    p += my_itoa(r, buf + p);
    buf[p++] = '\n';
    sys_write(1, buf, p);
    sys_exit(0);
}
