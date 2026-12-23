#define UNIT_TEST
#include "ShoulderGuard.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static const U ids[] = {36,37,60,61,62,63};
static Node head,nodes[6];
static Key end[6],keys[6];
static Map map = {&head,6};
static U slots[4][5];
static List notes[4];

static void setup(const U layout[4]) {
    head.nil=1;
    head.parent=nodes;
    for(U i=0; i<6; ++i) {
        nodes[i].left=&head;
        nodes[i].right=i==5?&head:nodes+i+1;
        nodes[i].id=ids[i];
        nodes[i].head=end+i;
        nodes[i].count=1;
        end[i].next=end[i].prev=keys+i;
        keys[i].next=keys[i].prev=end+i;
        keys[i].code=i<2?12-i:layout[i-2];
    }
    // Circle, Cross, Triangle, Square. Give each a face, D-pad and macro ID.
    for(U i=0; i<4; ++i) {
        slots[i][0]=2*i;
        slots[i][1]=2*i+1;
        slots[i][2]=36;
        slots[i][3]=37;
        slots[i][4]=60+i;
        notes[i]=(List){slots[i],slots[i]+5,slots[i]+5};
    }
}

static U resolve(U down,const U layout[4]) {
    U active[64]={0}, result=0;
    for(U i=0;i<4;i++) {
        active[2*i]=(down>>i)&1;
        active[2*i+1]=(down>>(i+4))&1;
        active[60+i]=(down>>(8+layout[i]-11))&1;
    }
    active[36]=(down>>9)&1;
    active[37]=(down>>8)&1;
    for(U i=0;i<4;i++)
        for(U *p=notes[i].begin;p!=notes[i].end;p++) result|=active[*p]<<i;
    return result;
}

int main(void) {
    U layout[4]={12,11,14,13};
    setup(layout);
    keys[2].code=11;
    assert(!filter(notes,&map)); // duplicate shoulder
    setup(layout);
    notes[0].end--;
    assert(!filter(notes,&map)); // one macro missing
    setup(layout);
    nodes[0].count=2;
    keys[1].code=54;
    assert(!filter(notes,&map)); // shared and keyboard-only quad slots
    keys[1].code=11;
    assert(filter(notes,&map)==4);
    for(U i=0;i<4;i++) assert(slots[i][2]==36 && slots[i][3]==60+i);
    setup(layout);
    assert(!filter(notes,NULL));
    U layouts=0;
    for(U n=0;n<256;n++) {
        U mask=0;
        for(U i=0;i<4;i++) {
            layout[i]=11+((n>>(i*2))&3);
            mask|=bit(layout[i]);
        }
        if(mask!=15) continue;
        ++layouts;
        setup(layout);
        assert(filter(notes,&map)==8);
        assert(filter(notes,&map)==0);
        for(U i=0;i<4;i++) {
            assert(notes[i].end==slots[i]+3);
            assert(slots[i][0]==2*i && slots[i][1]==2*i+1 && slots[i][2]==60+i);
            U face=1u<<i, shoulder=1u<<(8+layout[i]-11);
            // Model overlapping holds and a new tap using distinct physical edges.
            U sequence[]={0,face,face|shoulder,shoulder,shoulder|face,face,0};
            for(U j=1;j<7;j++) {
                assert(resolve(sequence[j],layout)==(j==6?0:face));
                U pressed=sequence[j]&~sequence[j-1];
                assert(resolve(pressed,layout)==((j==1||j==2||j==4)?face:0));
            }
        }
        for(U down=0;down<4096;down++) {
            U expected=(down|(down>>4))&15;
            for(U i=0;i<4;i++) expected|=((down>>(8+layout[i]-11))&1)<<i;
            assert(resolve(down,layout)==expected);
        }
    }
    assert(layouts==24);
    puts("PASS: 24 layouts x 4096 states, overlap model and guard conditions");
}
