// SPDX-License-Identifier: GPL-2.0-or-later
/* UFC4MONS Module 14: local idempotent trophy persistence with atomic write + .bak recovery. */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "ufc4_trophies.h"
#include "platform/platform.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int unlocked;
    int32_t user_id;
    char unlocked_at[32];
} Ufc4TrophySlot;

static pthread_mutex_t g_trophy_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_trophy_inited = 0;
static char g_trophy_path[1200];
static char g_trophy_bak[1216];
static char g_trophy_tmp[1216];
static char g_trophy_title[32] = "CUSA14209";
static Ufc4TrophySlot g_trophies[UFC4_TROPHY_MAX_ID];

static void format_utc_now(char out[32]) {
    time_t now = time(NULL);
    struct tm t;
#ifdef _WIN32
    gmtime_s(&t, &now);
#else
    gmtime_r(&now, &t);
#endif
    strftime(out, 32, "%Y-%m-%dT%H:%M:%SZ", &t);
}

/* -1: unreadable; 1: written by the first version of the offline equivalents; 0: current. */
static int parse_trophy_json(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    if (strstr(buf, "\"schema_version\"") == NULL || strstr(buf, "\"unlocked\"") == NULL) {
        return -1;
    }
    const char *p = strstr(buf, "\"unlocked\"");
    while (p && (p = strstr(p, "{\"id\":")) != NULL) {
        int id = -1;
        int uid = 0;
        char ts[32] = "";
        if (sscanf(p, "{\"id\":%d,\"user\":%d,\"at\":\"%31[^\"]\"", &id, &uid, ts) >= 1) {
            if (id >= 0 && id < UFC4_TROPHY_MAX_ID) {
                g_trophies[id].unlocked = 1;
                g_trophies[id].user_id = uid;
                snprintf(g_trophies[id].unlocked_at, sizeof(g_trophies[id].unlocked_at), "%s", ts);
            }
        }
        p += 6;
    }
    return strstr(buf, "\"schema_version\": 1,") != NULL;
}

/* The first version gave #23, #24 and #25 with #12, #4 and #5, which have nothing to do with them:
 * taken back when they came in the same second. Really earned ones have their own time. */
static void undo_wrong_equivalents_locked(void) {
    static const int pairs[][2] = {{12, 23}, {4, 24}, {5, 25}};
    for (int i = 0; i < 3; ++i) {
        const Ufc4TrophySlot *from = &g_trophies[pairs[i][0]];
        Ufc4TrophySlot *to = &g_trophies[pairs[i][1]];
        if (from->unlocked && to->unlocked && !strcmp(from->unlocked_at, to->unlocked_at)) {
            memset(to, 0, sizeof(*to));
            printf("Trophies: #%d had been given by mistake with #%d: locked again\n", pairs[i][1], pairs[i][0]);
        }
    }
}

static int save_trophy_json_locked(void) {
    if (!g_trophy_path[0]) return -1;
    FILE *f = fopen(g_trophy_tmp, "wb");
    if (!f) return -1;
    fprintf(f, "{\n  \"schema_version\": 2,\n  \"title_id\": \"%s\",\n  \"metadata_encrypted\": true,\n  \"unlocked\": [\n",
            g_trophy_title);
    int first = 1;
    for (int i = 0; i < UFC4_TROPHY_MAX_ID; ++i) {
        if (!g_trophies[i].unlocked) continue;
        fprintf(f, "%s    {\"id\":%d,\"user\":%d,\"at\":\"%s\"}",
                first ? "" : ",\n", i, g_trophies[i].user_id, g_trophies[i].unlocked_at);
        first = 0;
    }
    fprintf(f, "\n  ]\n}\n");
    if (fflush(f) != 0 || ferror(f)) {
        fclose(f);
        remove(g_trophy_tmp);
        return -1;
    }
    fclose(f);
    /* Preserve previous valid JSON as .bak before atomic replace. */
    FILE *prev = fopen(g_trophy_path, "rb");
    if (prev) {
        FILE *bak = fopen(g_trophy_bak, "wb");
        if (bak) {
            char cp[4096];
            size_t r;
            while ((r = fread(cp, 1, sizeof(cp), prev)) > 0) fwrite(cp, 1, r, bak);
            fclose(bak);
        }
        fclose(prev);
    }
    remove(g_trophy_path);
    return rename(g_trophy_tmp, g_trophy_path) == 0 ? 0 : -1;
}

