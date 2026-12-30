/* The game fills its GPU buffers (bone matrices, instance transforms) with store loops of its own.
 * Other bytes of the same 4 KiB page are often written by the GPU, so each loop took a page fault,
 * waited for the GPU to finish and read the page back: 3 to 4 times a frame in a fight, on the PC
 * and on the Ally. These four loops (v28.00) are plain copies: they call the exact copy that the
 * game's memcpy goes through (runtime_memory_gpu_copy), which needs neither.
 * Each one is replaced only when its bytes are the known ones. UFC4_EXACT_BUFFERS=0: off. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"

#ifndef GUEST
#define GUEST __attribute__((sysv_abi))
#endif

static void u4_copy(void *dst, const void *src, uint64_t size) {
    if (runtime_memory_gpu_copy(dst, src, 0, size)) return;
    memcpy(dst, src, size);
    runtime_memory_note_cpu_write((uintptr_t)dst, size);
}
static GUEST void u4_buffer_copy(void *dst, const void *src, uint64_t size) {
    if (size) u4_copy(dst, src, size);
}
/* Rows of a bone palette picked by a table of 16 bit indices, 4 bytes apart. */
static GUEST void u4_buffer_gather(uint8_t *dst, const uint8_t *table, const uint8_t *rows, int32_t count) {
    uint8_t block[256][16];
    while (count > 0) {
        const int32_t n = count < 256 ? count : 256;
        for (int32_t i = 0; i < n; ++i) {
            uint16_t row;
            memcpy(&row, table + i * 4, 2);
            memcpy(block[i], rows + row * 16u, 16);
        }
        u4_copy(dst, block, (uint64_t)n * 16);
        dst += n * 16;
        table += n * 4;
        count -= n;
    }
}
/* One visible object into the two instance streams. */
static GUEST void u4_buffer_instance(uint8_t **first, uint8_t **second, const uint8_t *object, int32_t *count) {
    uint8_t *a = *first, *b = *second;
    *first = a + 0x60;
    *second = b + 0x30;
    u4_copy(a, object + 0x18, 0x60);
    u4_copy(b, object + 0x78, 0x30);
    ++*count;
}

typedef struct {
    uint32_t begin, end;   /* the loop; `end` is where the game goes on */
    uint64_t hash;         /* FNV-1a of the bytes replaced */
    const void *function;
    uint8_t before[24], before_length;
    uint8_t after[16], after_length;
} U4BufferLoop;

static const U4BufferLoop u4_buffer_loops[] = {
    /* rdi=[rbp-50h]; rsi=[r14+20h]; rdx=r13+90h; ecx=r12d */
    {0x3c8a11, 0x3c8b06, 0x703730c69b889ddaull, (const void *)u4_buffer_gather,
     {0x48,0x8b,0x7d,0xb0, 0x49,0x8b,0x76,0x20, 0x49,0x8d,0x95,0x90,0,0,0, 0x44,0x89,0xe1}, 18, {0}, 0},
    /* rdi=[rbp-50h]; rsi=rbx; edx=ecx */
    {0x3f9dc9, 0x3f9df2, 0x64056bdb35c50394ull, (const void *)u4_buffer_copy,
     {0x48,0x8b,0x7d,0xb0, 0x48,0x89,0xde, 0x89,0xca}, 9, {0}, 0},
    /* rdi=[rbp-38h]; rsi=[rbp-40h]; rdx=r14; rcx=[rbp-48h] */
    {0x463630, 0x46368a, 0xc23fd5d54523da08ull, (const void *)u4_buffer_instance,
     {0x48,0x8b,0x7d,0xc8, 0x48,0x8b,0x75,0xc0, 0x4c,0x89,0xf2, 0x48,0x8b,0x4d,0xb8}, 15, {0}, 0},
    /* rdi=[rbp-50h]; rsi=r12+1a0h; edx=80h; then rsi=[rbp-58h]; rdx=rbp-50h; rdi=r15 for the unlock */
    {0x3e1726, 0x3e1770, 0x7f6b18114d810c36ull, (const void *)u4_buffer_copy,
     {0x48,0x8b,0x7d,0xb0, 0x49,0x8d,0xb4,0x24,0xa0,0x01,0,0, 0xba,0x80,0,0,0}, 17,
     {0x48,0x8b,0x75,0xa8, 0x48,0x8d,0x55,0xb0, 0x4c,0x89,0xff}, 11},
};

/* before; mov rax, function; call rax; after; jmp end */
static size_t u4_buffer_loop_code(const U4BufferLoop *loop, uint8_t *out) {
    size_t n = 0;
    memcpy(out, loop->before, loop->before_length); n += loop->before_length;
    out[n++] = 0x48; out[n++] = 0xb8;
    const uint64_t function = (uint64_t)(uintptr_t)loop->function;
    memcpy(out + n, &function, 8); n += 8;
    out[n++] = 0xff; out[n++] = 0xd0;
    memcpy(out + n, loop->after, loop->after_length); n += loop->after_length;
    out[n++] = 0xe9;
    const int32_t rest = (int32_t)(loop->end - (loop->begin + n + 4));
    memcpy(out + n, &rest, 4); n += 4;
    return n;
}

void ufc4_buffer_copy_install(void) {
    const char *value = getenv("UFC4_EXACT_BUFFERS");
    if (value && !strcmp(value, "0")) return;
    unsigned applied = 0;
    const unsigned total = sizeof(u4_buffer_loops) / sizeof(*u4_buffer_loops);
    for (unsigned i = 0; i < total; ++i) {
        const U4BufferLoop *loop = &u4_buffer_loops[i];
        if (!runtime_guest_image || loop->end > runtime_guest_image_size) continue;
        uint64_t hash = 0xcbf29ce484222325ull;
        for (uint32_t at = loop->begin; at < loop->end; ++at) hash = (hash ^ runtime_guest_image[at]) * 0x100000001b3ull;
        uint8_t code[80];
        const size_t length = u4_buffer_loop_code(loop, code);
        if (hash == loop->hash && length <= loop->end - loop->begin && runtime_guest_patch(loop->begin, code, length)) ++applied;
    }
    printf("UFC4: %u of %u buffer loops copy without waiting for the GPU (UFC4_EXACT_BUFFERS)\n", applied, total);
}
