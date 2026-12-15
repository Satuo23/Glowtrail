#pragma once

// The Unreal HUD and the optional WebAssembly player run the same simulation.
// Sizes and positions in a frame are viewport pixels. Angles are degrees.
namespace Trail
{
#include "Art.inl"

struct Quad {
    int image;
    float x,y,w,h,u,v,uw,vh,angle;
    unsigned rgb;
    float opacity;
};
struct Save {
    int version, area, steps[6], magic, level, quiet, reduced, bonus, pending;
    int learned[120], gentle[120], found[6], noMusic;
    unsigned riverChecksum; // Version 5 ended here. Preserve progress when upgrading.
    int picked[6],delivered[6],opened[6];
    int stars,hearts,companion,hat,layout[8],lastWord;
    int posX,posY,location;
    unsigned wildChecksum; // End of version 6
    int flights[6], pieces[6], skyPet, lights, theme, fireflies[6];
    unsigned checksum;
};
constexpr int LegacyBytes=262*4, WildBytes=297*4;
static_assert(sizeof(Save)==WildBytes+22*4);
enum Screen { River, Map, Book, Pause, Gift, Help, Ending, Studio, Explore, Cottage, Pack, Chest, Wardrobe, Garden, Flight, Nest, Shop };
struct Point { float x,y; };
struct Errand {int word; const char *clue,*bring,*thanks;};
struct Lock {int word[3]; const char* clue;};
enum Action { None=0, First=1, Second, Third, Listen, Picture, Catch, World, Journal,
              Rest, Back, Previous, Next, Sound, Motion, Difficulty, Instructions,
              ChangeMagic, Make, Mix, Perform, UseWord, Music, Change=22, Lands=32, Pages=48, Spells=60,
              GoHome=70,ToField,ToRiver,OpenBag,Outfit,Arrange,Guide,Step,
              Hike=80,Gate=90,Resident,Door,Treasure,Bridge,Well,Market,
              Find=100,Slot=110,PickPet=120,PickHat=130,PackItem=140,Stone=150,OpenChest=154,ReturnLoot,Grow,Hang,Bloom=160,
              Launch=181,Dash,OpenNest,ShopDoor,Firefly,Land,NextFlight,FlyHint,SeekLight,PickTheme=194,PickBird=204,Orb=220 };
enum Activity { Read, Build, Riddle, Order };
enum SoundId { Intro=576, MagicVoice=580, BookVoice, FinaleVoice, CharmVoice, Tap=595, Hop, Chime, Plop, Page, Fanfare, Twinkle, Bubble, Song, Actor=604, Verb=726, Object=734, QuestVoice=856,LockVoice=964,ExploreVoice=1000,SkyVoice=1016,ClipCount=1031 };

struct Card {
    const char *word,*alt1,*alt2,*prefix,*suffix,*clue,*phrase;
    const char *part1,*part2,*part3,*start,*other1,*other2,*end;
};
struct Hit { float x,y,w,h; int action; };
struct Game {
    static constexpr int MaxQuads=1800;
    Save save{};
    Quad quads[MaxQuads]{};
    Hit hits[40]{};
    int count=0,hitCount=0,revision=0,voice=-1,effect=-1,hover=0;
    float width=0,height=0,scale=1,clock=0,age=0,move=0,shake=0,shine=0,spoken=0;
    float glowX=0,glowY=0;
    int actor=120,verb=0,object=100,lastPart=-1;
    float lineTime=-1;
    unsigned mixSeed=4;
    int card=0,part=0,wrong=-1,misses=0,chosen=-1,hero=-1,bookPage=0,readPage=-1;
    int order[3]{},hint=0;
    Activity activity=Read;
    Screen screen=Explore,base=Explore;
    Point pip{1120,644},goal{},camera{},via{};
    float zoom=1,runTime=0,walkX=0,walkY=0,saveDelay=0,focus=0,flash=0,thanks=0,transition=0;
    Point follower{};
    int buddyHeading=1;
    int facing=1,walkTo=0,pickedUp=-1,lastGift=-1,selected=-1,notice=0,trailTarget=-1;
    int bedPage=0,flower=-1;
    int lockStep=0,lockMiss=0,lockOrder[3]{},lockWords[3]{};
    bool moving=false;
    // Flight uses normalized positions so a course can rotate with the screen.
    Point glider{},airGoal{},wind{},trail[15]{},sparkPos{};
    float airTime=0,idleAir=0,airBurst=0,fanfare=0,guideTime=0,dash=0,restDash=0,lightFlash=0;
    int airAim=-1,airPhase=0,airFacing=1,airFail=0,airPick=-1,flightId=0;
    int skyCount() const;
    Point bubble(int index) const;
    Point firefly() const;
    void trailFx(float x,float y,int direction,float progress);
    void skyPal(int id,float x,float y,float size,bool left=false);
    void skyNest(float x,float y);
    void skyShop(float x,float y);
    void openFlight();
    void startDash();
    void takeLight();
    void skyTick(float dt);
    void flightScene();
    void aimAt(int index);
    void popBubble(int index);
    bool skyInput(int action);
    void steer(int dx,int dy);
    void pointer(float x,float y);
    void walk(int action);
    void route();
    void arrive(int action);
    void travel(int area,int entry=-1);
    void hike(float dt);
    void location();
    void earn(int word,int hearts=1,int stars=1);
    void describe();
    void prepareLock();
    void stone(int slot);
    void interact();
    bool adventureInput(int a);
    void field();
    void house();
    void garden();
    void wardrobe(float x,float y);
    void bag(float x,float y);
    void chest(float x,float y);
    void rewardRibbon();
    void badge(float x,float y);
    void sprite(int sheet,int slot,float x,float y,float size,float rotation=0,float alpha=1,bool flip=false);
    void pal(int id,float x,float y,float size,bool flip=false);
    void fox(float x,float feet,float size,int facingDir,bool running);
    void marker(const char* name,float x,float y,float maxWidth=195);
    void counter(float x,float y,int pic,int amount,int action);
    int quest() const;
    bool hasItem(int i) const;
    Point point(int a) const;
    bool small=false,arrived=false;
    void init(const Save* state=nullptr);
    void frame(float delta,float pixelW,float pixelH,float mx=-1,float my=-1);
    int hit(float x,float y) const;
    void input(int action);
    void key(int code);
    int correct() const;
    int learned() const;
    int progress() const;
    const char* option(int slot) const;
    const Card& data() const;
    void begin();
    void update(float dt);
    void persist();
    void read(int clip);
    void sfx(int clip);
    void solve();
    void activate(int slot);
    void show(Screen next);
    void listen();
    void rect(int image,float x,float y,float w,float h,float alpha=1,unsigned color=0xffffff,float angle=0,float u=0,float v=0,float uw=1,float vh=1);
    void hitbox(int action,float x,float y,float w,float h);
    void panel(int image,float x,float y,float w,float h,float radius=40,float alpha=1);
    void icon(int index,float x,float y,float size,float alpha=1,float tilt=0);
    void glow(float x,float y,float size);
    void label(const char* str,float x,float y,float size,unsigned ink,float limit=4000,float alpha=1);
    void lines(const char* str,float x,float y,float size,unsigned ink,float limit);
    void number(int value,float x,float y,float size,unsigned ink);
    void button(int action,int image,int symbol,float x,float y,float size,float rotation=0);
    void bar(int action,const char* str,float x,float y,float w,int image=T_teal);
    void landscape();
    void scenery();
    void studio();
    bool available(int id,bool isActor) const;
    void change(int which, int direction);
    void perform();
    void recite(float dt);
    void puppet(int id,float x,float y,float size,float turn=0,bool jumping=false);
    void header();
    void prompt();
    void scene();
    void magic();
    void popup();
    void atlas(float cx,float cy);
    void journal(float cx,float cy);
    void reward(float cx,float cy);
    float duration() const;
    float stumpX(int i) const;
    float stumpY(int i) const;
    float foot() const;
};
}
