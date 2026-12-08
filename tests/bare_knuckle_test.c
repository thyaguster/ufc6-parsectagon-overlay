#define BARE_KNUCKLE_TEST
#include "../src/bare_knuckle.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "bare_knuckle_fixture.h"
int main(void){
    Fixture *f=VirtualAlloc(NULL,sizeof(Fixture)*3,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(f);
    BarePatch patches[3];
    for(int i=0;i<3;++i){init(f+i,i);assert(bare_identity((uintptr_t)(f+i),i,patches+i));}
    assert(bare_apply(patches,3));assert(owned_count==3);
    for(int i=0;i<3;++i){uint64_t value=0;assert(bare_value(patches+i,&value)&&value==patches[i].replacement);}
    assert(bare_apply(patches,3));assert(owned_count==3);assert(bare_restore());assert(!owned_count);
    for(int i=0;i<3;++i){uint64_t value=0;assert(bare_value(patches+i,&value)&&value==patches[i].original);}
    /* A foreign patch anywhere prevents all writes, including earlier targets. */
    put32(f[1].code,0xdeadbeef);assert(!bare_apply(patches,3));
    assert((uint32_t)f[0].code[0]==0x004000c6);init(f+1,1);
    assert(!bare_apply(patches,2));assert(!owned_count);
    f[0].source[0x20]='X';BarePatch temp;assert(!bare_identity((uintptr_t)f,0,&temp));init(f,0);
    put32(f[0].header+0x1c,100);assert(!bare_identity((uintptr_t)f,0,&temp));init(f,0);
    assert(bare_apply(patches,3));
    /* A live foreign byte is not overwritten during restoration. */
    put32(f[1].code,0xdeadbeef);assert(!bare_restore());assert(owned_count==1);
    assert((uint32_t)f[1].code[0]==0xdeadbeef);
    init(f+1,1);assert(bare_restore());assert(!owned_count);
    assert(bare_apply(patches,3));
    /* GC/replaced prototype: never restore into its stale code address. */
    putptr(f[0].header+0x40,0);assert(bare_restore());
    assert((uint32_t)f[0].code[0]==0x008000c3);init(f,0);
    DWORD old;assert(VirtualProtect(f,sizeof(Fixture)*3,PAGE_READONLY,&old));
    assert(!bare_identity((uintptr_t)f,0,&temp));assert(!bare_apply(patches,3));
    assert(VirtualProtect(f,sizeof(Fixture)*3,old,&old));
    assert(VirtualFree(f,0,MEM_RELEASE));
    puts("PASS: glove removal/restore, idempotency, complete-set validation, foreign-byte rejection, expired prototypes and read-only pages.");return 0;
}
