// Project DIVA Mega Mix+ 11004484 and MOAR MACROS (2023-12-27).
// Build with Zig 0.13: zig cc -target x86_64-windows-gnu -Os -shared -s -o ShoulderGuard.dll ShoulderGuard.c -lkernel32
// Loaded via DIVA Mod Loader. Only runtime note lists are filtered.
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
__declspec(dllimport) Byte * __stdcall GetModuleHandleA(const char *);
static int matches(const Byte *m, U stamp, U size) {
    if(!m || m[0]!='M' || m[1]!='Z') return 0;
    U off=*(const U*)(m+0x3c);
    if(off>4096) return 0;
    return *(const U*)(m+off)==0x4550 && *(const U*)(m+off+8)==stamp && *(const U*)(m+off+80)==size;
}
static Byte *game,*plugin;
__declspec(dllexport) U removed=0;
__declspec(dllexport) void PostInit(void) {
    Byte *g=GetModuleHandleA("DivaMegaMix.exe"), *m=GetModuleHandleA("macros.dll");
    if((uintptr_t)g!=0x140000000ULL || !matches(g,0x635b31ab,0x23e73000) || !matches(m,0x658c854b,0x120000)) return;
    if(*(uintptr_t*)(m+0xdf030)!=(uintptr_t)(g+0xcc600c0) || *(uintptr_t*)(m+0xdf038)!=(uintptr_t)(g+0x1103e20)) return;
    game=g; plugin=m;
}
__declspec(dllexport) void OnFrame(void *swap) {
    (void)swap;
    if(!game || !plugin[0x118098]) return;
    List *notes=(List*)(game+0xcc600c0);
    removed+=filter(notes,*(Map**)(game+0x1103e20));
}
#endif
