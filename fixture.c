#include "ShoulderGuard.c"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>
// This fixture runs in a separate unit-test process. No game required.
// Both calls go through the hook, only one is a forced cancellation.
static volatile unsigned calls;
static const Byte *returnHere;
static __attribute__((noinline)) int fakeUpdate(Byte *state,float dt,int held,int *result,Byte paused) {
    calls++;returnHere=__builtin_return_address(0);
    if(result)*result=held;
    return (int)dt+held+paused+*state+41;
}
static HoldUpdate volatile fn=fakeUpdate;
static int __attribute__((noinline)) cancel(Byte *state){
    int value=fn(state,0,0,NULL,0);
    return value+1;
}
static int __attribute__((noinline)) advance(Byte *state,float dt,int held,int *result,Byte paused){
    int value=fn(state,dt,held,result,paused);
    return value+2;
}
static void settingsTest(void) {
    WCHAR path[MAX_PATH];
    assert(settingsPath(path));
    // Never overwrite an existing config, even when the test is run manually.
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    assert(f!=INVALID_HANDLE_VALUE);
    CloseHandle(f);
    loadOptions();
    assert(quadFilter && rapid && holdGuard && !transfer);
    for(int mask=0;mask<16;mask++){
        const WCHAR *keys[]={L"QuadFilter",L"Rapid",L"HoldGuard",L"Transfer"};
        for(int j=0;j<4;j++)assert(WritePrivateProfileStringW(L"ShoulderGuard",keys[j],mask&(1<<j)?L"1":L"0",path));
        loadOptions();
        assert(quadFilter+2*rapid+4*holdGuard+8*transfer==mask);
    }
    assert(DeleteFileW(path));
    puts("PASS: defaults and all 16 INI switch combinations.");
}
int main(void) {
    settingsTest();
    // A separate fixture sets the guard's expected return address and input pointers.
    static uint64_t backing[0x1320000/8];
    game=(Byte*)backing;
    Byte *in=game+0x12f0640,*state=game+0x12f0f50+0x133a0;
    *(Byte**)(game+0x12f0f50+8)=in;
    *(U*)(state+0xc)=1;*(U*)(state+0x10)=64;
    codes[2]=13;shoulderSlots[2]=62;
    buttons=(1<<13)|(1<<8);previousButtons=1<<8;protectFrame=1;
    uint64_t *now=(uint64_t*)(in+0x68),*tap=(uint64_t*)(in+0xa8),*owners=(uint64_t*)(state+0x48);
    now[2]=bit64(62)|2; tap[2]=bit64(62); owners[2]=now[2];
    assert(qualify(state,in)==64);
    assert(cancel(state)==42);
    expectedCaller=returnHere;
    assert(MH_Initialize()==MH_OK);
    assert(MH_CreateHook(fakeUpdate,onHold,(LPVOID*)&baseHold)==MH_OK);
    assert(MH_EnableHook(fakeUpdate)==MH_OK);
    assert(cancel(state)==1 && calls==1 && telemetry[28]==1);
    assert(advance(state,0,0,NULL,0)==43 && calls==2);
    int check=0;
    assert(advance(state,4,512,&check,1)==560 && check==512 && calls==3);
    previousButtons=1<<13;tap[2]=2;
    assert(cancel(state)==1 && calls==3 && telemetry[28]==2);
    protectFrame=0;
    assert(cancel(state)==42 && calls==4);
    protectFrame=1;
    now[2]=3;tap[2]=2;owners[2]=3;buttons=(1<<8)|(1<<3);previousButtons=1<<3;
    assert(cancel(state)==42 && calls==5);
    assert(MH_DisableHook(fakeUpdate)==MH_OK);
    assert(MH_Uninitialize()==MH_OK);
    puts("PASS: isolated callback, both directions, original updates, regular retap and disabled mode.");
    return 0;
}
