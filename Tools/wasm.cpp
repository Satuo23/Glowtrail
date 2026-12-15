#include "Trail.h"
using namespace Trail;
static Game game;
static Save loaded;
extern "C" {
void* memset(void* p,int v,unsigned long n){while(n)((unsigned char*)p)[--n]=(unsigned char)v;return p;}
void* memcpy(void* d,const void* s,unsigned long n){for(unsigned long i=0;i<n;i++)((unsigned char*)d)[i]=((const unsigned char*)s)[i];return d;}
Save* storage(){return &loaded;}
int bytes(){return sizeof(Save);}
void start(){game.init(&loaded);}
int revision(){return game.revision;}
int music(){return !game.save.quiet && !game.save.noMusic && (game.screen==River||game.screen==Explore||game.screen==Cottage||game.screen==Flight);}
const Save* saving(){return &game.save;}
const Quad* commands(){return game.quads;}
int stride(){return sizeof(Quad)/sizeof(float);}
int render(float dt,float w,float h,float x,float y){game.frame(dt,w,h,x,y);return game.count;}
int at(float x,float y){return game.hit(x,y);}
void tap(float x,float y){game.pointer(x,y);}
void steer(int x,int y){game.steer(x,y);}
void key(int k){game.key(k);}
int sound(int v){
    int& channel=v?game.voice:game.effect;
    int id=channel;channel=-1;return id;
}
}
