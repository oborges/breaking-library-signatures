/* v0_baseline.c  --  the reference program.
 *
 * This is the CGO'26 paper's example, adapted so that every variant can produce
 * BYTE-IDENTICAL output (we print the integer square root instead of a %g double,
 * purely so the hand-rolled variant can match without reimplementing printf's %g).
 * The library-signature mechanics are identical to the paper's example.
 *
 * LIBRARY SIGNATURE (calls leaving .text):   atoi -> sqrt -> printf
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(int argc, char *argv[]) {
    if (argc < 2) return 1;
    int n = atoi(argv[1]);                 /* external: atoi   */
    long r = (long) sqrt((double) n);      /* external: sqrt   */
    printf("%d %ld\n", n, r);              /* external: printf */
    return 0;
}
