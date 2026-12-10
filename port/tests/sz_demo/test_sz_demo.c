/* Unit test of the scripted SZ showcase's button sequence, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/sz_demo/test_sz_demo.c -lm -o sz_demo_test && ./sz_demo_test
 *
 * Ends with "sz_demo OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_sz_demo.c"

#include <stdio.h>
#include <stdlib.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

int main(void) {
    uint32_t b;
    int i;

    setenv("BT3_SZ_DEMO", "1", 1);
    setenv("BT3_SZ_DEMO_SIDE", "1", 1);
    Bt3SzDemo_Reset();
    CHECK(Bt3SzDemo_Enabled() == 1);
    CHECK(Bt3SzDemo_Side() == 1);

    /* Phase CHARGE holds the charge button (0x200) for its whole run. */
    CHECK(Bt3SzDemo_Buttons() == 0x00000200u);           /* frame 0 */
    for (i = 0; i < 899; i++) CHECK(Bt3SzDemo_Buttons() == 0x00000200u); /* frames 1..899 */

    /* Next is RUSH: a Square tap on its first frame (f%6==0 -> 0x08). */
    CHECK(Bt3SzDemo_Buttons() == 0x00000008u);

    /* Override only for the target side. */
    CHECK(Bt3SzDemo_Override(1, &b) == 1);
    CHECK(Bt3SzDemo_Override(0, &b) == 0);
    CHECK(Bt3SzDemo_Override(2, NULL) == 0);

    if (sFailed) { fprintf(stderr, "sz_demo FAILED\n"); return 1; }
    printf("sz_demo OK\n");
    return 0;
}