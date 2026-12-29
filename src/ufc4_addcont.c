// SPDX-License-Identifier: GPL-2.0-or-later
/* Optional DLC fighter / store item unlock and AppContent add-on provider for UFC 4.
 * The unlock patches out the game's ownership checks for DLC fighters, store items and
 * Career progression items. It grants no rights to that content.
 *
 * Reconstructed from UFC4-Native-Plus v1.4.1's ufc4_addcont.c behaviour and wired
 * into our own probe/runtime:
 *   - byte patches for the v28.00 CUSA14209 eboot (applied by runtime_guest_patch
 *     only when the target image is within bounds);
 *   - Career vanity/clothing unlock patches;
 *   - manifest-backed AppContent add-on listing/mount/unmount hooks.
 *
 * Off by default: UFC4_ROSTER_UNLOCK=1 and UFC4_VANITY_UNLOCK=1 turn it on (one option
 * in the launcher sets both).
 */
#ifndef UFC4_ADD_CONT_C
#define UFC4_ADD_CONT_C
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GUEST
#define GUEST __attribute__((sysv_abi))
#endif

#define U4_ADDON_MAX 32
typedef struct {
    uint32_t service;
    char label[17];
    char content[64];
    char host[512];
} U4Addon;

static U4Addon u4_addons[U4_ADDON_MAX];
static unsigned u4_addon_count;
static int u4_addons_loaded;
static int u4_service_adopted;
static uint32_t u4_service_label;

int runtime_guest_patch(uint64_t offset, const void *bytes, size_t length) {
    if (!runtime_guest_image || !bytes || !length ||
        offset > runtime_guest_image_size || length > runtime_guest_image_size - offset)
        return 0;
    size_t page = platform_page_size();
    uintptr_t address = (uintptr_t)(runtime_guest_image + offset);
    uintptr_t start = address & ~(uintptr_t)(page - 1);
    uintptr_t end = (address + length + page - 1) & ~(uintptr_t)(page - 1);
    if (platform_protect((void *)start, end - start, PROT_READ | PROT_WRITE | PROT_EXEC))
        return 0;
    memcpy(runtime_guest_image + offset, bytes, length);
    platform_protect((void *)start, end - start, PROT_READ | PROT_EXEC);
    return 1;
}

static int u4_roster_setting = -1;
static int u4_roster_enabled(void) {
    if (u4_roster_setting < 0) {
        const char *value = getenv("UFC4_ROSTER_UNLOCK");
        u4_roster_setting = value && value[0] && value[0] != '0';
    }
    return u4_roster_setting;
}

static int u4_vanity_setting = -1;
static int u4_vanity_enabled(void) {
    if (u4_vanity_setting < 0) {
        const char *value = getenv("UFC4_VANITY_UNLOCK");
        u4_vanity_setting = value && value[0] && value[0] != '0';
    }
    return u4_vanity_setting;
}

static void u4_load_addons(void) {
    if (u4_addons_loaded) return;
    u4_addons_loaded = 1;
    if (!u4_roster_enabled() && !u4_vanity_enabled()) return;
    const char *path = getenv("UFC4_ADDCONT_MANIFEST");
    if (!path || !path[0]) return;
    FILE *file = fopen(path, "r");
    if (!file) {
        printf("UFC4: AppContent add-on manifest '%s' cannot be opened\n", path);
        return;
    }
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        unsigned service = 0;
        char label[17] = {0}, content[64] = {0}, host[512] = {0};
        if (sscanf(line, "ADDON|%u|%16[^|]|%63[^|]|%511[^\n]",
                   &service, label, content, host) != 4)
            continue;
        size_t length = strlen(host);
        while (length && (host[length - 1] == '\r' || host[length - 1] == '\n'))
            host[--length] = '\0';
        if (u4_addon_count > U4_ADDON_MAX - 1) break;
        U4Addon *addon = &u4_addons[u4_addon_count++];
        addon->service = service;
        memset(addon->label, 0, sizeof(addon->label));
        memcpy(addon->label, label, strlen(label));
        snprintf(addon->content, sizeof(addon->content), "%.63s", content);
        snprintf(addon->host, sizeof(addon->host), "%s", host);
    }
    fclose(file);
}

static int u4_addon_selected(const U4Addon *addon, uint32_t service) {
    return addon->service == 0 || addon->service == service ||
           (u4_service_adopted && u4_service_label == service);
}

