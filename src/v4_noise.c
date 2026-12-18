/* v4_noise.c  --  SIGNATURE DILUTION / PERMUTATION.
 *
 * Identical observable behaviour to v0, but the real calls (atoi, sqrt, printf)
 * are interleaved with effect-free library calls whose results are discarded.
 * The compiler cannot elide calls to opaque external functions, so they survive.
 *
 * SIGNATURE:  { getpid, time, getenv, atoi, getpid, sqrt, printf }
 *
 * This is exactly the LIBSIG authors' "Hindsight" limitation: "it would be
 * relatively easy to implement an obfuscator that adds effect-free library calls
 * to programs; hence, modifying the library signature." Pushed further, the
 * injected calls can be chosen to mimic an UNRELATED program's signature (decoy
 * matching) -- see README.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <time.h>

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;

    volatile long sink = 0;
    sink += (long) getpid();                       /* noise */
    sink += (long) time(NULL);                     /* noise */
    (void) getenv("LIBSIG_POC_DEFINITELY_UNSET");  /* noise */

    int n = atoi(argv[1]);                          /* real  */

    sink += (long) getpid();                       /* noise (interleaved) */

    long r = (long) sqrt((double) n);               /* real  */
    printf("%d %ld\n", n, r);                        /* real  */

    (void) sink;
    return 0;
}
