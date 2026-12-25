#ifndef SG_HOLD_RULES
#define SG_HOLD_RULES
#include <stdint.h>

// In note order: circle, cross, triangle, square. The game stores the
// D-pad and face in slots 2n and 2n+1, but in direction order.
static const unsigned holdBit[4]={128,256,64,512};
static const unsigned face[4]={9,10,8,7}, arrow[4]={6,4,3,5};
static const unsigned faceSlot[4]={7,5,1,3};
typedef struct {
    uint64_t down[4], tapped[4], sources[4];
    unsigned live, physical, previous, shoulderKey[4], shoulderSlot[4];
} HoldSample;

static inline uint64_t bit64(unsigned k){return UINT64_C(1)<<k;}
static inline unsigned regularKeys(unsigned i){
    return (1u<<face[i])|(1u<<arrow[i]);
}

// Called only by the game's explicit same-note cancellation path.
// Return the notes to keep, or 0 if any overlapping event must cancel
// the shared hold. The game receives every original tap either way.
static inline unsigned keepHold(const HoldSample *s) {
    unsigned keep=0;
    for(unsigned i=0;i<4;i++) {
        if(!(s->live & holdBit[i]))continue;
        uint64_t tap=s->tapped[i],down=s->down[i];
        uint64_t stable=down & ~tap & s->sources[i];
        // Real release, incomplete handoff, or another required key lost.
        if(!stable)return 0;
        if(!tap)continue;
        unsigned k=s->shoulderKey[i],slot=s->shoulderSlot[i];
        if(k<11||k>14||slot<60||slot>63)return 0;
        uint64_t sh=bit64(slot),f=bit64(faceSlot[i]),a=f>>1;
        unsigned sf=1u<<face[i],sa=1u<<arrow[i],ss=1u<<k;
        unsigned fresh=s->physical & ~s->previous, old=s->physical & s->previous;
        if((down & ~(sh|f|a)) || (tap & ~down))return 0;
        // Only a real mapped controller key may qualify; keyboard aliases
        // alone and simultaneous face <-> D-pad retriggers follow stock.
        if(tap==sh) {
            if(!(fresh&ss) || !(((stable&f)&&(old&sf)) || ((stable&a)&&(old&sa))))return 0;
        } else if(tap==f || tap==a) {
            if(!(stable&sh) || !(old&ss) || (stable&(a|f)))return 0;
            if(!(fresh&(tap==f?sf:sa)))return 0;
        } else return 0;
        keep|=holdBit[i];
    }
    return keep;
}

// Apply the conservative gate only when the trigger is carrying the
// hold. A trigger tapped on top of an existing face / D-pad hold must
// still be able to re-arm rapidly.
static inline unsigned holdTriggers(unsigned live,unsigned previous,unsigned *latched,
                                     const unsigned codes[4]) {
    unsigned wanted=0;
    for(unsigned i=0;i<4;i++) {
        unsigned code=codes[i];
        if(!(live&holdBit[i]) || code<13 || code>14)continue;
        unsigned bit=1u<<(code-13);
        if((previous&(1u<<code)) && ((*latched&bit)||!(previous&regularKeys(i))))wanted|=bit;
    }
    *latched=wanted;
    return wanted;
}
#endif