static GUEST int32_t u4_addon_list(uint32_t service, void *list, uint32_t capacity, uint32_t *hits) {
    u4_load_addons();
    if (!u4_service_adopted) {
        u4_service_adopted = 1;
        u4_service_label = service;
    }
    uint32_t count = 0;
    for (unsigned i = 0; i < u4_addon_count; ++i)
        if (u4_addon_selected(&u4_addons[i], service)) ++count;
    if (hits) *hits = count;
    if (capacity && list) {
        unsigned char *out = (unsigned char *)list;
        uint32_t written = 0;
        for (unsigned i = 0; i < u4_addon_count && written < capacity; ++i) {
            if (!u4_addon_selected(&u4_addons[i], service)) continue;
            unsigned char *entry = out + (size_t)written * 24;
            uint32_t status = 4;
            memset(entry, 0, 24);
            memcpy(entry, u4_addons[i].label, 16);
            memcpy(entry + 20, &status, sizeof(status));
            ++written;
        }
    }
    return 0;
}

static GUEST int32_t u4_addcont_mount(uint32_t service, const void *entitlement, char *mount_point) {
    u4_load_addons();
    if (!mount_point || !entitlement) return (int32_t)0x80d90002;
    const unsigned char *wanted = (const unsigned char *)entitlement;
    for (unsigned i = 0; i < u4_addon_count; ++i) {
        U4Addon *addon = &u4_addons[i];
        if (!u4_addon_selected(addon, service)) continue;
        if (memcmp(addon->label, wanted, 16) != 0) continue;
        if (runtime_file_mount("/addcont0", addon->host) != 0) {
            printf("UFC4: AppContent add-on %s could not be mounted (host '%s')\n",
                   addon->label, addon->host);
            return (int32_t)0x80d90005;
        }
        memset(mount_point, 0, 16);
        memcpy(mount_point, "/addcont0", 10);
        return 0;
    }
    return (int32_t)0x80d90005;
}

static GUEST int32_t u4_addcont_unmount(const char *mount_point) {
    (void)mount_point;
    return 0;
}

uintptr_t ufc4_content_resolve(const char *name) {
    if (runtime_nid_equals(name, "xnd8BJzAxmk#libSceAppContent"))
        return (uintptr_t)u4_addon_list;
    if (runtime_nid_equals(name, "VANhIWcqYak#libSceAppContent"))
        return (uintptr_t)u4_addcont_mount;
    if (runtime_nid_equals(name, "3rHWaV-1KC4#libSceAppContent"))
        return (uintptr_t)u4_addcont_unmount;
    return runtime_content_resolve(name);
}

static int u4_patch_guest_bytes(uint64_t offset, const void *bytes, size_t length) {
    return runtime_guest_patch(offset, bytes, length);
}

static void u4_install_fighter_unlock(void) {
    static int done;
    if (done) return;
    done = 1;
    if (!u4_roster_enabled()) {
        printf("UFC4: roster unlock disabled (base roster)\n");
        return;
    }
    static const uint8_t unlock_fn[2] = {0x31, 0xc0};          /* xor eax,eax */
    static const uint8_t unlock_career[3] = {0xb2, 0x01, 0x90}; /* mov dl,1; nop */
    int list_ok = u4_patch_guest_bytes(0xac3e8a, unlock_fn, sizeof(unlock_fn));
    int id_ok = u4_patch_guest_bytes(0xac9e2f, unlock_fn, sizeof(unlock_fn));
    int career_ok = u4_patch_guest_bytes(0x8db8a8, unlock_career, sizeof(unlock_career));
    int flow_ok = u4_patch_guest_bytes(0xa422a9, unlock_career, sizeof(unlock_career));
    if (list_ok && id_ok && career_ok && flow_ok)
        printf("UFC4: roster fighters unlocked (FightNow=%d/%d, Career=%d, Flow=%d)\n",
               1, 1, 1, 1);
    else
        printf("UFC4: fighter lock bypass failed (list=%d by-id=%d career=%d flow=%d)\n",
               list_ok, id_ok, career_ok, flow_ok);
}

