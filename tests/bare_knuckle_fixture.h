#ifndef BARE_KNUCKLE_FIXTURE_H
#define BARE_KNUCKLE_FIXTURE_H
typedef struct { unsigned char header[0x80],source[64]; uint64_t code[205]; } Fixture;
static void put32(void *p,uint32_t value){memcpy(p,&value,4);}
static void putptr(void *p,uintptr_t value){memcpy(p,&value,8);}
static void init(Fixture *f,int kind){
    static const unsigned first[]={1265,1304,1615},last[]={1302,1324,1692},count[]={99,51,410};
    memset(f,0,sizeof(*f));f->header[12]=9;
    put32(f->header+0x1c,count[kind]);put32(f->header+0x2c,first[kind]);put32(f->header+0x30,last[kind]);
    putptr(f->header+0x40,(uintptr_t)f->code);putptr(f->header+0x70,(uintptr_t)f->source);
    memcpy(f->source+0x20,"@lua/fighter.lua",17);
    if(kind==2){put32((char*)f->code+328*4,0x018087a4);put32((char*)f->code+383*4,0x9187c04a);}
    else {put32(f->code,0x004000c6);put32((char*)f->code+4,0x01c040c7);}
}
#endif
