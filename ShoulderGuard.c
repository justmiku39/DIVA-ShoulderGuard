// Project DIVA Mega Mix+ 11004484 and MOAR MACROS (2023-12-27).
// Build with build.ps1 in this folder
// Loaded via DIVA Mod Loader. No disk patches. See hold_runtime.h for HOLD handling.
// The saved controller layout, menu input, and game files are untouched.
#include <stdint.h>
#include <stddef.h>
typedef uint32_t U;
typedef unsigned char Byte;
typedef struct { U *begin, *end, *cap; } List;
typedef struct Key { struct Key *next,*prev; U code; } Key;
typedef struct Node {
    struct Node *left,*parent,*right;
    Byte color,nil,pad[6];
    U id,align;
    Key *head;
    uint64_t count;
} Node;
typedef struct { Node *head; uint64_t size; } Map;
_Static_assert(offsetof(Node,head)==40 && sizeof(List)==24,"x64 required");

// A shared binding (e.g. keyboard plus controller) must not be removed.
static U singleKey(const Map *map, U id) {
    if (!map || !map->head || map->size > 128) return 0;
    Node *n=map->head->parent;
    for(int depth=0; n && !n->nil && depth<18; depth++) {
        if(n->id==id) {
            Key *h=n->head;
            return n->count==1 && h && h->next && h->next!=h && h->next->next==h ? h->next->code : 0;
        }
        n=(id<n->id)?n->left:n->right;
    }
    return 0;
}
static U bit(U k) { return k>=11 && k<=14 ? 1u<<(k-11) : 0; }
static U filter(List *notes,const Map *map) {
    U mask=0, original=0;
    for(U i=0;i<4;i++) {
        List l=notes[i];
        if(!l.begin || l.end<=l.begin || l.end>l.cap || l.end-l.begin>64) return 0;
        U seen=0;
        for(U *p=l.begin;p<l.end;p++) {
            if(*p>=60 && *p<=63) seen |= bit(singleKey(map,*p));
            if(*p==36 || *p==37) original |= 1u<<(*p-36);
        }
        if(!seen || (seen&(seen-1))) return 0;
        mask|=seen;
    }
    if(mask!=15 || !original) return 0;
    U remove=0;
    for(U j=0;j<2;j++) if((original&(1u<<j)) && bit(singleKey(map,36+j))) remove|=1u<<j;
    if(!remove) return 0;
    U count=0;
    for(U i=0;i<4;i++) {
        List *l=notes+i;
        U *w=l->begin;
        for(U *p=w;p<l->end;p++) {
            if((*p==36 || *p==37) && (remove&(1u<<(*p-36)))) { ++count; continue; }
            if(w!=p) *w=*p;
            ++w;
        }
        if(w!=l->end) l->end=w;
    }
    return count;
}

#ifndef UNIT_TEST
#include "usb.h"
#include "hold.h"

typedef void *(*NoteQuery)(void *list,const void *state,int note);
static NoteQuery original;
static Byte *game,*plugin;
static Usb pad;
static Curve curve;
static int rapid,transfer,quadFilter,holdGuard;

static U codes[4];
static uint16_t buttons;


