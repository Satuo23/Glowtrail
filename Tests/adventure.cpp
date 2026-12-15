#include <initializer_list>
#include "Trail.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
using namespace Trail;
static Game g;
static int draws=0,high=0;
static void draw(float dt=.08f,float width=1440,float height=810){
    g.frame(dt,width,height);
    assert(0<g.count && g.count<Game::MaxQuads && g.hitCount<40);
    if(high<g.count)high=g.count;
    for(int i=0;i<g.count;i++){
        const Quad& q=g.quads[i];
        assert(q.image>=0 && q.image<TextureCount);
        assert(q.w>0 && q.h>0 && std::isfinite(q.x+q.y+q.w+q.h));
        assert(q.opacity>=0 && q.opacity<=1);
        assert(q.u>=0 && q.u+q.uw<=1.0001 && q.v>=0 && q.v+q.vh<=1.0001);
    }
    assert(g.voice<ClipCount && g.effect<ClipCount);
    ++draws;
}
static void press(int action){
    for(int i=0;i<g.hitCount;i++){
        auto target=g.hits[i];
        if(target.action!=action)continue;
        int actual=g.hit(target.x+target.w/2,target.y+target.h/2);
        if(actual==action){g.input(actual);return;}
    }
    std::printf("Missing button %d on screen %d, word %s, part %d\n",action,g.screen,g.data().word,g.part);
    std::fflush(stdout);assert(false);
}
static void walk(int level){
    g=Game{};g.init();g.input(ToRiver);g.save.level=level;g.begin();
    int gifts=0,jumps=0,counts[4]={};
    for(int step=0;step<480;++step){
        assert(g.screen==River && g.progress()==step);
        ++counts[g.activity];
        auto id=g.card;
        int target=g.correct();
        assert(target>=0);
        assert(std::strcmp(g.option(0),g.option(1)) && std::strcmp(g.option(0),g.option(2)) && std::strcmp(g.option(1),g.option(2)));
        draw();press(Listen);assert(g.voice>=0);
        draw();press(Catch);assert(g.save.bonus==step+1);
        draw();press(Picture);assert(g.hint>=1);
        if(level!=1 || step%17==0){
            press(First+((target+1)%3));draw();
            assert(g.progress()==step && g.chosen==-1 && g.misses==1);
        }
        do{
            draw();press(First+g.correct());++jumps;
            for(int i=0;i<40 && g.chosen>=0;i++)draw();
            assert(g.chosen==-1);
        }while(g.progress()==step);
        assert(g.progress()==step+1 && g.save.learned[id]!=0);
        if((step+1)%5==0){
            assert(g.screen==Gift && g.save.pending);
            if(!step || step%35==4){
                Save s=g.save;g=Game{};g.init(&s);assert(g.screen==Gift && g.progress()==step+1);
            }
            draw();press(Listen);assert(g.voice>=480&&g.voice<576);
            press(Spells+gifts%3);++gifts;assert(g.save.magic>=1 && g.save.magic<=12);
        }
    }
    assert(gifts==96 && g.learned()==120 && g.screen==Ending);
    for(int x:g.save.steps)assert(x==80);
    draw();press(Back);draw();
    assert(g.screen==River);
    std::printf("Mode %d: %d crossings, %d hops, %d story beats, %d collected. Tasks %d/%d/%d/%d\n",
                level,g.progress(),jumps,gifts,g.learned(),counts[0],counts[1],counts[2],counts[3]);
}
static void travelTo(int a){
    assert(g.screen==Explore);
    g.input(a);
    for(int i=0;i<170 && g.walkTo;i++)draw(.0625f);
    assert(!g.walkTo);
    draw();
}
static void testWorld(){
    // Version 5 save migration must preserve the river, settings and word book.
    Save v5{};
    v5.version=5;v5.area=2;v5.level=2;v5.steps[2]=6;v5.learned[41]=1;
    unsigned hash=2166136261u;
    for(int i=0;i<LegacyBytes-4;i++)hash=(hash^reinterpret_cast<const unsigned char*>(&v5)[i])*16777619u;
    v5.riverChecksum=hash;g.init(&v5);
    assert(g.save.version==7 && g.learned()==1 && g.progress()==6 && g.save.stars==6);
    g=Game{};g.init();draw();assert(g.screen==Explore);
    g.pointer(350,616);assert(g.walkTo==Find);while(g.walkTo)draw(.047f);
    assert(g.hasItem(0)&&g.save.stars==1&&g.save.hearts==1);
    g.input(Find);while(g.walkTo)draw();assert(g.save.stars==1);
    draw();press(GoHome);draw();press(Outfit);draw();
    press(PickPet+1);press(PickHat+5);assert(!g.save.companion && !g.save.hat);
    press(PickHat+1);assert(g.save.hat==1);
    press(Back);draw();press(Arrange);draw();press(Slot);draw();press(Slot+2);draw();
    assert(g.save.layout[2]==0);
    press(Grow);draw();press(Bloom+2);draw();press(Hang);
    assert(g.save.learned[2]&128);
    Save state=g.save;g=Game{};g.init(&state);draw();
    assert(g.screen==Cottage && g.save.hat==1 && g.save.layout[2]==0 && g.save.learned[2]&128);
    press(ToField);draw();
    travelTo(Hike);assert(g.save.area==5);
    travelTo(Hike+1);assert(g.save.area==0);
    travelTo(Hike+2);assert(g.save.area==3);
    travelTo(Hike+2);assert(g.save.area==0);
    // Keyboard and pointer must both work, including when a route crosses a building.
    float oldY=g.pip.y;
    g.steer(0,-1);draw();g.steer(0,0);draw();assert(g.pip.y<oldY);
    travelTo(Well);assert(g.screen==Studio);g.input(Back);draw();
    travelTo(Market);assert(g.screen==Shop);g.input(Back);draw();
    for(int i=0;i<6;i++){
        press(World);draw();press(Lands+i);draw();
        assert(g.save.area==i && g.screen==Explore);
        for(int j=0;j<6;j++){
            if(!g.hasItem(j))travelTo(Find+j);
            assert(g.hasItem(j));
            travelTo(Resident);assert(g.save.delivered[i]==j+1);
            if(!j)assert(g.save.companion==1);
        }
        travelTo(Treasure);assert(g.screen==Chest && g.voice==LockVoice+i*6);
        for(int k=0;k<6;k++){
            draw();press(Listen);assert(g.voice==LockVoice+i*6+k);
            int mistake=0;
            while(!g.lockOrder[mistake])++mistake;
            press(Stone+mistake);draw();press(Stone+mistake);assert(!g.lockStep);
            for(int j=0;j<3 && !g.notice;j++){
                int good=0;while(g.lockOrder[good]!=j)++good;
                draw();press(Stone+good);
            }
            assert(g.notice && g.save.opened[i]==k+1);
            draw();
            if(k<5)press(OpenChest);
        }
        draw();press(ReturnLoot);draw();assert(g.screen==Explore);
        state=g.save;g=Game{};g.init(&state);draw();
        assert(g.save.picked[i]==63 && g.save.delivered[i]==6 && g.save.opened[i]==6);
    }
    assert(g.save.stars==144 && g.save.hearts==144);
    for(int i=0;i<6;i++){
        g.travel(i);
        for(int j=0;j<6;j++){
            g.pip=g.point(Find+j);
            travelTo(Treasure);assert(g.screen==Chest);g.input(Back);draw();
            travelTo(Door);assert(g.screen!=Explore);g.input(Back);draw();
        }
    }
    for(int area=0;area<6;area++){
        g.travel(area);
        for(int i=0;i<4;i++){
            float w[]={1440,390,844,820},h[]={810,844,390,850};
            draw(.02f,w[i],h[i]);press(GoHome);draw(.02f,w[i],h[i]);press(Grow);
            draw(.02f,w[i],h[i]);press(Next);draw(.02f,w[i],h[i]);press(Back);
            draw(.02f,w[i],h[i]);press(Outfit);draw(.02f,w[i],h[i]);
            press(PickPet+area+1);press(PickHat+5);draw(.02f,w[i],h[i]);press(Back);
            draw(.02f,w[i],h[i]);press(ToField);draw(.02f,w[i],h[i]);press(OpenBag);
            draw(.02f,w[i],h[i]);press(Back);
        }
    }
    printf("Checked 36 finds, 36 requests, 36 chest puzzles, all routes, home and garden, outfits, reloading and v5 migration.\n");
}

