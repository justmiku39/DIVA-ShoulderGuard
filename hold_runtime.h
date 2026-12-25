// The only intercepted operation is the in-process HOLD state update.
// The normal tick, timeout, release, and all unrelated callers continue unchanged.
#include "MinHook.h"
typedef int (*HoldUpdate)(Byte *,float,int,int *,Byte);
static HoldUpdate baseHold;
static const Byte *expectedCaller;
static unsigned previousButtons, protectFrame, carried;
static unsigned shoulderSlots[4];

static unsigned qualify(const Byte *state, const Byte *input) {
    HoldSample s={0};
    s.live=*(const U*)(state+0x10)&0x3c0;
    s.physical=buttons;
    s.previous=previousButtons;
    for(unsigned i=0;i<4;i++) {
        s.down[i]=*(const uint64_t*)(input+0x68+i*8);
        s.tapped[i]=*(const uint64_t*)(input+0xa8+i*8);
        s.sources[i]=*(const uint64_t*)(state+0x48+i*8);
        s.shoulderKey[i]=codes[i];
        s.shoulderSlot[i]=shoulderSlots[i];
    }
    return keepHold(&s);
}
static __attribute__((noinline)) int onHold(Byte *state,float dt,int held,int *result,Byte paused) {
    const Byte *from=(const Byte*)__builtin_return_address(0);
    if(from==expectedCaller && protectFrame && dt==0.0f && held==0 && !result &&
       !paused && state==game+0x12f0f50+0x133a0 && *(U*)(state+12)==1 &&
       *(Byte**)(game+0x12f0f50+8)==game+0x12f0640){
        telemetry[27]++;
        unsigned keep=qualify(state,game+0x12f0640);
        if(keep){
            for(U i=0;i<4;i++)if(keep&holdBit[i])telemetry[13+i]++;
            telemetry[28]++;
            return 0;
        }
    }
    return baseHold(state,dt,held,result,paused);
}
static int attachRule(void) {
    // Reject unsupported binaries and incompatible hooks. The return address
    // distinguishes the forced reset from the regular per-frame update.
    static const Byte updateSig[]={0x48,0x8b,0xc4,0x55,0x56,0x41,0x55,0x48,0x83,0xec,0x50,0x48,0x89,0x58,0x08};
    static const Byte endSig[]={0x45,0x33,0xc9,0x45,0x33,0xc0,0x0f,0x57,0xc9,0x49,0x8d,0x8d,0xa0,0x33,0x01,0x00,0xe8,0x30,0x6a,0,0,0x0f,0xb6,0x54,0x24,0x31};
    Byte *fn=game+0x273120;
    if(memcmp(fn,updateSig,sizeof(updateSig))||memcmp(game+0x26c6db,endSig,sizeof(endSig)))return 0;
    expectedCaller=game+0x26c6f0;
    if(MH_Initialize()!=MH_OK)return 0;
    if(MH_CreateHook(fn,(LPVOID)onHold,(LPVOID*)&baseHold)!=MH_OK)return 0;
    if(MH_EnableHook(fn)!=MH_OK)return 0;
    return 1;
}
