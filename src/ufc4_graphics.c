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

void ufc4_graphics_install(void) {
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