static ULONGLONG lastFrame;
__declspec(dllexport) U removed=0;
// Read-only diagnostics: version, status, counts. No persistent input recording.
__declspec(dllexport) U telemetry[32]={0x0301};
#include "hold_runtime.h"
static int matches(const Byte *m,U stamp,U size){
    if(!m || m[0]!='M'||m[1]!='Z')return 0;
    U off=*(const U*)(m+0x3c);
    if(off>4096)return 0;
    return *(const U*)(m+off)==0x4550 && *(const U*)(m+off+8)==stamp && *(const U*)(m+off+80)==size;
}
static int isBound(const Map *map,U slot,U code) {
    if(!map||!map->head||map->size>128)return 0;
    Node *n=map->head->parent;
    for(int depth=0;n && !n->nil && depth<18;depth++){
        if(n->id==slot){
            if(!n->head||n->count>8)return 0;
            Key *q=n->head->next;
            for(int i=0;q && q!=n->head && i<8;i++,q=q->next)
                if(q->code==code)return 1;
            return 0;
        }
        n=(slot<n->id)?n->left:n->right;
    }
    return 0;
}
static int loadLayout(List *notes,const Map *map) {
    U mask=0;
    for(U i=0;i<4;i++){
        List l=notes[i];U code=0,foundFace=0;
        if(!l.begin||l.end<=l.begin||l.end>l.cap||l.end-l.begin>64)return 0;
        for(U *p=l.begin;p<l.end;p++){
            if(*p==faceSlot[i])foundFace=1;
            if(*p>=60 && *p<=63) {
                if(code)return 0;
                code=singleKey(map,*p);
                shoulderSlots[i]=*p;
                if(!bit(code))return 0;
            }
        }
        if(!code||!foundFace||!isBound(map,faceSlot[i],face[i]))return 0;
        if(codes[i]!=code)carried=0;
        codes[i]=code;mask|=bit(code);
    }
    return mask==15;
}
static int foreground(void){
    DWORD pid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    return pid==GetCurrentProcessId();
}
static int inFrame;
static void update(uint16_t native) {
    List *notes=(List*)(game+0xcc600c0);
    const Map *map=*(Map**)(game+0x1103e20);
    if(quadFilter)removed+=filter(notes,map);
    int layout=loadLayout(notes,map);
    int focus=foreground();
    ULONGLONG now=GetTickCount64();
    U continuous=lastFrame!=0 && now-lastFrame<80;
    lastFrame=now;
    // Only read the game's current HOLD indicator. No score or chart edits.
    const Byte *play=game+0x12f0f50;
    U hold=(*(const uintptr_t*)(play+8)==(uintptr_t)(game+0x12f0640) &&
            *(const U*)(play+0x133ac)==1)?*(const U*)(play+0x133b0)&0x3c0:0;
    previousButtons=buttons;
    unsigned triggerHold=holdTriggers((rapid && holdGuard && layout && focus && continuous)?hold:0,previousButtons,&carried,codes);
    telemetry[29]=triggerHold;
    int raw=rapid && pollPad(&pad,curve,triggerHold,focus && layout && continuous);
    buttons=native;
    telemetry[2]++;
    telemetry[3]=pad.count; telemetry[4]=pad.faults;telemetry[5]=pad.stale;
    telemetry[6]=(layout?1:0)|(focus?2:0)|(raw?4:0);telemetry[7]=hold;
    telemetry[8]=native&0x7ff8;
    inFrame=layout && focus;
    protectFrame=inFrame && continuous && transfer && telemetry[26]==1;
    if(!inFrame || !continuous) {
        telemetry[9]=native&0x7ff8;
        inFrame=0;
        return;
    }
    if(raw){
        buttons&=~((1u<<13)|(1u<<14));
        for(U j=0;j<2;j++){
            unsigned prev=pad.t[j].output;
            U down=frame(&pad.t[j]);
            buttons|=down<<(13+j);
            if(down&&!prev)telemetry[10+j]++;
        }
        telemetry[12]++;
    }
    // Never merge shoulder taps into a face slot.
    for(U i=0;i<4;i++)telemetry[17+i]=codes[i];
    telemetry[9]=buttons&0x7ff8;
}
// MOAR calls its original note query for the 4 faces and then the slides.
// Supply only the per-note query with a local snapshot. Never write to the
// shared controller object, menus or the user's saved key assignments.
static void *readNotes(void *out,const void *state,int note) {
    if(!plugin[0x118098] || !state || (unsigned)note>=4)return original(out,state,note);
    if(note==0)update(*(const uint16_t*)((const Byte*)state+0x30));
    if(!inFrame)return original(out,state,note);
    uint64_t view[9];
    memcpy(view,state,sizeof(view));
    memcpy((Byte*)view+0x30,&buttons,sizeof(buttons));
    return original(out,view,note);
}
static void loadOptions(void) {
    curve=standardCurve;
    curve.press=opt(L"Press",32,16,96);
    curve.rise=opt(L"Rise",36,20,70);
    curve.travel=opt(L"Travel",72,48,115);
    quadFilter=opt(L"QuadFilter",1,0,1);
    rapid=opt(L"Rapid",1,0,1);
    holdGuard=opt(L"HoldGuard",1,0,1);
    // Only change same-note HOLD cancellation by explicit opt-in.
    transfer=opt(L"Transfer",0,0,1);
    telemetry[21]=rapid;telemetry[22]=transfer;
    telemetry[23]=curve.press;telemetry[24]=curve.rise;telemetry[25]=curve.travel;
    telemetry[30]=quadFilter;telemetry[31]=holdGuard;
}
__declspec(dllexport) void PostInit(void) {
    Byte *g=(Byte*)GetModuleHandleA("DivaMegaMix.exe"),*m=(Byte*)GetModuleHandleA("macros.dll");
    if((uintptr_t)g!=0x140000000ULL || !matches(g,0x635b31ab,0x23e73000) || !matches(m,0x658c854b,0x120000))return;
    if(*(uintptr_t*)(m+0xdf030)!=(uintptr_t)(g+0xcc600c0) || *(uintptr_t*)(m+0xdf038)!=(uintptr_t)(g+0x1103e20))return;
    loadOptions();
    game=g;plugin=m;telemetry[1]=1;
    // OnFrame can handle the quad-only configuration without a note hook.
    if(!rapid && !transfer){telemetry[1]=2;return;}
    NoteQuery *slot=(NoteQuery*)(m+0x1180a0);
    if(!*slot || original || memcmp((const void*)*slot,"\x48\x89\x5c\x24\x10",5) ||
       memcmp(g+0x1dbef0,"\x8b\x53\x10\x49\x8b\xcd",6) ||
       memcmp(g+0x2aaff9,"\x4a\x8b\x44\xc1\x30",5))return;
    if(rapid)connectPad(&pad);
    telemetry[26]=transfer?(attachRule()?1:2):0;
    original=*slot;
    *slot=readNotes;
    telemetry[1]=2+(pad.dev!=NULL);
}
__declspec(dllexport) void OnFrame(void *swap) {
    (void)swap;
    if(!game)return;
    // Maintain a fresh baseline while menus are visible. The first gameplay
    // sample after a pause still uses the unmodified native state.
    if(pad.dev && GetTickCount64()-lastFrame>80)pollPad(&pad,curve,0,0);
    if(quadFilter && !original && plugin[0x118098])removed+=filter((List*)(game+0xcc600c0),*(Map**)(game+0x1103e20));
}
#endif