void ufc4_trophies_init(const char *user_dir, const char *title_id) {
    pthread_mutex_lock(&g_trophy_lock);
    if (g_trophy_inited) {
        pthread_mutex_unlock(&g_trophy_lock);
        return;
    }
    memset(g_trophies, 0, sizeof(g_trophies));
    if (title_id && title_id[0]) {
        snprintf(g_trophy_title, sizeof(g_trophy_title), "%.31s", title_id);
    }
    if (user_dir && user_dir[0]) {
        char dir[1152];
        platform_mkdir(user_dir, 0755);
        snprintf(dir, sizeof(dir), "%s/trophies", user_dir);
        platform_mkdir(dir, 0755);
        snprintf(g_trophy_path, sizeof(g_trophy_path), "%s/%s.json", dir, g_trophy_title);
        snprintf(g_trophy_bak, sizeof(g_trophy_bak), "%s.bak", g_trophy_path);
        snprintf(g_trophy_tmp, sizeof(g_trophy_tmp), "%s.tmp", g_trophy_path);
        int loaded = parse_trophy_json(g_trophy_path);
        if (loaded == 1) {
            undo_wrong_equivalents_locked();
            save_trophy_json_locked();
        }
        if (loaded < 0) {
            if (parse_trophy_json(g_trophy_bak) >= 0) {
                printf("Trophies: recovered local database from backup (%s)\n", g_trophy_bak);
                save_trophy_json_locked();
            }
        }
    }
    g_trophy_inited = 1;
    pthread_mutex_unlock(&g_trophy_lock);
}

static void unlock_slot_locked(int32_t user_id, int32_t id) {
    if (id < 0 || id >= UFC4_TROPHY_MAX_ID || g_trophies[id].unlocked) return;
    g_trophies[id].unlocked = 1;
    g_trophies[id].user_id = user_id;
    format_utc_now(g_trophies[id].unlocked_at);
}

static void apply_offline_equivalents_locked(int32_t user_id, int32_t triggered_id) {
    const char *env = getenv("UFC4_OFFLINE_TROPHIES");
    if (env && env[0] == '0') return;
    /* Offline equivalents of the two trophies that need EA's servers (ids of the game's own list,
     * src/ufc4_trophy_list.hpp):
     * - #26 (Undisputed: online champion)        <- #11 (12 title defences in Career)
     * - #27 (There Can Be Only One: Blitz)       <- #15 (GOAT in Career)
     * - #0  (Platinum)                           <- once #1..#27 are all unlocked */
    if (triggered_id == 11) unlock_slot_locked(user_id, 26);
    if (triggered_id == 15) unlock_slot_locked(user_id, 27);
    int all27 = 1;
    for (int i = 1; i <= 27; ++i) {
        if (!g_trophies[i].unlocked) { all27 = 0; break; }
    }
    if (all27 && !g_trophies[0].unlocked) {
        unlock_slot_locked(user_id, 0);
    }
}

int32_t ufc4_trophies_unlock(int32_t user_id, int32_t trophy_id, int *newly_unlocked_out) {
    if (newly_unlocked_out) *newly_unlocked_out = 0;
    if (trophy_id < 0 || trophy_id >= UFC4_TROPHY_MAX_ID) {
        return UFC4_TROPHY_ERR_INVALID;
    }
    pthread_mutex_lock(&g_trophy_lock);
    if (g_trophies[trophy_id].unlocked) {
        pthread_mutex_unlock(&g_trophy_lock);
        return UFC4_TROPHY_ERR_ALREADY_UNLOCKED;
    }
    unlock_slot_locked(user_id, trophy_id);
    apply_offline_equivalents_locked(user_id, trophy_id);
    save_trophy_json_locked();
    if (newly_unlocked_out) *newly_unlocked_out = 1;
    pthread_mutex_unlock(&g_trophy_lock);
    return 0;
}

int ufc4_trophies_list_unlocked(int32_t *ids_out, int max_ids) {
    if (!ids_out || max_ids <= 0) return 0;
    pthread_mutex_lock(&g_trophy_lock);
    int n = 0;
    for (int i = 0; i < UFC4_TROPHY_MAX_ID && n < max_ids; ++i) {
        if (g_trophies[i].unlocked) ids_out[n++] = i;
    }
    pthread_mutex_unlock(&g_trophy_lock);
    return n;
}

const char *ufc4_trophies_unlocked_at(int32_t trophy_id) {
    if (!ufc4_trophies_is_unlocked(trophy_id)) return "";
    return g_trophies[trophy_id].unlocked_at[0] ? g_trophies[trophy_id].unlocked_at : "-"; /* never changes back */
}

int ufc4_trophies_is_unlocked(int32_t trophy_id) {
    if (trophy_id < 0 || trophy_id >= UFC4_TROPHY_MAX_ID) return 0;
    pthread_mutex_lock(&g_trophy_lock);
    int v = g_trophies[trophy_id].unlocked;
    pthread_mutex_unlock(&g_trophy_lock);
    return v;
}

uint32_t ufc4_trophies_unlocked_count(void) {
    pthread_mutex_lock(&g_trophy_lock);
    uint32_t count = 0;
    for (int i = 0; i < UFC4_TROPHY_MAX_ID; ++i) {
        if (g_trophies[i].unlocked) ++count;
    }
    pthread_mutex_unlock(&g_trophy_lock);
    return count;
}

void ufc4_trophies_reset_for_test(void) {
    pthread_mutex_lock(&g_trophy_lock);
    g_trophy_inited = 0;
    g_trophy_path[0] = '\0';
    g_trophy_bak[0] = '\0';
    g_trophy_tmp[0] = '\0';
    memset(g_trophies, 0, sizeof(g_trophies));
    pthread_mutex_unlock(&g_trophy_lock);
}
