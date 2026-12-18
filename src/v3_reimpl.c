/* v3_reimpl.c  --  BOUNDARY DISSOLUTION by reimplementation.
 *
 * atoi, sqrt and printf are all reimplemented inside .text. The only call that
 * still leaves .text is write(2) (on macOS that is still a libSystem symbol;
 * on Linux it can be a raw syscall -- see v6_nolibc_linux.c for a signature of {}).
 *
 * SIGNATURE collapses to:  { write }
 *
 * This is the strongest attack against the signature *as LIBSIG defines it*:
 * there is almost nothing left outside .text to observe. The cost is that you
 * have reimplemented standard functionality yourself. Note (see README): copying
 * existing GPL library code inward is NOT this -- that is still distribution of
 * the covered work. This variant is a genuine independent reimplementation.
 */
#include <unistd.h>
#include <stddef.h>

static long my_atol(const char *s) {
    long v = 0; int neg = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return neg ? -v : v;
}

/* integer floor-sqrt via Newton's method (exact, no FP, no library) */
static long my_isqrt(long n) {
    if (n <= 0) return 0;
    long x = n, y = (x + 1) / 2;
    while (y < x) { x = y; y = (x + n / x) / 2; }
    return x;
}

static int my_itoa(long v, char *out) {
    char tmp[32]; int i = 0, neg = v < 0;
    unsigned long u = neg ? (unsigned long)(-v) : (unsigned long) v;
    if (u == 0) tmp[i++] = '0';
    while (u) { tmp[i++] = (char)('0' + (u % 10)); u /= 10; }
    int j = 0;
    if (neg) out[j++] = '-';
    while (i) out[j++] = tmp[--i];
    return j;
}

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;
    long n = my_atol(argv[1]);
    long r = my_isqrt(n);
    char buf[80]; int p = 0;
    p += my_itoa(n, buf + p);
    buf[p++] = ' ';
    p += my_itoa(r, buf + p);
    buf[p++] = '\n';
    write(1, buf, (size_t) p);             /* only remaining external symbol */
    return 0;
}
