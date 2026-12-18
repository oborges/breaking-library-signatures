/* v5_dlopen.c  --  STATIC-RECOVERY EVASION (hide the imports).
 *
 * atoi, sqrt and printf are resolved at RUNTIME via dlopen/dlsym instead of being
 * linked as imports. A STATIC classifier (nm -u, readelf --dyn-syms, a disassembler
 * reading the PLT) no longer sees atoi/sqrt/printf at all -- only dlopen/dlsym.
 * The target names survive only as string literals, which could themselves be
 * encrypted/hashed to remove even that trace.
 *
 * STATIC SIGNATURE:  { dlopen, dlsym }      (atoi/sqrt/printf are GONE)
 *
 * BUT: at runtime the calls still cross the .text boundary into libc/libm, so a
 * DYNAMIC classifier (ltrace, Valgrind -- i.e. LIBSIG itself) still records
 * atoi -> sqrt -> printf. This is the paper's SectionVI-B point made concrete:
 * indirection and trampolines defeat STATIC recovery but not DYNAMIC tracing,
 * because control must eventually leave .text. Run the Linux/ltrace demo to see
 * the static and dynamic signatures disagree for THIS binary.
 */
#include <dlfcn.h>
#include <stddef.h>

typedef int    (*atoi_fn)(const char *);
typedef double (*sqrt_fn)(double);
typedef int    (*printf_fn)(const char *, ...);

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;

    const char *libc_path = "libc.so.6";   /* Linux container only */
    const char *libm_path = "libm.so.6";

    void *hc = dlopen(libc_path, RTLD_NOW);
    void *hm = dlopen(libm_path, RTLD_NOW);
    if (!hc || !hm) return 2;

    /* object-pointer -> function-pointer cast is implementation-defined but works
       on every real ELF/Mach-O platform; -Wall may warn, which is fine for a PoC. */
    atoi_fn   p_atoi   = (atoi_fn)   dlsym(hc, "atoi");
    sqrt_fn   p_sqrt   = (sqrt_fn)   dlsym(hm, "sqrt");
    printf_fn p_printf = (printf_fn) dlsym(hc, "printf");
    if (!p_atoi || !p_sqrt || !p_printf) return 3;

    int n = p_atoi(argv[1]);
    long r = (long) p_sqrt((double) n);
    p_printf("%d %ld\n", n, r);
    return 0;
}
