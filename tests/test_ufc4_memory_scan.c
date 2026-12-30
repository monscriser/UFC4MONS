/* The search of loaded shaders reads what the game wrote and gives untouched pages no memory. */
#include "../src/runtime_memory.c"
#include <assert.h>
#include <sys/stat.h>
int main(void) {
    enum { MB=1024*1024 };
    assert(!pool());
    const uintptr_t base=UINT64_C(0x1000000000);
    vmas=calloc(4,sizeof(*vmas));
    vmas[0]=(Vma){base,base+64*MB,KIND_DIRECT,3,3,16*MB};
    vmas[1]=(Vma){base+64*MB,base+80*MB,KIND_FLEXIBLE,3,0,POOL_SIZE};
    vmas[2]=(Vma){base+100*MB,base+101*MB,KIND_DIRECT,3,3,256*MB};
    vma_count=3;
    memcpy(backing_base+16*MB+40*MB+100,"first",5);
    memcpy(backing_base+256*MB+MB-8,"the end",8);
    struct stat st; assert(!fstat(pool_fd,&st)); const long long before=st.st_blocks;
    static unsigned char out[MB]; int first=0, last=0; unsigned long long seen=0;
    for (uintptr_t at=0;;) {
        const uint64_t n=runtime_memory_scan(&at,out,sizeof(out));
        if (!n) break;
        assert(n<=sizeof(out) && at>=base);
        if (at<=base+40*MB+100 && at+n>=base+40*MB+105) first+=!memcmp(out+(base+40*MB+100-at),"first",5);
        if (at+n==base+101*MB) last+=!memcmp(out+n-8,"the end",8);
        seen+=n; at+=n;
    }
    assert(!fstat(pool_fd,&st));
    printf("first %d last %d, read %llu bytes, blocks %lld -> %lld\n",first,last,seen,before,(long long)st.st_blocks);
    return !(first==1 && last==1 && st.st_blocks==before && seen<40*MB);
}
