#include "Trail.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
using namespace Trail;
static Game g;
static int width=1440,height=810,frames=0;
static void tick(float dt=.046f){
    g.frame(dt,float(width),float(height));
    ++frames;
    assert(g.count>0 && g.count<Game::MaxQuads && g.hitCount<40);
    for(int i=0;i<g.count;i++){
        const auto& q=g.quads[i];
        assert(q.image>=0 && q.image<TextureCount && std::isfinite(q.x+q.y+q.angle));
        assert(q.u>-.0001f && q.u+q.uw>=-.0001f && q.u+q.uw<=1.0001f);
        assert(q.v>=0 && q.v+q.vh<=1.0001f);
    }
    assert(g.voice<ClipCount && g.effect<ClipCount);
}
static void tap(int a){
    for(int k=g.hitCount-1;k>=0;--k){
        Hit h=g.hits[k];
        float x=h.x+h.w*.5f,y=h.y+h.h*.5f;
        if(h.action==a && g.hit(x,y)==a && x>=0 && y>=0 && x<width && y<height){
            g.pointer(x,y);return;
        }
    }
    std::printf("No target %d in %dx%d, screen %d route %d\n",a,width,height,g.screen,g.flightId);
    std::fflush(stdout);assert(false);
}
static void reload(){
    auto old=g.save;
    g=Game{};
    g.init(&old);
    assert(!std::memcmp(&old,&g.save,sizeof(Save)));
    tick();
}
static void legacy(){
    g.init();tick();
    g.save.version=6;g.save.stars=18;g.save.hearts=21;g.save.hat=3;
    g.save.delivered[0]=2;g.save.picked[0]=3;g.save.learned[2]=208;g.save.companion=1;
    unsigned checksum=2166136261u;
    for(int i=0;i<WildBytes-4;i++)checksum=(checksum^reinterpret_cast<const unsigned char*>(&g.save)[i])*16777619u;
    g.save.wildChecksum=checksum;
    Save old=g.save;
    g=Game{};g.init(&old);
    assert(g.save.version==7 && g.save.stars==18 && g.save.hat==3 && g.save.delivered[0]==2);
    assert(g.save.learned[2]==208 && g.save.companion==1 && g.save.lights==0);
    reload();
    old=g.save;old.flights[1]=5;
    g=Game{};g.init(&old);assert(!g.save.stars);
}
static void dashAndShop(){
    tick();
    g.steer(1,0);g.key(16);
    float oldX=g.pip.x;
    for(int i=0;i<6;i++)tick();
    g.steer(0,0);assert(g.pip.x-oldX>218);tick();
    for(int i=0;i<21;i++){
        g.input(Firefly);
        for(int k=0;g.walkTo && k<230;k++)tick(.07f);
        assert(g.save.lights==i+1 && g.screen==Explore);
        if(i==0){
            g.key(75);tick();tap(PickTheme+5);assert(!g.save.theme);
            tap(PickTheme+1);assert(g.save.theme==1);
            tap(Back);tick();reload();
        }
    }
    g.key(72);tick();tap(ShopDoor);tick();tap(PickTheme+6);tap(Back);tick();
    assert(g.save.theme==6 && g.screen==Cottage);
    tap(OpenNest);tick();tap(PickBird+1);tick();
    assert(g.screen==Flight && g.base==Explore);
    g.key(70);tick();assert(g.screen==Explore);
}
static void routes(int level){
    g=Game{};g.init();g.save.level=level;g.save.reduced=level==0;
    tick();tap(Launch);tick();assert(g.screen==Flight);
    for(int area=0;area<6;area++){
        for(int round=0;round<20;round++){
            int layout=(round+area)%4;
            int widths[]={1440,390,1024,900},heights[]={810,844,768,920};
            width=widths[layout];height=heights[layout];
            tick();
            assert(g.screen==Flight && g.flightId==20*area+round);
            if(round==0){
                tap(Orb+1);
                for(int i=0;i<80 && !g.airFail;i++)tick();
                assert(g.guideTime>0 && g.save.pieces[area]==0);
                tap(FlyHint);tick();
                assert(g.voice>=area*80 && g.voice<(area+1)*80);
            }
            for(int piece=0;!g.airPhase;piece++){
                assert(piece<4 && g.save.pieces[area]==piece);
                tap(Orb+piece);
                for(int i=0;i<110 && g.airAim>=0;i++)tick();
                assert(g.airAim==-1 && !g.airFail);
                tick();
                if(!piece && round==0){
                    tap(Land);tick();reload();assert(g.save.pieces[area]==1);
                    g.key(70);tick();
                }
            }
            assert(g.save.flights[area]==round+1 && g.save.pieces[area]==0);
            assert(g.save.lights==area*20+round+1 && g.learned()==area*20+round+1);
            for(int k=0;k<100 && g.airPhase==1;k++)tick(.06f);
            assert(g.airPhase!=1);
            if(round==2 || round==19){
                assert(g.airPhase==2 && g.save.skyPet==area+1 && g.skyCount()==area+1);
                for(int k=0;k<45;k++)tick(.06f);
                if(round==2)tap(NextFlight);
                else{
                    tap(OpenNest);tick();tap(PickBird);assert(!g.save.skyPet);
                    tap(PickBird+area+1);assert(g.save.skyPet==area+1);tick();
                    if(area<5)tap(PickBird+area+2);
                    else{tap(Back);tick();}
                }
            }
        }
    }
    assert(g.save.stars==120 && g.save.hearts==120 && g.skyCount()==6);
    reload();g.key(72);tick();tap(Grow);tick();tap(Hang);tick();
    reload();assert(g.save.learned[g.save.lastWord-1]==(256|128));
    std::printf("Sky mode %d: 120 words, six hatched pets, six completed regions.\n",level);
}
int main(){
    legacy();dashAndShop();
    for(int i=0;i<3;i++)routes(i);
    std::printf("Sky tests passed across %d frames including v6 migration, dash, lights, market, retries and partial saves.\n",frames);
}
