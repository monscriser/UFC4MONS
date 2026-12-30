/* The replaced copy loops: the generated code, run with the registers the game has there. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
uint8_t *runtime_guest_image; uint64_t runtime_guest_image_size;
int runtime_memory_gpu_copy(void *d, const void *s, int v, uint64_t n) { (void)d; (void)s; (void)v; (void)n; return 0; }
void runtime_memory_note_cpu_write(uintptr_t a, uint64_t n) { (void)a; (void)n; }
int runtime_guest_patch(uint64_t offset, const void *bytes, size_t length) { memcpy(runtime_guest_image + offset, bytes, length); return 1; }
#include "../src/ufc4_buffer_copy.c"

typedef struct { uint64_t rbx, r12, r13, r14, r15, rcx; uint8_t *frame; } Regs;
/* Enters the code as the game does (rbp frame, aligned stack); returns r15, rdi, rsi, rdx after it. */
static void run(void *code, const Regs *in, uint64_t out[4]) {
    __asm__ volatile(
        "push %%rbp\n push %%rbx\n push %%r12\n push %%r13\n push %%r14\n push %%r15\n push %[out]\n"
        "mov %%rsp, %%r11\n and $-16, %%rsp\n push %%r11\n push %%r11\n"
        "mov (%[in]), %%rbx\n mov 8(%[in]), %%r12\n mov 16(%[in]), %%r13\n mov 24(%[in]), %%r14\n mov 32(%[in]), %%r15\n"
        "mov 40(%[in]), %%rcx\n mov 48(%[in]), %%rbp\n call *%[code]\n"
        "pop %%r11\n mov %%r11, %%rsp\n pop %%rax\n"
        "mov %%r15, (%%rax)\n mov %%rdi, 8(%%rax)\n mov %%rsi, 16(%%rax)\n mov %%rdx, 24(%%rax)\n"
        "pop %%r15\n pop %%r14\n pop %%r13\n pop %%r12\n pop %%rbx\n pop %%rbp\n"
        :: [in] "D"(in), [out] "S"(out), [code] "a"(code) : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory", "cc");
}
int main(void) {
    uint8_t *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(page != MAP_FAILED);
    static uint8_t source[65536 * 4], dst[8192], dst2[256];
    for (unsigned i = 0; i < sizeof(source); ++i) source[i] = (uint8_t)(i * 7 + (i >> 8));
    _Alignas(16) uint64_t frame_space[32] = {0};
    uint8_t *rbp = (uint8_t *)&frame_space[24];
#define LOCAL(offset) (*(uint64_t *)(rbp - (offset)))
    uint64_t out[4];
    uint8_t *ends[4];
    for (unsigned i = 0; i < 4; ++i) { /* each jumps to its `end`: a ret there. `call` pushed 8 bytes, as an aligned call site needs 16 */
        const U4BufferLoop *loop = &u4_buffer_loops[i];
        uint8_t *at = page + i * 512;
        *at++ = 0x50; /* push rax: aligned at the replaced code */
        const size_t n = u4_buffer_loop_code(loop, at);
        assert(n <= loop->end - loop->begin);
        ends[i] = at + (loop->end - loop->begin);
        ends[i][0] = 0x58; ends[i][1] = 0xc3; /* pop rax; ret */
    }
    /* gather: 300 rows, more than one block */
    static uint16_t table[600];
    for (unsigned i = 0; i < 300; ++i) table[i * 2] = (uint16_t)(i * 11 % 900);
    uint64_t holder[8] = {0}; holder[4] = (uint64_t)(uintptr_t)table;
    LOCAL(0x50) = (uint64_t)(uintptr_t)dst;
    run(page, &(Regs){.rbx = 1, .r12 = 300, .r13 = (uint64_t)(uintptr_t)source, .r14 = (uint64_t)(uintptr_t)holder, .frame = rbp}, out);
    for (unsigned i = 0; i < 300; ++i) assert(!memcmp(dst + i * 16, source + 0x90 + table[i * 2] * 16, 16));
    assert(dst[300 * 16] == 0);
    /* plain copy */
    memset(dst, 0, sizeof(dst));
    run(page + 512, &(Regs){.rbx = (uint64_t)(uintptr_t)source, .rcx = 48 * 70, .frame = rbp}, out);
    assert(!memcmp(dst, source, 48 * 70) && dst[48 * 70] == 0);
    /* instance */
    memset(dst, 0, sizeof(dst));
    uint8_t *a = dst, *b = dst2; int32_t count = 4;
    LOCAL(0x38) = (uint64_t)(uintptr_t)&a; LOCAL(0x40) = (uint64_t)(uintptr_t)&b; LOCAL(0x48) = (uint64_t)(uintptr_t)&count;
    run(page + 1024, &(Regs){.r14 = (uint64_t)(uintptr_t)source, .frame = rbp}, out);
    assert(a == dst + 0x60 && b == dst2 + 0x30 && count == 5);
    assert(!memcmp(dst, source + 0x18, 0x60) && !memcmp(dst2, source + 0x78, 0x30) && !dst[0x60] && !dst2[0x30]);
    /* 128 bytes, and the registers of the unlock call that follows */
    memset(dst, 0, sizeof(dst));
    LOCAL(0x58) = 0x1234;
    run(page + 1536, &(Regs){.r12 = (uint64_t)(uintptr_t)source, .r15 = 0x5678, .frame = rbp}, out);
    assert(!memcmp(dst, source + 0x1a0, 0x80) && !dst[0x80]);
    assert(out[1] == 0x5678 && out[2] == 0x1234 && out[3] == (uint64_t)(uintptr_t)(rbp - 0x50));
    puts("PASS: ufc4 buffer loops");
    return 0;
}
