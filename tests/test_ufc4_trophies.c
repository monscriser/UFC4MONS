// SPDX-License-Identifier: GPL-2.0-or-later
/* Unit tests for UFC4MONS Module 14 (local idempotent trophy persistence & recovery). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ufc4_trophies.h"

int main(void) {
    const char *dir = "/tmp/ufc4_trophy_test";
    system("rm -rf /tmp/ufc4_trophy_test");

    ufc4_trophies_reset_for_test();
    ufc4_trophies_init(dir, "CUSA14209");
    assert(ufc4_trophies_unlocked_count() == 0);

    /* Out-of-range ID rejected */
    int newly = 0;
    assert(ufc4_trophies_unlock(1, -1, &newly) == UFC4_TROPHY_ERR_INVALID);
    assert(newly == 0);
    assert(ufc4_trophies_unlock(1, 999, &newly) == UFC4_TROPHY_ERR_INVALID);

    /* First unlock succeeds */
    assert(ufc4_trophies_unlock(1, 7, &newly) == 0);
    assert(newly == 1);
    assert(ufc4_trophies_is_unlocked(7) == 1);
    assert(ufc4_trophies_unlocked_count() == 1);

    /* Second unlock of same ID is idempotent and returns ALREADY_UNLOCKED */
    assert(ufc4_trophies_unlock(1, 7, &newly) == UFC4_TROPHY_ERR_ALREADY_UNLOCKED);
    assert(newly == 0);
    assert(ufc4_trophies_unlocked_count() == 1);

    /* Second distinct unlock creates .bak of previous valid file */
    assert(ufc4_trophies_unlock(1, 12, &newly) == 0);
    assert(newly == 1);
    assert(ufc4_trophies_unlocked_count() == 2);

    /* Reload from disk preserves both unlocks */
    ufc4_trophies_reset_for_test();
    ufc4_trophies_init(dir, "CUSA14209");
    assert(ufc4_trophies_unlocked_count() == 2);
    assert(ufc4_trophies_is_unlocked(7) == 1);
    assert(ufc4_trophies_is_unlocked(12) == 1);

    /* Corrupt main JSON -> automatic recovery from .bak */
    FILE *f = fopen("/tmp/ufc4_trophy_test/trophies/CUSA14209.json", "wb");
    assert(f != NULL);
    fputs("{corrupted", f);
    fclose(f);

    ufc4_trophies_reset_for_test();
    ufc4_trophies_init(dir, "CUSA14209");
    assert(ufc4_trophies_is_unlocked(7) == 1);
    assert(ufc4_trophies_unlocked_count() >= 1);

    system("rm -rf /tmp/ufc4_trophy_test");
    printf("test_ufc4_trophies: ALL PASSED\n");
    return 0;
}
