#include <stdio.h>
#include <stdint.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>
#include "hold.h"
#include "gates.h"

static unsigned physical(const HoldSample *s, unsigned i,unsigned combo) {
    return ((combo&1)?1u<<arrow[i]:0) | ((combo&2)?1u<<face[i]:0) | ((combo&4)?1u<<s->shoulderKey[i]:0);
}
static uint64_t slots(const HoldSample *s, unsigned i, unsigned combo){
    return ((combo&1)?bit64(faceSlot[i]-1):0)|((combo&2)?bit64(faceSlot[i]):0)|((combo&4)?bit64(s->shoulderSlot[i]):0);
}
static void event(HoldSample *s, unsigned i, unsigned ongoing,unsigned tap) {
    s->live|=holdBit[i];
    s->previous|=physical(s,i,ongoing);
    s->physical|=physical(s,i,ongoing|tap);
    s->sources[i]=slots(s,i,ongoing|tap);
    s->down[i]=slots(s,i,ongoing|tap);
    s->tapped[i]=slots(s,i,tap);
}
static void basic(void){
    unsigned n=0;
    for(unsigned l=0;l<256;l++){
        HoldSample v={0};unsigned mask=0;
        for(unsigned i=0;i<4;i++){
            unsigned k=(l>>(i*2))&3;
            mask|=1u<<k;v.shoulderKey[i]=11+k;v.shoulderSlot[i]=63-k;
        }
        if(mask!=15)continue;
        for(unsigned i=0;i<4;i++) {
            unsigned j=(i+1)%4;
            for(unsigned keep=1;keep<=4;keep*=2)for(unsigned add=1;add<=4;add*=2){
                if(keep==add)continue;
                HoldSample s=v;event(&s,i,keep,add);
                unsigned expected=(keep==4||add==4)?holdBit[i]:0;
                assert(keepHold(&s)==expected);
                n++;
                // Normal release and untracked source must not sustain a hold.
                HoldSample bad=s;bad.sources[i]=s.tapped[i];assert(keepHold(&bad)==0);
                bad=s;bad.previous=0;assert(keepHold(&bad)==0);
                bad=s;bad.physical&=~physical(&s,i,add);assert(keepHold(&bad)==0);
                bad=s;bad.tapped[i]=0;assert(keepHold(&bad)==0);
                bad=s;bad.tapped[i]|=bit64(36);assert(keepHold(&bad)==0);
                bad=s;bad.down[i]=s.tapped[i];assert(keepHold(&bad)==0);
                // A mixed chord with a stock cancellation must still end.
                bad=s;event(&bad,j,2,1);assert(keepHold(&bad)==0);
                bad=s;event(&bad,j,4,0);assert(keepHold(&bad)==expected);
                bad=s;event(&bad,j,4,1);
                assert(keepHold(&bad)==(expected?(expected|holdBit[j]):0));
            }
            HoldSample both=v;event(&both,i,4|1,2);assert(keepHold(&both)==0);
        }
    }
    printf("PASS %u directed face / D-pad / shoulder cases, plus mixed chords and release guards\n",n);
}
static void triggers(void) {
    unsigned codes[4]={14,12,13,11},latched=0;
    assert(holdTriggers(64,1u<<8,&latched,codes)==0);
    assert(holdTriggers(64,(1u<<8)|(1u<<13),&latched,codes)==0);
    assert(holdTriggers(64,1u<<13,&latched,codes)==1);
    assert(holdTriggers(64,(1u<<8)|(1u<<13),&latched,codes)==1);
    assert(holdTriggers(192,(1u<<13)|(1u<<14),&latched,codes)==3);
    assert(holdTriggers(0,1u<<13,&latched,codes)==0);
    for(int valley=0;valley<200;valley++){
        Trigger t={0};
        sample(&t,255,standardCurve,1);assert(frame(&t));
        sample(&t,valley,standardCurve,1);
        sample(&t,255,standardCurve,1);
        assert(frame(&t)==(valley>55));assert(frame(&t));
        sample(&t,0,standardCurve,1);assert(!frame(&t));
        sample(&t,255,standardCurve,0);assert(frame(&t));
        sample(&t,valley,standardCurve,0);
        sample(&t,255,standardCurve,0);
        assert(frame(&t)==(valley>180));assert(frame(&t));
        sample(&t,0,standardCurve,0);assert(!frame(&t));
    }
    puts("PASS independent trigger owners and 400 normal/hold valley sweeps");
}
int main(void){basic();triggers();return 0;}
