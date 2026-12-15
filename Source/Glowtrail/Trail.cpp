#include "Trail.h"
namespace Trail
{
#include "TrailData.inl"
#include "Quests.inl"
struct Route {int word,n; const char* chunk[4];};
#include "SkyData.inl"
static_assert(sizeof(Routes)/sizeof(Route)==120);
#include "Durations.inl"
static_assert(sizeof(Cards)/sizeof(Card)==120 && sizeof(Story)/sizeof(char*)==96);
static constexpr unsigned Navy=0x193b50, Brown=0x632e18, White=0xfffdf3, Gold=0xffdf71, Sea=0x007a79;
static constexpr const char* Areas[]={"Fern Falls","Bloom Bend","Shell Bay","Honey Hill","Frost Peak","Star Hollow"};
static constexpr const char* Charms[]={"Rain","Snow","Stars","Bees","Owls","Bats","Leaves","Flowers","Bubbles","Hearts","Music","Sparks"};
static constexpr const char* Modes[]={"With pictures","Adventure","Mystery"};
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static float clamp(float x){return minf(1,maxf(0,x));}
static float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
static float mix(float a,float b,float t){return a+(b-a)*t;}
static float fract(float x){return x-int(x);}
static float wave(float a){
    // Periodic, bounded approximation to sin. No platform math dependency.
    float t=fract(a*0.159154943f);
    if(t<0)t+=1;
    float x=t*2-1;
    float y=-4*x*(1-(x<0?-x:x));
    return y*(.775f+.225f*(y<0?-y:y));
}
static unsigned hash32(unsigned n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static unsigned digest(const Save& s,unsigned size=sizeof(Save)){
    const auto* p=reinterpret_cast<const unsigned char*>(&s);
    unsigned h=2166136261u;
    for(unsigned i=0;i<size-sizeof(unsigned);++i)h=(h^p[i])*16777619u;
    return h;
}
static bool valid(const Save& s){
    if(s.area<0 || s.area>5 || s.level<0 || s.level>2 ||
       s.magic<0 || s.magic>12)return false;
    for(int a=0;a<6;a++) if(s.steps[a]<0 || s.steps[a]>10000000 || s.found[a]<0 || s.found[a]>s.steps[a]+1)return false;
    if(s.bonus<0 || s.bonus>60000006)return false;
    if(s.pending && (!s.steps[s.area] || s.steps[s.area]%5))return false;
    if(s.version==5)return s.riverChecksum==digest(s,LegacyBytes);
    if(s.version==6){if(s.wildChecksum!=digest(s,WildBytes))return false;}
    else if(s.version==7 && s.checksum==digest(s)){
        if(s.skyPet<0 || s.skyPet>6 || s.lights<0 || s.lights>100000000 || s.theme<0 || s.theme>6)return false;
        for(int i=0;i<6;i++){
            if(s.flights[i]<0 || s.flights[i]>10000000 || s.pieces[i]<0 ||
               s.pieces[i]>=Routes[i*20+s.flights[i]%20].n || s.fireflies[i]<0 || s.fireflies[i]>100000000)return false;
        }
        if(s.skyPet && s.flights[s.skyPet-1]<3)return false;
    }else return false;
    if(s.hat<0 || s.hat>5 || s.companion<0 || s.companion>6 ||
       s.lastWord<0 || s.lastWord>120 || s.hearts<0 || s.hearts>100000000 || s.stars<0 || s.stars>100000000)return false;
    for(int i=0;i<6;i++)if(s.picked[i]<0 || s.picked[i]>63 || s.delivered[i]<0 || s.delivered[i]>6 || s.opened[i]<0 || s.opened[i]>6)return false;
    int mask=0;
    for(int id:s.layout){if(id<0 || id>=8)return false;mask|=1<<id;}
    return mask==255 && s.posX>=70 && s.posX<=2270 && s.posY>=120 && s.posY<=1200;
}
void Game::init(const Save* state){
    if(state && valid(*state))save=*state;
    else {save=Save{};save.level=1;}
    if(save.version<6){
        save.stars=save.hearts=progress();
        save.posX=1120;save.posY=644;
        for(int i=0;i<8;i++)save.layout[i]=i;
    }
    if(save.version<7){
        save.version=7;
        for(int i=0;i<6;i++)save.flights[i]=save.pieces[i]=save.fireflies[i]=0;
        save.skyPet=save.lights=save.theme=0;
    }
    pip={float(save.posX),float(save.posY)};
    base=save.pending || save.location==1?River:save.location==2?Cottage:Explore;
    screen=save.pending?Gift:base;
    begin();persist();
}
void Game::persist(){ save.checksum=digest(save); ++revision; }
void Game::sfx(int clip){if(!save.quiet)effect=clip;}
void Game::read(int clip){if(!save.quiet){ voice=clip;spoken=1.4f; }}
int Game::learned() const {int n=0;for(int x:save.learned)if(x)n++;return n;}
int Game::progress() const {int n=0;for(int x:save.steps)n+=x<80?x:80;return n;}
const Card& Game::data() const {return Cards[card];}
void Game::begin(){
    const int n=save.steps[save.area],round=n/80,b=n%80;
    // Four passes over the same vocabulary with a different task every pass.
    // A permutation of twenty spaces each pass keeps the repeats spaced out.
    const int group=b/20,pos=b%20;
    const int ix=(pos+group*5+round*7)%20;
    card=save.area*20+ix;
    activity=Activity((ix%4+group+round)%4);
    if(save.level==0 && activity==Riddle)activity=Read;

    if(save.level==2 && activity==Read)activity=Riddle;
    unsigned h=hash32(n+save.area*213+43);
    int start=int(h%3);
    if(n==0 && save.area==0)start=2;
    if(activity==Order && !start && !(h&256))start=1;
    order[0]=start;order[1]=(start+1)%3;order[2]=(start+2)%3;
    if((h&256) && n>0){int t=order[1];order[1]=order[2];order[2]=t;}
    if(save.area==0 && n==3 && activity==Order){order[0]=1;order[1]=2;order[2]=0;}
    hero=chosen=wrong=-1;part=misses=0;hint=save.level==1 && save.gentle[card]?1:0;move=shake=shine=age=0;arrived=false;
    readPage=-1;
}
int Game::correct() const {for(int i=0;i<3;i++)if(order[i]==part)return i;return -1;}
const char* Game::option(int slot) const{
    const Card& c=data();
    const int j=order[slot];
    if(activity==Order)return !j?c.part1:j==1?c.part2:c.part3;
    if(activity==Build)return !j?c.start:j==1?c.other1:c.other2;
    return !j?c.word:j==1?c.alt1:c.alt2;
}
void Game::show(Screen next){
    if(next==Explore || next==Cottage || next==River){
        base=next;
        save.location=base==River?1:base==Cottage?2:0;
        location();
    }
    moving=false;walkTo=0;selected=-1;dash=0;
    screen=next;hover=None;hitCount=0;spoken=0;voice=-2;readPage=-1;
    if(next==Chest)prepareLock();
    if(next==Nest)read(SkyVoice+11);
    if(next==Shop)read(SkyVoice+(save.lights?13:12));
    sfx(Page);
}
void Game::listen(){
    if(screen==Gift){read(480+save.area*16+(save.steps[save.area]-1)%80/5);return;}
    if(screen==Ending){read(FinaleVoice);return;}
    if(screen==Book){read(BookVoice);return;}
    if(screen!=River)return;
    if(activity==Order)read(card*4+3);
    else if(activity==Riddle && !hint)read(card*4+2);
    else if(activity==Build)read(card*4);
    else read(card*4+1);
    hint++;
}
void Game::activate(int slot){
    if(chosen>=0 || slot<0 || slot>2 || (activity==Order && order[slot]<part))return;
    if(slot!=correct()){
        wrong=slot;misses++;shake=.46f;hint++;sfx(Plop);
        read(card*4+(activity==Order?3:0));
        return;
    }
    chosen=slot;move=.001f;wrong=-1;shake=0;arrived=false;sfx(Hop);
    if(activity!=Order || part==2)read(card*4+(activity==Order?3:activity==Read?1:0));
}
void Game::solve(){
    const int n=++save.steps[save.area];
    save.learned[card]|=1<<int(activity);
    save.gentle[card]=misses>0;
    earn(card);
    if(n%5==0){
        save.pending=1;
        show(Gift);sfx(Fanfare);
        listen();
    }
    persist();begin();
}
void Game::input(int a){
    if(skyInput(a) || adventureInput(a))return;
    if(screen==Studio){
        if(a==Back || a==Rest){show(base);return;}
        if(a==Perform || a==Listen){perform();return;}
        if(a==Mix){
            mixSeed=hash32(mixSeed+17);
            for(int j=0;j<3;++j){
                int n=1+int((mixSeed>>(j*8))%13);
                while(n-->0)change(j,1);
            }
            perform();
            return;
        }
        if(a>=Change && a<Change+6)change((a-Change)/2,(a-Change)%2?1:-1);
        return;
    }
    if(a==None)return;
    if(a==Listen){listen();return;}
    if(screen==River){
        if(a==Rest){show(Pause);return;}
        if(chosen>=0)return;
        if(a==World){show(Map);return;}
        if(a==Make){show(Studio);perform();return;}
        if(a==Journal){show(Book);bookPage=save.area*2+(card%20)/10;return;}
        if(a>=First && a<=Third)activate(a-First);
        if(a==Picture){hint++;read(card*4+(activity==Order?3:0));}
        if(a==Catch && save.found[save.area]<=save.steps[save.area]){
            save.found[save.area]=save.steps[save.area]+1;
            save.bonus++;shine=1;sfx(Twinkle);persist();
        }
        return;
    }
    if(screen==Gift){
        if(a>=Spells && a<Spells+3){
            int spell=((save.steps[save.area]/5-1+save.area)%4)*3+(a-Spells);
            save.magic=spell+1;save.pending=0;
            bool done=progress()==480 && save.steps[save.area]==80;
            if(save.steps[save.area]%80==0 && !done){
                for(int i=1;i<=6;i++){
                    int next=(save.area+i)%6;
                    if(save.steps[next]<80){save.area=next;break;}
                }
            }
            show(done?Ending:River);begin();read(done?FinaleVoice:CharmVoice+spell);
            sfx(Twinkle);persist();
        }
        return;
    }
    if(a==Back){show(screen==Help?Pause:base);return;}
    if(screen==Map && a>=Lands && a<Lands+6){
        travel(a-Lands);return;
    }
    if(screen==Book){
        if(a==UseWord && readPage>=0){
            object=readPage;actor=120;show(Studio);perform();return;
        }
        if(a==Previous||a==Next){bookPage=(bookPage+(a==Previous?11:1))%12;readPage=-1;sfx(Page);}
        if(a>=Pages && a<Pages+10){
            int ix=bookPage*10+a-Pages;
            if(save.learned[ix]){readPage=ix;read(ix*4+1);}
        }
        return;
    }
    if(screen==Pause){
        if(a==Instructions){show(Help);return;}
        if(a==Sound){save.quiet=!save.quiet;voice=-2;}
        if(a==Music)save.noMusic=!save.noMusic;
        if(a==Motion)save.reduced=!save.reduced;
        if(a==Difficulty){save.level=(save.level+1)%3;if(chosen<0)begin();}
        if(a==ChangeMagic){
            // Each story stop makes all three of its spells available for repeat play.
            bool unlocked[4]{};
            for(int r=0;r<6;r++){
                for(int k=0;k<4 && (k+1)*5<=save.steps[r];k++)unlocked[(k+r)%4]=true;
            }
            do{save.magic=(save.magic+1)%13;}while(save.magic && !unlocked[(save.magic-1)/3]);
        }
        sfx(Tap);persist();
    }
}
void Game::key(int code){
    if(code==69)input(SeekLight);
    if(code==70)input(screen==Flight?Land:Launch);
    if(code==16)input(Dash);
    if(code==78)input(screen==Nest?Back:OpenNest);
    if(code==75)input(screen==Shop?Back:ShopDoor);
    if(screen==Flight && (code==32 || code==13)){input(airPhase==2?NextFlight:FlyHint);return;}
    if(code==27){
        if(screen==River || screen==Explore)input(Rest);
        else if(screen!=Gift)input(Back);
    }
    if(code>=1 && code<=3){
        if(screen==Chest)input(Stone+code-1);
        else if(screen==Studio)input(Change+2*code-1);
        else if(screen==Gift)input(Spells+code-1);
        else if(screen==River)input(First+code-1);
    }
    if(code==32 || code==13){if(screen==Explore)interact();else input(Listen);}
    if(code==72)input(screen==Cottage?ToField:GoHome);
    if(code==73)input(screen==Pack?Back:OpenBag);
    if(code==82)input(screen==River?ToField:ToRiver);
    if(code==77)input(screen==Map?Back:World);
    if(code==66)input(screen==Book?Back:Journal);
    if(code==83)input(screen==Studio?Back:Make);
    if((screen==Book || screen==Garden) && (code==37 || code==39))input(code==37?Previous:Next);
}
float Game::duration() const{
    // Leave time to see and hear the filled-in sentence.
    return activity==Read || activity==Order?maxf(2.15f,Completion[card*2+(activity==Order)]+.45f):2.05f;
}
void Game::update(float dt){
    spoken=maxf(0,spoken-dt);
    if(screen==River||screen==Explore||screen==Cottage)flash=maxf(0,flash-dt);
    lightFlash=maxf(0,lightFlash-dt);
    if(screen==Flight){skyTick(dt);return;}
    if(screen==Explore){hike(dt);return;}
    if(screen==Cottage || screen==Chest || screen==Wardrobe || screen==Garden){if(!save.reduced)clock+=dt;return;}
    if(screen==Studio){if(!save.reduced)clock+=dt;recite(dt);return;}
    if(screen!=River)return;
    const float oldAge=age;
    age+=dt;
    if(chosen<0 && spoken<=0 && age>=.48f && oldAge<.48f){
        if(activity==Order || (save.level==0 || (save.level==1 && save.gentle[card]))){
            read(card*4+(activity==Order?3:activity==Riddle?2:activity==Read?1:0));
        }else if(activity==Riddle && save.level==1)read(card*4+2);
        else if(activity==Build && save.level==1)read(card*4);
    }
    if(oldAge<13 && age>=13 && !hint && chosen<0 && part==0 && spoken<=0){
        read(Intro+int(activity));
    }
    if(!save.reduced)clock+=dt;
    shake=maxf(0,shake-dt);shine=maxf(0,shine-dt);
    if(chosen>=0){
        move+=dt;
        if(move>=.58f && !arrived){arrived=true;sfx(Chime);}
        if(activity==Order && part<2){
            if(move>.83f){hero=chosen;chosen=-1;move=0;part++;}
        }else if(move>=duration())solve();
    }
}
// Rendering primitives. The texture list and command stream are shared with AGlowHUD.
void Game::rect(int image,float x,float y,float w,float h,float alpha,unsigned color,float angle,float u,float v,float uw,float vh){
    if(count>=MaxQuads || alpha<=0 || w<=0 || h<=0 || x+w<0 || y+h<0 || x-w>width || y-h>height)return;
    quads[count++]={image,(x-w*.5f)*scale,(y-h*.5f)*scale,w*scale,h*scale,u,v,uw,vh,angle,color,clamp(alpha)};
}
void Game::hitbox(int action,float x,float y,float w,float h){
    if(hitCount<40)hits[hitCount++]={(x-w*.5f)*scale,(y-h*.5f)*scale,w*scale,h*scale,action};
}
int Game::hit(float x,float y) const{
    for(int i=hitCount-1;i>=0;--i){
        const auto& z=hits[i];
        if(x>=z.x && x<z.x+z.w && y>=z.y && y<z.y+z.h)return z.action;
    }
    return None;
}
void Game::panel(int image,float x,float y,float w,float h,float radius,float alpha){
    float r=minf(minf(w,h)/2,radius);
    float ax[]={x-w*.5f,x-w*.5f+r,x+w*.5f-r,x+w*.5f};
    float ay[]={y-h*.5f,y-h*.5f+r,y+h*.5f-r,y+h*.5f};
    constexpr float uv[]={0,.375f,.625f,1};
    for(int i=0;i<3;++i)for(int j=0;j<3;++j){
        if(ax[i+1]-ax[i]<.01f || ay[j+1]-ay[j]<.01f)continue;
        rect(image,(ax[i]+ax[i+1])*.5f,(ay[j]+ay[j+1])*.5f,ax[i+1]-ax[i]+.47f/scale,ay[j+1]-ay[j]+.47f/scale,alpha,0xffffff,0,uv[i],uv[j],uv[i+1]-uv[i],uv[j+1]-uv[j]);
    }
}
void Game::icon(int index,float x,float y,float size,float alpha,float tilt){
    rect(T_icons,x,y,size,size,alpha,0xffffff,tilt,float(index%13)/13,float(index/13)/12,1.f/13,1.f/12);
}
void Game::glow(float x,float y,float size){
    rect(T_aura,x,y,size*1.8f,size*1.8f,.7f,0xffe326);
    rect(T_glow,x,y,size*1.28f,size*.855f);
}
static float length(const char* str,float size){
    float w=0;
    while(*str){w+=Advance[int(*str)-32];str++;}
    return w*size;
}
void Game::label(const char* str,float x,float y,float size,unsigned ink,float limit,float alpha){
    float em=length(str,1);
    if(em<.001f)return;
    size=minf(size,limit/em);
    x-=em*size/2;
    while(*str){
        int j=int(*str++)-32;
        float w=size*Advance[j];
        if(j)rect(T_letters,x+w*.5f,y+.053f*size,size*112/88,size*128/88,alpha,ink,0,(j%16)/16.f,(j/16)/6.f,1.f/16,1.f/6);
        x+=w;
    }
}
void Game::lines(const char* str,float x,float y,float size,unsigned ink,float limit){
    float total=length(str,size);
    if(total<=limit){label(str,x,y,size,ink,limit);return;}
    float w=0,distance=total;
    int at=0;
    for(int i=0;str[i] && i<120;++i){
        float d=total*.5f-w;if(d<0)d=-d;
        if(str[i]==' ' && d<distance){at=i;distance=d;}
        w+=Advance[int(str[i])-32]*size;
    }
    if(at==0){label(str,x,y,size,ink,limit);return;}
    char first[128];for(int i=0;i<at;i++)first[i]=str[i];first[at]=0;
    size=minf(size,limit/maxf(length(first,1),length(str+at+1,1)));
    label(first,x,y-.54f*size,size,ink);
    label(str+at+1,x,y+.54f*size,size,ink);
}
void Game::number(int value,float x,float y,float size,unsigned ink){
    char buf[16];int i=15;buf[i]=0;
    do{buf[--i]=char(48+value%10);value/=10;}while(value>0);
    label(buf+i,x,y,size,ink,105);
}
void Game::button(int action,int image,int symbol,float x,float y,float size,float rotation){
    hitbox(action,x,y,size,size);
    if(hover==action && !save.reduced)size*=1.07f;
    rect(image,x,y,size,size);
    if(symbol>=0)rect(symbol,x,y-size*.042f,size*.68f,size*.68f,1,0xffffff,rotation);
    else icon(-symbol,x,y-size*.04f,size*.72f);
}
void Game::bar(int action,const char* str,float x,float y,float w,int image){
    const float h=screen==Pause && image==T_cream?63:74;
    hitbox(action,x,y,w,h);
    if(hover==action && !save.reduced)y-=3;
    panel(image,x,y,w,h,32);
    label(str,x,y-5,36,image==T_teal?White:Navy,w-40);
}
float Game::stumpX(int i) const{return width*(small?.168f+.332f*i:.37f+.231f*i);}
float Game::stumpY(int i) const{
    const float bob=wave(clock*1.8f+i*2.1f)*4;
    return height*(small?.813f:.78f)+bob+(i==1?-15.f:4.f);
}
float Game::foot() const{return height*(small?.595f:.746f);}
void Game::landscape(){
    float w=maxf(width,height*1.777f),h=w*.5625f;
    rect(save.area,width*.5f,height*.5f-.15f*(h-height),w+1,h+1);
    // Ripples and little flecks are animated separately from the painted scenery.
    for(int i=0;i<44;i++){
        float t=fract(.113f*i+.4f*clock);
        float a=wave(t*3.14159f);
        float x=width*fract(i*.618f+clock*.009f),y=height*(.716f+.28f*fract(i*.374f));
        rect(T_dot,x,y,a*55+4,2,a*.62f,0xd4ffff);
        if(!(i%4))rect(T_spark,x,y,12*a,22*a,a,0xeaffff);
    }
    for(int i=0;i<30;i++){
        float x=width*fract(i*.627f+.012f*clock),y=height*(.1f+.56f*fract(1+i*.371f+clock*.021f));
        float a=.45f+.45f*wave(2*clock+i*7.9f);
        rect(T_aura,x,y,42,42,a*.55f,0xffdf48);
        rect(i%3?T_dot:T_spark,x,y,i%3?6:18,i%3?6:20,a,0xffffac);
    }
}
void Game::magic(){
    if(!save.magic)return;
    int m=save.magic-1;
    float t=clock*(m==0?.63f:.11f);
    int n=m==0?58:m>=3&&m<=5?5:18;
    for(int i=0;i<n;i++){
        float f=fract(t+i*.318f),x=width*fract(i*.5751f+t*.16f),y=(height+60)*f-30;
        float a=wave(f*3.1415f);
        if(!m)rect(T_dot,x,y,3,34,a*.74f,0xc4faff,18);
        else if(m>=3 && m<=5){
            icon(m+136,x,foot()-height*(.12f+.25f*fract(.357f*i))+wave(i+clock*2)*26,50,.96f,12*wave(clock*3+i));
        }else{
            if(m>=8)y=height-y;
            icon(m+136,x+wave(clock+3*i)*30,y,21+12*wave(i),a*.85f,wave(clock+4*i)*40);
        }
    }
}
void Game::scenery(){
    landscape();magic();
    float x=small?135:191,y=foot();
    const bool finalHop=chosen>=0 && (activity!=Order || part==2);
    float leave=finalHop && !save.reduced?smooth((move-duration()+.45f)/.45f):0;
    float landX=x-79-width*leave;
    rect(T_bank,landX,y+21,small?494:546,small?247:273);
    rect(T_dot,landX+90,y+1,180,29,.42f,0x2f4017);
    if(leave>0){
        // The next bank enters from upstream as Pip takes the last leap.
        rect(T_bank,landX+width,y+21,small?494:546,small?247:273);
        rect(T_dot,landX+width+90,y+1,180,29,.42f,0x2f4017);
    }
    rect(T_lilies,small?145:92,height-17+wave(clock)*3,233,116,1,0xffffff,-6);
    rect(T_lilies,width-17,height-68+wave(clock+2)*4,247,124,1,0xffffff,8);
    if(!small)rect(T_lilies,width*.478f,height-2+wave(clock+3)*3,109,54);
    float scaleLog=small?.85f:1;
    for(int i=0;i<3;i++){
        const bool used=activity==Order && order[i]<part;
        bool chosenLog=i==chosen;
        float sx=stumpX(i),sy=stumpY(i);
        if(leave>0)sx-=leave*width;
        float bounce=chosenLog && arrived && !save.reduced?12*wave(clamp((move-.58f)*3)*3.14f):0;
        bool hot=hover==First+i && !used && chosen<0;
        sy+=bounce-(hot&&!save.reduced?8:0);
        rect(T_aura,sx,sy+59,360*scaleLog,60,.42f,0x003e55);
        rect(T_stump,sx,sy+20,316*scaleLog,110*scaleLog);
        const bool hintOn=(hint>=2 || misses>=2) && i==correct();
        float sw=237*scaleLog;
        float pulse=wave(clock*5);
        if(((hot||hintOn) && !used)||chosenLog){
            rect(T_aura,sx,sy-66,400*scaleLog,240,.53f+.16f*pulse,0xfffa80);
        }
        if(!used && !(chosenLog&&arrived)){
            if(i==wrong && shake>0 && !save.reduced)sx+=10*wave(shake*46);
            float size=activity==Build?60:57;
            float cardY=sy-62*scaleLog;
            panel(chosenLog||hintOn?T_mint:hot?T_paper:T_cream,sx,cardY,sw,103*scaleLog,39);
            label(option(i),sx,cardY-6,size*scaleLog,Navy,sw-37);
            if(chosen<0)hitbox(First+i,sx,sy-25,scaleLog*307,188*scaleLog);
        }
    }
    float px=hero<0?x:stumpX(hero),py=hero<0?y:stumpY(hero)-10;
    float pose=0,direction=1;
    bool airborne=false;
    if(chosen>=0){
        float t=clamp(move/.58f);
        if(hero>=0 && stumpX(chosen)<px)direction=-1;
        if(save.reduced)t=t<.5f?0:1;
        float arc=4*t*(1-t);
        px=mix(px,stumpX(chosen),t)-leave*width;
        py=mix(py,stumpY(chosen)-10,t)-arc*minf(181,height*.18f);
        if(arc>0){pose=1-2*t;airborne=true;}
        if(leave>0){
            px=mix(stumpX(chosen),x,leave);
            py=mix(stumpY(chosen)-10,y,leave)-540*leave*(1-leave);
            pose=1-2*leave;direction=1;airborne=true;
        }
        if(arrived){
            for(int n=0;n<18;n++){
                float f=clamp((move-.58f)*1.2f),r=save.reduced?68:40+134*f;
                float dx=r*wave(n*2.4f),dy=r*wave(n*2.4f+1.57f)-92;
                rect(T_spark,px+dx,py+dy,28-16*f,39-23*f,1-f,n%2?0xffed44:0xffffff,n*21.f);
            }
        }
    }
    if(airborne && !save.reduced){
        rect(T_jump,px,py-87,310,155,1,0xffffff,-pose*19*direction,direction<0?1:0,0,direction,1);
    }else{
        float h=(hero<0 && chosen<0?227:187)+wave(clock*3)*3;
        rect(T_pip,px,py-.424f*h,h,h,1,0xffffff,0,direction<0?1:0,0,direction,1);
        if(save.hat){
            const int hats[]={-1,143,127,152,2,106};
            icon(hats[save.hat],px+h*.239f*direction,py-h*.79f,h*(save.hat==1?.23f:.32f),1,-10*direction);
        }
    }
    if(chosen<0){
        bool hide=(activity==Riddle && save.level!=0) || (save.level==2 && activity!=Build);
        float tx=small?353:x+123,ty=small?y-189:y-251;
        if(!small && height<780)ty=y-229;
        if(hero>=0){tx=small?353:268;ty=y-167;}
        ty+=4*wave(clock*2);
        rect(T_thought,tx,ty,166,141);
        if(hero<0){
            rect(T_dot,tx+1,ty+76,23,23,1,0xfffdf2);
            rect(T_dot,tx-6,ty+96,12,12,1,0xfffdf2);
        }
        if(!hide || hint)icon(card,tx,ty-4,103,1,5*wave(clock*1.5f));
        else label("?",tx,ty-6,85,Sea);
        hitbox(Picture,tx,ty,174,151);
        if(hero<0)hitbox(Picture,x,y-84,202,158);
        glowX=width*(small?.8f:.84f)+34*wave(clock*.83f+card);
        glowY=height*(small?.49f:.426f)+22*wave(clock*1.7f+card);
        if(save.found[save.area]<=save.steps[save.area] || shine>0){
            float p=smooth(1-shine);
            bool taken=save.found[save.area]>save.steps[save.area];
            if(taken){glowX=mix(glowX,width-451,p);glowY=mix(glowY,68,p);}
            glow(glowX,glowY,85+8*wave(2*clock));
            if(!taken)hitbox(Catch,glowX,glowY,113,97);
        }
    }
}
void Game::header(){
    const float y=64;
    rect(T_sign,168,y,319,112);
    icon(120,74,y-1,69,1,-9);
    label(Areas[save.area],198,y+1,37,Brown,182);
    label(Areas[save.area],198,y-2,37,White,182);
    hitbox(World,168,y,315,96);
    const int n=(save.steps[save.area]+(arrived&&(activity!=Order||part==2)?1:0));
    const int filled=n%5==0 && arrived?5:n%5;
    const float cy=small?165:y,cx=width*.5f;
    panel(T_ink,cx,cy,331,62,30);
    for(int i=0;i<5;i++){
        float x=cx+62*(i-2);
        if(i<filled){rect(T_aura,x,cy,90,85,.58f,Gold);icon(122,x,cy-2,58);}
        else{
            rect(T_dot,x,cy-1,38,38,1,0x102d3a);
            icon(122,x,cy-1,37,i==filled?.68f:.25f);
        }
    }
    float counter=width-401;
    panel(T_ink,counter,y,164,68,35);
    glow(counter-48,y-1,77);
    number(save.bonus,counter+24,y-4,39,White);
    button(Make,T_lime,-119,width-251,y,95);
    button(Journal,T_amber,-121,width-152,y,95);
    button(Rest,T_turq,T_pause,width-54,y,92);
}
void Game::prompt(){
    const Card& c=data();
    float x=width*.5f,y=small?height*.257f:height*.245f;
    float maxWidth=small?width-89:796;
    if(height<765&&!small)y=185;
    if(small)y=maxf(302,y);
    bool answered=chosen>=0 && (activity!=Order || part==2);
    float size=56,gap=maxf(117,length(c.word,size)+16);
    float textW=length(c.prefix,size)+gap+length(c.suffix,size);
    if(activity==Build)textW=length(c.end,66)+135;
    if(activity==Order)textW=length(c.phrase,size)+26;
    if(activity==Riddle)textW=length(c.clue,47);
    float w=minf(maxWidth,maxf(490,textW+172));
    float h=activity==Riddle?162:135;
    float lx=x-w*.5f,tx=x+44,tw=w-157;
    panel(T_paper,x,y,w,h,60);
    if(spoken>0)rect(T_aura,lx+64,y,155,149,1,0x3ee7cc);
    button(Listen,T_turq,T_audio,lx+69,y-4,93+(spoken>0?6*wave(clock*10):0));
    hitbox(Listen,x,y,w,h);
    if(activity==Read){
        size*=minf(1,tw/textW);
        gap*=minf(1,tw/textW);
        float a=length(c.prefix,size),b=length(c.suffix,size);
        float l=tx-(a+gap+b)*.5f;
        label(c.prefix,l+a*.5f,y-7,size,Navy);
        label(c.suffix,l+a+gap+b*.5f,y-7,size,Navy);
        if(answered)label(c.word,l+a+gap*.5f,y-7,size,Sea);
        rect(T_dot,l+a+gap*.5f,y+size*.48f,gap,6,1,0xf29728);
    }else if(activity==Riddle){
        if(!answered)lines(c.clue,tx,y-6,43,Navy,tw);
        else label(c.word,tx,y-7,62,Sea,tw);
    }else if(activity==Build && answered){
        label(c.word,tx,y-7,66,Sea,tw);
    }else if(activity==Build){
        float sc=minf(1,tw/textW);
        float b=length(c.end,66)*sc;
        label(c.end,tx+64*sc,y-7,sc*66,Navy);
        rect(T_dot,tx-b*.5f-1,y+31*sc,119*sc,7,1,0xf29728);
        label("?",tx-b*.5f,y-8,55*sc,0xe08a24);
    }else{
        float sc=minf(1,tw/textW);
        float l=tx-.5f*(length(c.phrase,56)+16)*sc;
        const char* words[]={c.part1,c.part2,c.part3};
        for(int j=0;j<3;j++){
            float a=length(words[j],56)*sc;
            if(j<part+(chosen>=0))label(words[j],l+.5f*a,y-7,56*sc,Sea);
            else{
                label(j==0?"1":j==1?"2":"3",l+a*.5f,y-11,35*sc,j==part?0xd77916:0xb2a282);
                rect(T_dot,l+a*.5f,y+24,a+5,5,1,j==part?0xf29728:0xdcc69a);
            }
            l+=a+22*sc;
        }
    }
    if(activity!=Read || (age>5&&chosen<0)){
        const char* msg=activity==Order?"Make a sentence":activity==Build?"Finish the word":activity==Riddle?"What am I?":"Tap a word to jump";
        float ww=length(msg,29)+52;
        if(!answered){
            panel(T_ink,x,y+h*.5f+17,ww,53,26);
            label(msg,x,y+h*.5f+14,29,White);
        }
    }
}
void Game::scene(){
    scenery();header();prompt();
    if(chosen<0){
        bar(ToField,"Explore",small?129:143,height-55,218);
        button(GoHome,T_amber,-148,width-65,height-60,100);
        rewardRibbon();
    }
}
void Game::atlas(float x,float y){
    const bool two=small;
    label("World map",x,y-(two?426:301),58,Navy);
    label("Choose a place to explore",x,y-(two?365:244),32,Sea);
    for(int i=0;i<6;i++){
        float px=two?x+(i%2-.5f)*345:x+(i%3-1)*341;
        float py=two?y-208+(i/2)*247:y-86+(i/3)*242;
        if(hover==Lands+i && !save.reduced)py-=3;
        panel(save.area==i?T_mint:T_cream,px,py,325,226,36);
        rect(T_meadow+i,px,py-40,286,106);
        pal(i,px,py-41,98);
        if(save.delivered[i]==6)icon(145,px-90,py-42,52);
        if(save.fireflies[i]>=3)icon(117,px-115,py-70,51);
        if(save.flights[i]>=3)skyPal(i,px+86,py-41,77);
        else sprite(T_skykit,0,px+86,py-41,70);
        label(Areas[i],px,py+38,35,Navy,272);
        int n=(save.steps[i]>=80?16:save.steps[i]/5)+save.delivered[i]+save.opened[i]+(save.flights[i]>=3?3:save.flights[i]);
        float w=244;
        rect(T_dot,px,py+81,w+16,16,1,0xc6ae7f);
        rect(T_flat,px,py+81,w,12,1,0xc6ae7f);
        if(n){
            float fill=w*minf(n/31.f,1);
            rect(T_flat,px-(w-fill)*.5f,py+81,fill,12,1,Sea);
        }
        if(n>=31)icon(129,px+119,py-62,71);
        hitbox(Lands+i,px,py,325,226);
    }
    button(Back,T_amber,T_close,x+(two?337:507),y-(two?437:309),82);
}
void Game::journal(float x,float y){
    const float top=small?y-435:y-300;
    label("Word book",x,top,57,Navy);
    label(Areas[bookPage/2],x,top+61,34,Sea);
    button(Back,T_amber,T_close,x+(small?337:507),top-9,82);
    for(int i=0;i<10;i++){
        int j=bookPage*10+i;
        float px=small?x+(i%2-.5f)*344:x+(i%5-2)*199;
        float py=small?y-265+126*(i/2):y-88+187*(i/5);
        if(save.learned[j]){
            panel(j==readPage?T_mint:T_cream,px,py,small?324:182,small?113:173,35);
            if(small){icon(j,px-100,py-4,86);label(Cards[j].word,px+38,py-5,34,Navy,176);}
            else{icon(j,px,py-27,95);label(Cards[j].word,px,py+42,33,Navy,154);}
            hitbox(Pages+i,px,py,small?324:182,small?113:173);
        }else{
            icon(125,px,py,76,.31f);
        }
    }
    float by=y+(small?376:265);
    button(Previous,T_turq,T_arrow,x-(small?284:423),by,85,180);
    button(Next,T_turq,T_arrow,x+(small?284:423),by,85);
    if(readPage>=0){
        auto& c=Cards[readPage];char phrase[120];int i=0;
        const char* pieces[]={c.prefix,c.word,c.suffix};
        for(auto p:pieces)while(*p && i<119)phrase[i++]=*p++;
        phrase[i]=0;
        lines(phrase,x,by-30,31,Navy,small?450:692);
        bar(UseWord,"Play this word",x,by+33,295);
    }else{
        label(learned()?"Tap a word to hear it":"Explore with Pip to find words!",x,by-20,34,Navy,small?450:600);
        for(int i=0;i<12;i++)rect(T_dot,x+(i-5.5f)*19,by+22,12,12,1,i==bookPage?Sea:0xe2ca94);
    }
}
void Game::reward(float x,float y){
    int n=(save.steps[save.area]-1)%80/5;
    glow(x,y-283,148);
    label(n==15?"River complete!":"A little more light!",x,y-186,52,Navy,610);
    lines(Story[save.area*16+n],x,y-77,40,Navy,small?625:734);
    button(Listen,T_turq,T_audio,x+(small?291:381),y-212,86);
    label("Pick a spell for the next trail",x,y+35,34,Sea,630);
    for(int i=0;i<3;i++){
        int spell=((n+save.area)%4)*3+i;
        float px=x+(i-1)*(small?216:255),py=y+169;
        if(hover==Spells+i && !save.reduced)py-=4;
        panel(T_cream,px,py,small?201:229,188,41);
        icon(spell+136,px,py-28,106,1,6*wave(clock));
        label(Charms[spell],px,py+49,38,Navy,175);
        hitbox(Spells+i,px,py,small?201:229,188);
    }
}
void Game::popup(){
    float x=width*.5f,y=height*.5f;
    rect(T_flat,x,y,width,height,.62f,0x09223b);
    hitCount=0;
    bool big=screen==Map || screen==Book || screen==Pack || screen==Wardrobe || screen==Chest || screen==Nest || screen==Shop;
    float w=small?776:big?1102:screen==Gift?881:793;
    float h=big?(small?1010:717):678;
    panel(T_paper,x,y,w,h,71);
    if(screen==Nest){skyNest(x,y);return;}
    if(screen==Shop){skyShop(x,y);return;}
    if(screen==Map){atlas(x,y);return;}
    if(screen==Wardrobe){wardrobe(x,y);return;}
    if(screen==Pack){bag(x,y);return;}
    if(screen==Chest){chest(x,y);return;}
    if(screen==Book){journal(x,y);return;}
    if(screen==Gift){reward(x,y);return;}
    if(screen==Ending){
        icon(129,x,y-180,180);
        label("Six rivers of light!",x,y-35,58,Navy);
        lines("You brought the lights home. The rivers are yours to explore again.",x,y+82,37,Sea,650);
        bar(Back,"Play again",x,y+228,375);
        button(Listen,T_turq,T_audio,x+309,y-241,92);
        return;
    }
    button(Back,T_amber,T_close,x+327,y-279,86);
    if(screen==Pause){
        label("Glowtrail",x,y-252,64,Navy);
        label(Areas[save.area],x-57,y-183,32,Sea);
        icon(121,x+93,y-182,47);number(learned(),x+146,y-183,32,Sea);
        const char* names[]={"Sound","Music","Motion","Reading","Magic"};
        const char* values[]={save.quiet?"Off":"On",save.noMusic?"Off":"On",save.reduced?"Less":"Full",Modes[save.level],save.magic?Charms[save.magic-1]:"Off"};
        int acts[]={Sound,Music,Motion,Difficulty,ChangeMagic};
        for(int i=0;i<5;i++){
            float yy=y-114+i*70;
            label(names[i],x-187,yy-4,35,Navy);
            bar(acts[i],values[i],x+113,yy,336,T_cream);
        }
        bar(Instructions,"How to play",x-158,y+243,294);
        bar(Back,"Resume",x+160,y+243,282,T_mint);
    }else{
        label("Pip's adventure",x,y-251,53,Navy);
        int icons[]={15,119,120,122};
        const char* help[]={"Tap to walk. Find lost things, then bring them to your friend.",
            "Catch 3 fireflies to light a place. Tap your sky friend to find one.",
            "Tap an egg to fly. Catch the pieces of a word to hatch a sky friend.",
            "Hearts dress up Pip. Stars bring gifts home. Lights unlock market treats."};
        for(int i=0;i<4;i++){
            float yy=y-128+i*102;
            if(i==3)glow(x-276,yy,88);
            else icon(icons[i],x-276,yy,73);
            lines(help[i],x+46,yy,30,Navy,520);
        }
        label("Take a break whenever you like.",x,y+267,30,Sea);
    }
}
void Game::frame(float delta,float pixelW,float pixelH,float mx,float my){
    if(pixelW<=0 || pixelH<=0)return;
    hover=hit(mx,my);
    update(minf(.08f,maxf(0,delta)));
    count=hitCount=0;
    small=pixelW/pixelH<.95f;
    scale=minf(pixelW/(small?840.f:1440.f),pixelH/(small?1150.f:774.f));
    width=pixelW/scale;height=pixelH/scale;
    if(screen==Flight){flightScene();return;}
    if(screen==Studio){studio();return;}
    if(screen==Garden){garden();return;}
    if(base==Explore)field();
    else if(base==Cottage)house();
    else scene();
    if(screen!=base)popup();
}
}

namespace Trail
{
static constexpr const char* Verbs[]={"jumps over","carries","chases","hides behind","spins around","bounces on","shrinks","juggles"};
static_assert(sizeof(Durations)/sizeof(float)==QuestVoice-Actor);
bool Game::available(int id,bool isActor) const{
    if(id<0 || id>121)return false;
    if(id==120 || id==121)return true;
    if(isActor && (id==92 || id==98))return false; // Plurals cannot take a singular verb.
    return save.learned[id] || id==26 || id==100 || id==109 || id==40 || id==15;
}
void Game::change(int which,int direction){
    if(which==1){
        verb=(verb+direction+8)%8;
        read(Verb+verb);
    }else{
        int& id=which?object:actor;
        do{id=(id+direction+122)%122;}while(!available(id,!which) || actor==object);
        read((which?Object:Actor)+id);
    }
    lastPart=which;lineTime=-1;
    sfx(Tap);
}
void Game::perform(){
    lineTime=0;lastPart=-1;
    recite(0);
}
void Game::recite(float dt){
    if(lineTime<0)return;
    lineTime+=dt;
    const float a=Durations[actor]+.07f,b=a+Durations[Verb-Actor+verb]+.07f;
    const float c=b+Durations[Object-Actor+object]+.07f;
    int p=lineTime<a?0:lineTime<b?1:lineTime<c?2:3;
    if(p!=lastPart){
        if(p<3)read(p==0?Actor+actor:p==1?Verb+verb:Object+object);
        if(p==1)sfx(Hop);
        if(p==3)sfx(Twinkle);
        lastPart=p;
    }
    if(lineTime>c+2.3f){lineTime=-1;lastPart=-1;}
}
void Game::puppet(int id,float x,float y,float size,float turn,bool jumping){
    rect(T_aura,x,y,size*1.36f,size*1.4f,.36f,0xfff2b2);
    if(id<120)icon(id,x,y,size,1,turn);
    else if(id==120){
        if(jumping)rect(T_jump,x,y,size*1.4f,size*.7f,1,0xffffff,turn);
        else rect(T_pip,x,y,size,size,1,0xffffff,turn);
    }else glow(x,y,size);
}
static void noun(char* buf,int id,bool cap){
    const char* s=id==120?"Pip":id==121?"Glow":Cards[id].word;
    if(id<120){*buf++=cap?'T':'t'; *buf++='h';*buf++='e';*buf++=' ';}
    while(*s)*buf++=*s++;
    if(!cap)*buf++='.';
    *buf=0;
}
void Game::studio(){
    float x=width*.5f,ground=height*(small?.50f:.674f),y=ground-(small?61:79);
    float range=minf(width*.205f,310);
    landscape();magic();
    rect(T_bank,x,ground+28,range*3.25f+105,279);
    rect(T_sign,x,78,400,141);label("Story maker",x,76,48,White,306);
    button(Back,T_amber,T_close,width-71,74,106);
    button(Mix,T_lime,-119,71,74,106);
    float start=Durations[actor]+.07f;
    float t=save.reduced?0:clamp((lineTime-start)/2.65f);
    float a=smooth(t),b=4*a*(1-a);
    float bob=2*wave(clock*2),sz=small?150:196;
    float ax=x-range,ay=y+bob,bx=x+range,by=y-bob;
    float bs=sz*.94f,angle=0,tilt=0;
    bool leap=false,front=true;
    switch(verb){
        case 0:
            bx=x+range*.3f;
            ax=mix(ax,x+range*1.45f,a);ay-=sz*1.15f*b;leap=b>.13f;angle=leap?-24+48*a:0;
            break;
        case 1:
            ax+=range*a;
            bx=mix(bx,ax,a);by-=sz*(.89f*a+.33f*b);
            tilt=18*wave(a*7);
            break;
        case 2:
            ax=x-range+range*(2.1f*a+.25f*wave(a*11));
            bx=x+range*(.3f+1.4f*a+.25f*wave(a*11+1));
            ay-=44*wave(t*21)*wave(t*21);
            by-=50*wave(t*21+2)*wave(t*21+2);leap=b>.15f;
            break;
        case 3:
            bx=x+range*.43f;bs=sz*1.35f;front=true;
            ax=mix(ax,bx,a)-sz*.42f*smooth((a-.92f)*13);
            ay-=sz*.35f*b;
            break;
        case 4:
            bx=x;ax=x-range*wave(t*12.56637f+1.57f);
            ay-=sz*.6f*wave(t*12.56637f);front=ay<by;
            angle=t*720;
            break;
        case 5:{
            float f=fract(t*3);
            bx=x+range*.36f;by+=34;bs=sz*.78f;
            ax=mix(ax,bx,smooth(t*5));
            ay-=sz*(.58f*smooth(t*5)+.72f*(4*f*(1-f)));leap=f>.1f&&t<1;
            break;
        }
        case 6:
            bs*=1-.76f*a;
            tilt=25*wave(t*27)*b;angle=-11*b;
            if(b>0)for(int i=0;i<14;i++)rect(T_spark,mix(ax,bx,fract(t*3+i*.21f)),by+wave(i*39.f+t*9)*63,27,41,b,0xffed55);
            break;
        case 7:
            ax=mix(ax,x,smooth(t*4));
            if(t>0)for(int j=0;j<3;j++){
                float f=fract(t*2.35f+j/3.f),rise=4*f*(1-f);
                puppet(object,ax+sz*(f*2-1),ay-sz*rise*1.16f,sz*.5f,t*610);
            }
            if(t>0)bs=0;
            break;
    }
    if(bs>0 && !front)puppet(object,bx,by,bs,tilt);
    puppet(actor,ax,ay,sz,angle,leap);
    if(bs>0 && front)puppet(object,bx,by,bs,tilt);
    if(save.reduced && lastPart>0)for(int i=0;i<6;i++)rect(T_spark,bx+wave(i*3.8f)*130,by-110+i*36,32,42,1,Gold);
    // Each phrase tile cycles independently. The current phrase lights up in sync with speech.
    char subject[36],target[36];noun(subject,actor,true);noun(target,object,false);
    const char* pieces[]={subject,Verbs[verb],target};
    float tileY=small?height*.61f:height-101;
    if(small)tileY=minf(tileY,height-435);
    float helpY=small?tileY-89:181;
    if(lineTime<0 || small || lineTime<start){
        panel(T_ink,x,helpY,548,61,30);
        label("Tap the words to change the story",x,helpY-4,30,White,495);
    }
    for(int i=0;i<3;i++){
        float xx=small?x:x-81+(i-1)*389;
        float yy=small?tileY+116*i:tileY;
        float w=small?652:373;
        panel(i==lastPart?T_mint:T_paper,xx,yy,w,106,46);
        label(pieces[i],xx,yy-6,43,Navy,w-110);
        for(int j=0;j<2;j++){
            float cx=xx+(j?1:-1)*(w/2-35);
            button(Change+i*2+j,T_turq,T_arrow,cx,yy-3,54,j?0:180);
        }
        hitbox(Change+i*2+1,xx,yy,w-121,104);
    }
    float px=small?x:x+600,py=small?tileY+357:tileY;
    button(Perform,T_lime,T_play,px,py,131);
}
}

#include "Adventure.inl"
#include "Sky.inl"
