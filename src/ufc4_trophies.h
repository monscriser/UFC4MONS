// SPDX-License-Identifier: GPL-2.0-or-later
/* UFC4MONS Module 14: local idempotent trophy persistence & notification bridge.
 * Never bypasses .ESF encryption or contacts PSN; stores real unlock events atomically
 * outside the game install and shader cache. */
#ifndef UFC4_TROPHIES_H
#define UFC4_TROPHIES_H

#include <stdint.h>

#define UFC4_TROPHY_ERR_INVALID          ((int32_t)0x80551604)
#define UFC4_TROPHY_ERR_ALREADY_UNLOCKED ((int32_t)0x8055160A)
#define UFC4_TROPHY_MAX_ID               128

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize local trophy store for (user_dir, title_id). Safe to call multiple times. */
void ufc4_trophies_init(const char *user_dir, const char *title_id);

/* Record a real unlock event. Returns 0 on new unlock, UFC4_TROPHY_ERR_ALREADY_UNLOCKED if
 * already unlocked, or UFC4_TROPHY_ERR_INVALID for out-of-range ids. */
int32_t ufc4_trophies_unlock(int32_t user_id, int32_t trophy_id, int *newly_unlocked_out);

/* When it was unlocked (UTC, 2026-12-29T21:03:11Z; "-" if not known); "" while it is not. */
const char *ufc4_trophies_unlocked_at(int32_t trophy_id);

/* Query whether trophy_id is unlocked (1) or not (0). */
int ufc4_trophies_is_unlocked(int32_t trophy_id);

/* Total unlocked trophies in the active store. */
uint32_t ufc4_trophies_unlocked_count(void);

/* Fill ids_out with unlocked trophy IDs (sorted); returns count written. */
int ufc4_trophies_list_unlocked(int32_t *ids_out, int max_ids);

/* Reset in-memory state (for unit tests). */
void ufc4_trophies_reset_for_test(void);

#ifdef __cplusplus
}
#endif
#endif
