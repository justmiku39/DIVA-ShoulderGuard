#ifndef DIVA_GATES
#define DIVA_GATES
#include <stdint.h>
typedef struct { unsigned press, rise, travel, reset; } Curve;
static const Curve standardCurve={32,36,72,10};
typedef struct {
    unsigned peak, low, down, output, upEdge, downEdge, queued, last, relaxed;
} Trigger;
static void sample(Trigger *t, unsigned v, Curve c, int hold) {
    // Use motion relative to the last peak or trough, not an absolute threshold alone.
    t->last=v;
    if (!t->down) {
        if(v<t->low)t->low=v;
        unsigned start=t->low<=c.reset?c.press:t->low+c.rise;
        if(start<c.press)start=c.press;
        if(v>=start) {
            t->down=1; t->relaxed=0; t->peak=v; t->downEdge=1;
        }
        return;
    }
    if(v>t->peak)t->peak=v;
    unsigned fall=t->peak*2/5;
    if(fall>c.travel)fall=c.travel;
    if(fall<26)fall=26;
    // During an active HOLD allow a relaxed finger until a clear release.
    if(v<=c.reset || (!hold && v<=180 && t->peak-v>=fall)){
        t->down=0; t->relaxed=0; t->low=v; t->upEdge=1;
    } else if (hold) {
        // A deep outward stroke alone never interrupts a sustained hold.
        // If there is a new squeeze, report a release before that new attack.
        if(!t->relaxed && v<=55 && t->peak-v>=fall) {
            t->relaxed=1; t->low=v;
        }
        if(t->relaxed) {
            if(v<t->low)t->low=v;
            if(v>=t->low+(c.rise<48?48:c.rise) && v>=c.press) {
                t->peak=v; t->relaxed=0; t->upEdge=t->downEdge=1;
            }
        }
    }
}
static unsigned frame(Trigger *t) {
    // A short real-world release and re-press can fall between game samples.
    // Send the release first. Only replay an observed edge on the next poll.
    if(t->output){
        t->output=t->down && !t->upEdge;
        t->queued=t->upEdge && t->downEdge;
    }else{
        t->output=t->down || t->downEdge || t->queued;
        t->queued=0;
    }
    t->upEdge=t->downEdge=0;
    return t->output;
}

#endif
