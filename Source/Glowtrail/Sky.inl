// Sky routes, rescued companions and the firefly market.
namespace Trail {
static constexpr const char* SkyNames[]={"Pipkin","Petal","Splash","Mango","Flurry","Nova"};
static constexpr const char* TrailNames[]={"Gold","Blossom","Bubbles","Leaves","Snow","Music","Hearts"};
static constexpr int TrailPrices[]={0,1,3,6,10,15,21};
static constexpr int TrailIcons[]={122,143,144,142,137,146,145};
static constexpr unsigned TrailColors[]={0xffdc29,0xff6eb7,0x52ecff,0x78e847,0xdcfaff,0xb794ff,0xff5277};
static constexpr unsigned Ribbon[]={0xff667b,0xffab2a,0xffef5a,0x6ded8a,0x4bc6ff,0xad8cff};
int Game::skyCount() const{
    int total=0;
    for(int n:save.flights)if(n>=3)++total;
    return total;
}
void Game::skyPal(int id,float x,float y,float size,bool left){
    float b=save.reduced?0:wave(clock*3.4f+id);
    rect(T_skyfriends,x,y+b*.038f*size,size,size,1,0xffffff,b*4,
         float(id%3+(left?1:0))/3,(id/3)*.5f,left?-1.f/3:1.f/3,.5f);
}
void Game::trailFx(float x,float y,int direction,float progress){
    if(save.reduced || progress<=0)return;
    const bool rainbow=skyCount()==6;
    for(int i=0;i<11;i++){
        float p=fract(i/11.f+clock*1.3f);
        float xx=x-direction*(38+p*178),yy=y-p*24+wave(i*7+clock*6)*23;
        unsigned color=rainbow?Ribbon[i%6]:TrailColors[save.theme];
        rect(T_aura,xx,yy,69,67,(1-p)*progress,color);
        if(i%3)rect(T_spark,xx,yy,22,32,progress*(1-p),color);
        else icon(TrailIcons[save.theme],xx,yy,43,progress*(1-p),13*wave(i+clock*4));
    }
}
Point Game::firefly() const{
    // These spots alternate between opposite sides of the paths. Move after a catch only.
    constexpr Point spots[]={{1282,490},{1942,619},{1043,991},{404,700},{1591,1090},{926,266},{2100,1029},{684,1024}};
    Point p=spots[(save.fireflies[save.area]+3*save.area)%8];
    if(!save.reduced){p.x+=34*wave(clock*1.5f);p.y+=27*wave(clock*2.27f);}
    return p;
}
void Game::takeLight(){
    ++save.lights;lightFlash=2.25f;
    sfx(Twinkle);persist();
}
void Game::startDash(){
    if(restDash>0 || (screen!=Flight && screen!=Explore))return;
    dash=.36f;restDash=.88f;
    if(screen==Explore && !walkTo && !(walkX || walkY)){
        goal={bound(pip.x+facing*290,85,2255),pip.y};
        walkTo=Step;route();
    }
    sfx(Hop);
}
void Game::openFlight(){
    show(Flight);
    flightId=save.area*20+save.flights[save.area]%20;
    airPhase=0;airAim=-1;airPick=-1;airFail=0;
    airTime=idleAir=airBurst=fanfare=guideTime=restDash=0;
    airFacing=1;wind={};glider={.135f,.525f};
    for(Point& p:trail)p=glider;
    read(Routes[flightId].word*4);
}
static int orbCount(const Route& route,int round,int level){
    return route.n+(level==2 || (level==1 && round>=3));
}
static bool sameChunk(const char* a,const char* b){
    while(*a && *a==*b){a++;b++;}
    return *a==*b;
}
static const char* lettering(const Route& route,int j){
    if(j<route.n)return route.chunk[j];
    const auto& word=Cards[route.word];
    const char* candidates[]={word.other1,word.other2,"z"};
    for(const char* fake:candidates){
        bool duplicate=false;
        for(int i=0;i<route.n;i++)if(sameChunk(fake,route.chunk[i]))duplicate=true;
        if(!duplicate)return fake;
    }
    return "v";
}
Point Game::bubble(int index) const{
    // Keep the course readable on narrow displays without changing the word order.
    const Route& route=Routes[flightId];
    int n=orbCount(route,save.flights[save.area],save.level);
    int seq=save.flights[save.area];
    unsigned seed=hash32(unsigned(seq+save.area*293+5));
    int slot=seq?int((index*((seed&1)?n-1:1)+seed%unsigned(n))%n):index;
    constexpr Point wide[]={{.32f,.35f},{.54f,.68f},{.795f,.39f},{.54f,.29f},{.815f,.715f}};
    constexpr Point tall[]={{.28f,.34f},{.73f,.54f},{.32f,.75f},{.74f,.33f},{.75f,.75f}};
    Point p=small?tall[slot]:wide[slot];
    if(!small && n==2 && slot==1)p.x=.72f;
    if(seq && (seed&2))p.y=(small?1.08f:1.03f)-p.y;
    if(!save.reduced){
        p.x+=wave(clock*1.4f+index*2)*.012f;
        p.y+=wave(clock*1.8f+index*3)*.018f;
    }
    return p;
}
void Game::aimAt(int index){
    if(airPhase)return;
    airAim=index;
    if(index>=0)airGoal=bubble(index);
}
void Game::popBubble(int index){
    auto& current=save.pieces[save.area];
    const auto& route=Routes[flightId];
    airAim=-1;wind={};airPick=index;airBurst=.54f;
    sparkPos=bubble(index);
    if(index!=current){
        ++airFail;guideTime=5;
        if(airFail==1)read(route.word*4);
        else read(SkyVoice+2);
        sfx(Plop);return;
    }
    idleAir=guideTime=0;airFail=0;
    if(++current<route.n){sfx(Chime);persist();return;}
    // Commit once, before the celebration. Leaving or reloading cannot duplicate a reward.
    current=0;
    int& total=save.flights[save.area];
    ++total;
    if(total==3)save.skyPet=save.area+1;
    save.learned[route.word]|=256;
    ++save.lights;
    earn(route.word,1,1);
    read(route.word*4+1);sfx(Twinkle);
    airPhase=1;fanfare=0;dash=0;
}
void Game::skyTick(float dt){
    if(!save.reduced)clock+=dt;
    airTime+=dt;
    dash=maxf(0,dash-dt);restDash=maxf(0,restDash-dt);
    guideTime=maxf(0,guideTime-dt);airBurst=maxf(0,airBurst-dt);
    if(airPhase){
        float last=fanfare;fanfare+=dt;
        int total=save.flights[save.area];
        if(airPhase==1 && fanfare>=maxf(2.2f,Completion[Routes[flightId].word*2]+.28f)){
            if(total==3 || total==20){
                airPhase=2;fanfare=0;read(SkyVoice+(total==3?3:14));sfx(Fanfare);
            }else openFlight();
        }else if(airPhase==2 && total==3 && last<2.15f && fanfare>=2.15f)
            read(SkyVoice+(skyCount()==6?10:4+save.area));
        return;
    }
    const Route& route=Routes[flightId];
    int next=save.pieces[save.area];
    idleAir+=dt;
    if(airTime>=1.65f && airTime-dt<1.65f && !next && !save.flights[save.area] && airAim==-1 && !(walkX || walkY))
        read(SkyVoice);
    if(idleAir>=8 && idleAir-dt<8){guideTime=10;read(route.word*4);}
    // Steering is integrated in equal short steps. Pointer destinations track drifting bubbles.
    int slices=int(dt*110)+1;
    float step=dt/slices;
    for(int i=0;i<slices;i++){
        bool manual=walkX||walkY;
        if(manual)airAim=-1;
        if(airAim>=0)airGoal=bubble(airAim);
        Point wanted{};
        float speed=(small?775.f:945.f)*(dash>0?1.52f:1);
        if(manual){
            float pace=speed*(walkX && walkY?.707107f:1);
            wanted={walkX*pace,walkY*pace};
        }else if(airAim!=-1){
            float dx=width*(airGoal.x-glider.x),dy=height*(airGoal.y-glider.y);
            float dist=rootOf(dx*dx+dy*dy);
            float v=minf(9,speed/maxf(1,dist));
            wanted={dx*v,dy*v};
            if(dist<8 && airAim==-2)airAim=-1;
        }
        wind.x=mix(wind.x,wanted.x,step*14);
        wind.y=mix(wind.y,wanted.y,step*14);
        if(wind.x>41 || wind.x<-41)airFacing=wind.x>0?1:-1;
        glider.x=bound(glider.x+wind.x*step/width,.076f,.925f);
        glider.y=bound(glider.y+wind.y*step/height,small?.245f:.213f,.84f);
        if(airBurst>0 && airFail && airAim==-1)continue;
        // An explicit pointer choice never bumps a different piece along its path.
        for(int j=next;j<orbCount(route,save.flights[save.area],save.level);j++){
            if(airAim>=0 && airAim!=j)continue;
            Point p=bubble(j);
            float dx=(p.x-glider.x)*width,dy=(p.y-glider.y)*height;
            if(dx*dx+dy*dy>69*69)continue;
            if(j!=next && airAim<0 && airPick==j && airFail)continue;
            popBubble(j);
            return;
        }
    }
    if(!save.reduced){
        Point lead=glider;
        for(Point& p:trail){
            p.x=mix(p.x,lead.x,minf(1,dt*12));p.y=mix(p.y,lead.y,minf(1,dt*12));
            lead=p;
        }
    }
}
bool Game::skyInput(int a){
    if(a==Dash){startDash();return true;}
    if(screen==Flight){
        if(a==Back || a==Land){flash=0;show(base);return true;}
        if(a==GoHome){notice=0;flash=0;show(Cottage);return true;}
        if(a==NextFlight && airPhase==2){openFlight();return true;}
        if(a==OpenNest && airPhase==2){show(Nest);return true;}
        if(airPhase)return true;
        if(a==FlyHint || a==Listen){
            read(Routes[flightId].word*4);guideTime=7;
        }
        if(a>=Orb && a<Orb+5)aimAt(a-Orb);
        return true;
    }
    if(screen==Nest){
        if(a==Back){show(base);return true;}
        if(a>=PickBird && a<=PickBird+6){
            int id=a-PickBird;
            if(!id || save.flights[id-1]>=3){
                save.skyPet=id;persist();sfx(Chime);
                if(id)read(SkyVoice+3+id);
            }else{travel(id-1);openFlight();}
        }
        if(a==Launch)openFlight();
        return true;
    }
    if(screen==Shop){
        if(a==Back){show(base);return true;}
        if(a>=PickTheme && a<PickTheme+7){
            int ix=a-PickTheme;
            if(save.lights>=TrailPrices[ix]){save.theme=ix;persist();sfx(Chime);}
            else read(SkyVoice+12);
        }
        return true;
    }
    if(screen!=Explore && screen!=Cottage)return false;
    if(a==OpenNest || a==ShopDoor || a==Launch){
        notice=0;flash=0;
        if(a==Launch)openFlight();else show(a==ShopDoor?Shop:Nest);
        return true;
    }
    if(a==SeekLight && screen==Explore){
        focus=12;trailTarget=Firefly;read(SkyVoice+12);return true;
    }
    if(a==Firefly && screen==Explore){walk(Firefly);return true;}
    return false;
}
void Game::flightScene(){
    const int area=save.area,round=save.flights[area];
    const Route& route=Routes[flightId];
    const int next=airPhase?route.n:save.pieces[area];
    const float x=width*.5f,y=height*.5f;
    float px=glider.x*width,py=glider.y*height;
    float drift=save.reduced?0:(glider.x-.5f);
    float backgroundW=maxf(width*1.045f,height*1.2f);
    rect(T_sky,x-drift*38,y,backgroundW,height+2);
    constexpr unsigned shades[]={0,0xfb74b3,0x047ec2,0xff9b26,0x72a6f5,0x372267};
    if(area)rect(T_flat,x,y,width,height,area==5?.56f:.14f,shades[area]);
    float hillside=small?height*.19f:height*.33f;
    sprite(T_skykit,1,width*.91f-drift*80,height*.77f+wave(clock)*7,hillside);
    sprite(T_skykit,1,width*.19f-drift*50,height*.79f+wave(clock+3)*7,hillside*.54f,0,.85f,true);
    for(int i=0;i<12;i++){
        float t=fract(i*.227f+clock*(i%2?.024f:.016f));
        float size=(small?255:318)*(1+.4f*wave(i*4.75f));
        float cy=height*(.14f+.823f*fract(i*.276f+.26f));
        sprite(T_skykit,2,mix(width+size,-size,t)-drift*86,cy,size,0,.29f+.16f*(i%3),i%2);
    }
    for(int i=0;i<37;i++){
        float p=fract(.652f*i-.054f*clock);
        rect(T_spark,width*p,height*fract(i*.229f+.08f)+wave(i+clock*2)*9,10,20,
             .62f+.31f*wave(clock*3+i),i%2?White:0xffeb87);
    }
    const bool help=guideTime>0 || idleAir>=9 || save.level==0;
    if(!airPhase && (help || airAim>=0)){
        Point p=bubble(airAim<0?next:airAim);
        for(int i=0;i<12;i++){
            float a=fract(i/12.f+clock*.44f);
            float tx=mix(px,width*p.x,a), ty=mix(py,height*p.y,a);
            rect(T_aura,tx,ty,54,54,.83f,0xffb32c);
            rect(T_spark,tx,ty,17,20,.93f,White);
        }
    }
    if(!save.reduced){
        for(int i=14;i>=1;i--){
            float d=1-i/16.f;
            Point p=trail[i];
            float tx=p.x*width,ty=p.y*height+13;
            unsigned hue=skyCount()==6?Ribbon[i%6]:TrailColors[save.theme];
            rect(T_aura,tx,ty,d*130,d*73,.59f,hue);
            rect(T_spark,tx,ty+wave(4*i+clock*6)*22,d*19,d*26,.85f,hue);
        }
    }
    trailFx(px,py+7,airFacing,dash>0?1:.66f);
    if(save.skyPet){
        Point at=trail[4];
        skyPal(save.skyPet-1,bound(width*at.x-98*airFacing,58,width-58),
               height*at.y-75,85,airFacing<0);
    }
    const float gliderSize=small?197:243;
    const float tilt=save.reduced?0:bound(wind.y*airFacing*.019f,-20,20)+wave(clock*2)*3;
    rect(T_glider,px,py+wave(clock*3)*4,gliderSize,gliderSize*2/3,1,0xffffff,tilt,
        airFacing<0?1:0,0,float(airFacing),1);
    if(airBurst>0 && !save.reduced){
        float t=1-airBurst/.54f;
        for(int i=0;i<16;i++){
            float ang=6.28318f*i/16;
            float distance=(i%2?163:124)*smooth(t);
            rect(T_spark,width*sparkPos.x+wave(ang)*distance,height*sparkPos.y+wave(ang+1.571f)*distance+52*t*t,
                 22,36,1-t,i%2?White:0xffd541,i*37);
        }
    }
    if(airPhase==2){
        rect(T_flat,x,y,width,height,.41f,0x003558);
        const bool hatching=round==3;
        float growth=save.reduced?1:smooth((fanfare-.79f)*3);
        float w=small?749:858;
        panel(T_paper,x,y,w,690,68);
        label(hatching?(growth<.22f?"It's hatching!":SkyNames[area]):"All 20 words!",x,y-257,66,Navy);
        rect(T_aura,x,y-63,582,510,1,0xffbd2a);
        if(growth<.5f)sprite(T_skykit,0,x,y-58,319,wave(fanfare*29)*12);
        else skyPal(area,x,y-61,316*growth);
        for(int i=0;i<24;i++){
            float a=i*2.309f+clock*.67f;
            float xx=x+wave(a)*(202+53*(i%3)),yy=y-56+wave(a+1.57f)*139;
            rect(T_spark,xx,yy,23,37,1,Ribbon[i%6],i*33+clock*90);
        }
        const char* words=hatching?(skyCount()==6?"Six friends! Your rainbow trail is ready.":"Your new friend will fly with you!"):"Every word in this sky is glowing.";
        lines(words,x,y+151,41,Sea,w-90);
        bar(OpenNest,"Sky friends",x-184,y+258,315,T_teal);
        bar(NextFlight,"Fly on",x+154,y+258,307,T_mint);
        button(Land,T_amber,T_close,x+w/2-49,y-293,81);
        return;
    }
    int countOrbs=orbCount(route,round,save.level);
    for(int j=next;j<countOrbs && !airPhase;j++){
        Point p=bubble(j);
        float xx=width*p.x,yy=height*p.y;
        bool lit=j==next && help;
        bool tryAgain=airBurst>0 && airPick==j && airFail;
        float size=(small?163.f:184.f)+(hover==Orb+j || lit?13:0);
        if(tryAgain && !save.reduced)xx+=wave(airBurst*34)*13;
        rect(T_aura,xx,yy,size*1.73f,size*1.73f,lit?.98f:.43f,lit?0xffd30d:0xfffada);
        sprite(T_skykit,3,xx,yy,size);
        label(lettering(route,j),xx,yy-11,62,tryAgain?Brown:lit?Sea:Navy,size*.56f);
        if(lit)icon(122,xx+46,yy-size*.33f,58);
        hitbox(Orb+j,xx,yy,size*.84f,size*.84f);
    }

    // Picture, printed chunks, and a replay cue stay in view above the flight path.
    float hudY=small?178:82;
    const float w=small?743:710;
    panel(T_paper,x,hudY,w,136,60);
    icon(route.word,x-w*.5f+75,hudY-8,99);
    button(FlyHint,T_turq,T_audio,x+w*.5f-70,hudY-4,94);
    float letterWidth=minf((w-258)/route.n,148);
    bool blind=save.level==2 && !help && !airPhase;
    for(int j=0;j<route.n;j++){
        float xx=x+(j-(route.n-1)*.5f)*letterWidth;
        if(j<next)panel(T_mint,xx,hudY,letterWidth-6,88,25);
        if(j>=next)rect(T_flat,xx,hudY+34,letterWidth*.76f,6,1,j==next?0xf7972b:0xc9b081);
        bool hidden=(j>=next && blind) || (j==next && !help && save.level==1 && round>=3 && !airPhase);
        label(hidden?"?":route.chunk[j],xx,hudY-11,56,j<next?Navy:j==next?Sea:0x748692,letterWidth-18);
    }
    float firstY=small?57:69;
    bar(Land,"Land",small?107:115,firstY,184,T_teal);
    button(GoHome,T_lime,-148,small?width-61:264,firstY,88);
    float eggsX=small?x:width-174;
    panel(T_ink,eggsX,firstY,small?332:318,92,42);
    if(round<3){
        sprite(T_skykit,0,eggsX-102,firstY-5,95);
        for(int i=0;i<3;i++){
            float xx=eggsX-17+i*63;
            rect(T_dot,xx,firstY-3,46,46,1,0x416477);
            icon(122,xx,firstY-6,54,i<round?1:.18f);
        }
    }else{
        skyPal(area,eggsX-105,firstY-4,78);
        number(round%20?round%20:20,eggsX-17,firstY-7,38,White);
        label("/ 20",eggsX+52,firstY-7,36,Gold);
    }
    const float footer=height-66;
    if(airPhase){
        panel(T_paper,x,footer,small?794:920,105,46);
        icon(route.word,x-(small?324:386),footer-5,88);
        label(Cards[route.word].phrase,x-9,footer-7,41,Sea,small?510:601);
        icon(122,x+(small?325:390),footer-6,78,1,wave(clock*4)*15);
    }else{
        const char* clue=help?"Fly to the sparkling piece!":round<3?"Make 3 words to hatch the egg!":"Fly through the bubbles in order.";
        if(!round && next==0 && !help)clue="Tap a bubble or fly with the arrows.";
        if(round>=3 && !help && save.level>0)clue="Find the missing piece. Tap to listen.";
        float ww=small?640:773;
        panel(T_ink,x,footer,ww,79,39);
        label(clue,x,footer-6,35,White,ww-54);hitbox(FlyHint,x,footer,ww,79);
        if(!small)button(Dash,restDash>0?T_turq:T_lime,-126,width-73,footer,103);
    }
}
void Game::skyNest(float x,float y){
    label("Sky friends",x,y-(small?429:294),56,Navy);
    button(Back,T_amber,T_close,x+(small?338:508),y-(small?438:309),85);
    lines("Choose a friend or visit an egg to hatch it.",x,y-(small?355:235),32,Sea,small?691:909);
    int cols=small?2:3;
    for(int i=0;i<6;i++){
        float xx=x+(i%cols-(cols-1)*.5f)*335,yy=y+(small?-206:-91)+(i/cols)*(small?226:212);
        bool ready=save.flights[i]>=3;
        panel(i==save.skyPet-1?T_mint:T_cream,xx,yy,315,197,38);
        if(ready){
            skyPal(i,xx,yy-39,99);
            if(save.flights[i]>=20)icon(129,xx-95,yy-41,64);
            if(save.skyPet==i+1)icon(145,xx+91,yy-42,51);
            label(SkyNames[i],xx,yy+26,32,Navy);
        }else{
            sprite(T_skykit,0,xx,yy-46,103);
            for(int k=0;k<3;k++)icon(122,xx+(k-1)*44,yy+16,39,save.flights[i]>k?1:.29f);
        }
        label(Areas[i],xx,yy+64,25,Sea);
        hitbox(PickBird+1+i,xx,yy,315,197);
    }
    float yy=y+(small?386:267);
    bar(PickBird,"Rest at home",x-157,yy,297,T_teal);
    bar(Launch,"Fly with Pip",x+158,yy,294,T_mint);
}
void Game::skyShop(float x,float y){
    label("Firefly market",x,y-(small?429:294),55,Navy);
    button(Back,T_amber,T_close,x+(small?338:508),y-(small?438:309),85);
    lines("Catch lights to change Pip's trail and cottage.",x,y-(small?352:235),32,Sea,small?676:922);
    int cols=small?2:3;
    for(int i=0;i<6;i++){
        float xx=x+(i%cols-(cols-1)*.5f)*328,yy=y+(small?-211:-91)+(i/cols)*(small?226:210);
        int k=i+1;
        bool ready=save.lights>=TrailPrices[k];
        panel(save.theme==k?T_mint:T_cream,xx,yy,307,196,38);
        rect(T_aura,xx,yy-54,204,130,.85f,TrailColors[k]);
        for(int j=-1;j<=1;j++)icon(TrailIcons[k],xx+j*65,yy-50,j?43:72,1,12*wave(clock*2+j));
        label(TrailNames[k],xx,yy+9,35,Navy,277);
        if(ready)label(save.theme==k?"On":"Use",xx,yy+52,29,Sea);
        else{
            glow(xx-49,yy+52,48);number(save.lights,xx-11,yy+50,29,Brown);
            label("/",xx+15,yy+50,28,Brown);number(TrailPrices[k],xx+44,yy+50,29,Brown);
        }
        hitbox(PickTheme+k,xx,yy,307,196);
    }
    float yy=y+(small?385:264);
    bar(PickTheme,"Gold",x-203,yy,217,T_cream);
    panel(T_ink,x+93,yy,344,78,39);
    glow(x-26,yy-4,61);number(save.lights,x+47,yy-4,37,White);
    label(save.lights==1?"light":"lights",x+153,yy-5,33,Gold);
}
}