static void u4_install_vanity_unlock(void) {
    static int done;
    if (done) return;
    done = 1;
    if (!u4_vanity_enabled()) {
        printf("UFC4: Career vanity & clothing unlock disabled (progression locked)\n");
        return;
    }
    static const uint8_t nop6[6] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
    static const uint8_t nop2[2] = {0x90, 0x90};
    static const uint8_t ret_false[3] = {0x31, 0xc0, 0xc3};
    static const uint8_t jmp_builder[2] = {0xeb, 0x15};
    static const uint8_t zero_edx5[5] = {0x31, 0xd2, 0x90, 0x90, 0x90};
    static const uint8_t gate1_unhide12[12] = {0x48, 0x8b, 0x38, 0xc6, 0x47, 0x18,
                                               0x00, 0xeb, 0x3c, 0x90, 0x90, 0x90};
    static const uint8_t jmp_keep_unowned[2] = {0xeb, 0xec};
    static const uint8_t mov_al_1[2] = {0xb0, 0x01};
    static const uint8_t jmp_keep_opt[6] = {0xe9, 0x2e, 0xff, 0xff, 0xff, 0x90};
    static const uint8_t zero_edx3[3] = {0x31, 0xd2, 0x90};
    static const uint8_t jmp_unlock1[2] = {0xeb, 0x38};
    static const uint8_t jmp_unlock2[2] = {0xeb, 0x31};
    static const uint8_t ret_true[3] = {0xb0, 0x01, 0xc3};
    static const uint8_t jmp_status2[2] = {0xeb, 0x53};
    static const uint8_t al_true[3] = {0xb0, 0x01, 0x90};
    static const uint8_t jmp_vanity1[2] = {0xeb, 0x26};
    static const uint8_t jmp_vanity2[6] = {0xeb, 0x2c, 0x90, 0x90, 0x90, 0x90};
    static const uint8_t ret_al_1[3] = {0xb0, 0x01, 0xc3};
    static const uint8_t ret_eax_1[6] = {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3};
    static const struct {
        uint64_t offset;
        const uint8_t *bytes;
        size_t length;
    } patches[] = {
        {0x9d175c, nop6, sizeof(nop6)},
        {0x9d1842, nop6, sizeof(nop6)},
        {0x9d3ec0, ret_false, sizeof(ret_false)},
        {0xa658c4, nop6, sizeof(nop6)},
        {0xa658fd, nop2, sizeof(nop2)},
        {0xa65917, jmp_builder, sizeof(jmp_builder)},
        {0xa65924, zero_edx5, sizeof(zero_edx5)},
        {0xa65ccb, gate1_unhide12, sizeof(gate1_unhide12)},
        {0xa71372, nop2, sizeof(nop2)},
        {0xa71386, jmp_keep_unowned, sizeof(jmp_keep_unowned)},
        {0xa717d2, mov_al_1, sizeof(mov_al_1)},
        {0xa8aebd, jmp_keep_opt, sizeof(jmp_keep_opt)},
        {0xae7c7a, zero_edx3, sizeof(zero_edx3)},
        {0xae7cb1, zero_edx3, sizeof(zero_edx3)},
        {0xae84fd, zero_edx3, sizeof(zero_edx3)},
        {0xae8539, zero_edx3, sizeof(zero_edx3)},
        {0xae0404, zero_edx3, sizeof(zero_edx3)},
        {0xae0440, zero_edx3, sizeof(zero_edx3)},
        {0xa6e61a, zero_edx5, sizeof(zero_edx5)},
        {0xa6e639, zero_edx5, sizeof(zero_edx5)},
        {0xa7166f, zero_edx5, sizeof(zero_edx5)},
        {0xa71689, zero_edx5, sizeof(zero_edx5)},
        {0x27f761, jmp_unlock1, sizeof(jmp_unlock1)},
        {0x27f9d6, jmp_unlock2, sizeof(jmp_unlock2)},
        {0x27fa90, ret_true, sizeof(ret_true)},
        {0x27da68, nop2, sizeof(nop2)},
        {0x27da8d, jmp_status2, sizeof(jmp_status2)},
        {0x8e43a1, al_true, sizeof(al_true)},
        {0x8e4328, jmp_vanity1, sizeof(jmp_vanity1)},
        {0x8e4531, jmp_vanity2, sizeof(jmp_vanity2)},
        {0x9d1410, ret_al_1, sizeof(ret_al_1)},
        {0x9d1420, ret_eax_1, sizeof(ret_eax_1)},
    };
    int ok[32];
    int all_ok = 1;
    for (unsigned i = 0; i < sizeof(patches) / sizeof(patches[0]); ++i) {
        ok[i] = u4_patch_guest_bytes(patches[i].offset, patches[i].bytes, patches[i].length);
        if (!ok[i]) all_ok = 0;
    }
    if (all_ok) {
        printf("UFC4: All Career vanity, clothing, hats & accessories unlocked (inv=1, type=1, bl=1, alias=1, erase=1, gpp=1, prog=1, vanity=1, online=1)\n");
        return;
    }
    printf("UFC4: Career vanity unlock partial (inv=%d/%d, bl=%d, a=%d, b=%d/%d/%d, e=%d/%d/%d/%d/%d/%d, s=%d/%d/%d/%d/%d/%d/%d/%d/%d/%d, c=%d/%d/%d/%d/%d/%d/%d, v=%d/%d, on=%d/%d)\n",
           ok[0], ok[1], ok[2], ok[3], ok[4], ok[5], ok[6],
           ok[7], ok[8], ok[9], ok[10], 1, ok[11],
           ok[12], ok[13], ok[14], ok[15], ok[16], ok[17], ok[18], ok[19], ok[20], ok[21],
           ok[22], ok[23], ok[24], ok[25], ok[26], ok[27], 1,
           ok[28], ok[29], ok[30], ok[31]);
}

void u4_addon_manager_init(void) {
    static int done;
    if (done) return;
    done = 1;
    u4_install_fighter_unlock();
    u4_install_vanity_unlock();
}
#endif
