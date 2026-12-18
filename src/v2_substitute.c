/* v2_substitute.c  --  SEMANTICS-PRESERVING LIBRARY SUBSTITUTION.
 *
 * Same observable behaviour as v0, but every library call is swapped for a
 * semantically-equivalent alternative. This changes the *identity set* of the
 * signature, not just its order:
 *
 *     atoi   -> strtol
 *     printf -> snprintf + fwrite
 *     (sqrt  -> kept, to isolate the substitution axis)
 *
 * SIGNATURE: { strtol, sqrt, snprintf, fwrite }   (was { atoi, sqrt, printf })
 *
 * This is the attack the LIBSIG authors flag in their "Library Substitutions"
 * limitation: compilers/runtimes (and a trivial source pass) can swap which
 * external functions are observed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;
    long n = strtol(argv[1], NULL, 10);    /* was atoi   */
    long r = (long) sqrt((double) n);      /* kept       */
    char buf[64];
    int len = snprintf(buf, sizeof buf, "%ld %ld\n", n, r); /* was printf */
    if (len > 0) fwrite(buf, 1, (size_t) len, stdout);      /* was printf */
    return 0;
}