int main(){
    testWorld();g=Game{};
    g.init();draw();press(ToRiver);draw();
    assert(!std::strcmp(g.data().word,"sun") && g.correct()==1);
    press(First);draw();press(First);assert(g.hint>=2);
    press(Rest);draw();press(Sound);assert(g.save.quiet);
    press(Motion);assert(g.save.reduced);
    press(Difficulty);assert(g.save.level==2);
    draw();press(Instructions);draw();press(Back);draw();press(Back);draw();
    press(World);draw();press(Lands+5);assert(g.save.area==5);
    Save backup=g.save;g=Game{};g.init(&backup);
    assert(g.save.area==5 && g.save.quiet);
    backup.area=17;g=Game{};g.init(&backup);assert(g.save.area==0);
    for(int i=0;i<3;i++)walk(i);
    press(Journal);draw();press(Previous);draw();press(Pages);draw();press(UseWord);
    assert(g.screen==Studio);
    for(int v=0;v<8;v++){
        g.verb=v;g.perform();
        for(int t=0;t<82;t++)draw();
        assert(g.lineTime<0);
    }
    for(int i=0;i<122;i++){
        g.change(0,1);g.change(2,-1);
        assert(g.actor!=g.object && g.actor!=92 && g.actor!=98);
    }
    for(int j=0;j<24;j++){draw(.05f,390,844);press(Mix);draw(.05f,390,844);press(Perform);}
    press(Back);draw();
    for(int area=0;area<6;area++){
        g.save.area=area;
        for(int step=0;step<80;step++){
            g.save.steps[area]=step;g.flash=0;
            g.begin();
            for(auto pair:{0,1,2,3}){
                int w[]={1440,390,844,1024},h[]={810,844,390,768};
                draw(.02f,w[pair],h[pair]);
                for(int a:{First,Second,Third,Picture,Listen,World,Journal,Make,Rest}){
                    bool ok=false;
                    for(int i=0;i<g.hitCount;i++)if(g.hits[i].action==a){
                        Hit q=g.hits[i];if(g.hit(q.x+q.w*.5f,q.y+q.h*.5f)==a)ok=true;
                    }
                    assert(ok);
                }
            }
        }
    }
    std::printf("Validated %d frames. Peak command count %d of %d.\n",draws,high,Game::MaxQuads);
}
