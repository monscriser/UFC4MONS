#define _GNU_SOURCE
/* UFC4MONS graphics options: switch off effects of the v28.00 CUSA14209 eboot.
 * NAME=0 in the environment (the launcher's Performance tab) turns an effect off; anything else
 * leaves the game as it is. Each patch is applied only over the exact bytes it replaces.
 *   UFC4_BLOOM, UFC4_FILM_GRAIN, UFC4_MOTION_BLUR, UFC4_VIGNETTE: the "<effect>__enable" value the
 *     game reads from each scene's post-processing settings becomes 0 (mov eax,[rax] -> xor eax,eax)
 *   UFC4_SHADOWS: the shadow map passes return without drawing
 *   UFC4_CROWD: the arena crowd is not drawn
 * There is no half level: leaving out either kind of shadow map removed no GPU pass, and halving
 * the count the crowd's loop gives each mesh left the stands as full. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"

typedef struct {
    const char *name;
    uint32_t offset;
    uint8_t length;
    uint8_t from[8], to[8];
} U4GraphicsPatch;

#define EFFECT(name, offset) {name, offset, 2, {0x8b, 0x00}, {0x31, 0xc0}}
static const U4GraphicsPatch u4_graphics[] = {
    EFFECT("UFC4_BLOOM", 0x4e6566),
    EFFECT("UFC4_FILM_GRAIN", 0x4e7f66),
    EFFECT("UFC4_MOTION_BLUR", 0x4e825a),
    EFFECT("UFC4_VIGNETTE", 0x4e8e68),
    /* directional and cluster shadow setup: ret; shadow rendering: always its "nothing to do" exit */
    {"UFC4_SHADOWS", 0x50dee0, 4, {0x55, 0x48, 0x89, 0xe5}, {0xc3, 0x48, 0x89, 0xe5}},
    {"UFC4_SHADOWS", 0x4f19f0, 4, {0x55, 0x48, 0x89, 0xe5}, {0xc3, 0x48, 0x89, 0xe5}},
    {"UFC4_SHADOWS", 0x46c83e, 6, {0x0f, 0x84, 0xdd, 0, 0, 0}, {0xe9, 0xde, 0, 0, 0, 0x90}},
    /* jumps over the three calls of the crowd's render pass */
    {"UFC4_CROWD", 0x505a02, 7, {0x49, 0x8d, 0xbe, 0xc0, 0, 0, 0}, {0xeb, 0x25, 0x90, 0x90, 0x90, 0x90, 0x90}},
};

/* UFC4_SCENE_HEIGHT=540, 720, 1440 or 2160: the size the game draws everything in as a PS4 Pro (BB_NEO=1), in place of
 * 1920x1080. These are the two numbers of its choice at +0x51ae0e: mov ecx, 1080; mov edx, 1920. */
static void ufc4_graphics_scene(void) {
    static const uint8_t from[10] = {0xb9, 0x38, 0x04, 0, 0, 0xba, 0x80, 0x07, 0, 0};
    const char *value = getenv("UFC4_SCENE_HEIGHT");
    const uint32_t height = value ? (uint32_t)atoi(value) : 0, width = height * 16 / 9, offset = 0x51ae1a;
    if (height != 540 && height != 720 && height != 1440 && height != 2160) return;
    uint8_t to[10];
    memcpy(to, from, sizeof(to));
    memcpy(to + 1, &height, 4);
    memcpy(to + 6, &width, 4);
    const int known = runtime_guest_image && offset + sizeof(from) <= runtime_guest_image_size &&
                      !memcmp(runtime_guest_image + offset, from, sizeof(from));
    printf("UFC4 graphics: scene %ux%u: %s\n", width, height,
           known && runtime_guest_patch(offset, to, sizeof(to)) ? "applied" : "not applied (other bytes)");
}

/* UFC4_JOB_SPIN_US: how long a job thread of the engine keeps polling its empty queues before it
 * sleeps on its semaphore. The game computes that time once, at +0xe4b5dd (vcvttss2si rdx, xmm0,
 * then cmovae rdx, rcx), in nanoseconds of its clock. 10 here, 0 keeps the game's own: the same fight
 * cost 18% fewer processor cycles per frame at 60 FPS (25% without a limit) and no frame time, and a
 * handheld's processor and GPU share one power budget. */
static void ufc4_graphics_job_spin(void) {
    static const uint8_t from[5] = {0xc4, 0xe1, 0xfa, 0x2c, 0xd0}, choose[4] = {0x48, 0x0f, 0x43, 0xd1};
    static const uint8_t nothing[4] = {0x0f, 0x1f, 0x40, 0x00};
    const uint32_t offset = 0xe4b5dd, second = 0xe4b5f6;
    const char *value = getenv("UFC4_JOB_SPIN_US");
    const int us = value && *value ? atoi(value) : 10;
    if (us <= 0 || us > 100000) return;
    const uint32_t ns = (uint32_t)us * 1000;
    uint8_t to[5] = {0xba}; /* mov edx, ns */
    memcpy(to + 1, &ns, 4);
    const int known = runtime_guest_image && second + sizeof(choose) <= runtime_guest_image_size &&
                      !memcmp(runtime_guest_image + offset, from, sizeof(from)) &&
                      !memcmp(runtime_guest_image + second, choose, sizeof(choose));
    printf("UFC4 jobs: sleep after %u us without work: %s\n", ns / 1000,
           known && runtime_guest_patch(offset, to, sizeof(to)) && runtime_guest_patch(second, nothing, sizeof(nothing))
               ? "applied" : "not applied (other bytes)");
}

void ufc4_graphics_install(void) {
    ufc4_graphics_scene();
    ufc4_graphics_job_spin();
    for (unsigned i = 0; i < sizeof(u4_graphics) / sizeof(*u4_graphics); ++i) {
        const U4GraphicsPatch *p = &u4_graphics[i];
        const char *value = getenv(p->name);
        if (!value || strcmp(value, "0")) continue;
        const int known = runtime_guest_image && p->offset + (uint64_t)p->length <= runtime_guest_image_size &&
                          !memcmp(runtime_guest_image + p->offset, p->from, p->length);
        printf("UFC4 graphics: %s=0 at +0x%x: %s\n", p->name, p->offset,
               known && runtime_guest_patch(p->offset, p->to, p->length) ? "applied" : "not applied (other bytes)");
    }
}
