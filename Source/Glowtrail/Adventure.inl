// Free exploration and the cottage share their state with the river and story maker.
namespace Trail
{
static constexpr float LandW=2340, LandH=1316;
static constexpr const char* Names[]={"Poppy","Hazel","Sunny","Maple","Pebble","Ember"};
static constexpr int Pets[]={0,2,4,3,5,6};
static constexpr int Styles[]={-1,143,127,152,2,106};
static constexpr int StyleCost[]={0,1,3,7,14,24};
static constexpr int Costs[]={1,2,4,6,9,12,16,20};
static constexpr const char* Presents[]={"Cozy bed","Sun rug","Story shelf","Soft chair","Teddy","Tea table","Flowers","Telescope"};
static constexpr Point Treasures[]={{787,832},{1654,842},{382,436},{451,1030},{1938,362},{1952,1052}};
static float bound(float x,float lo,float hi){return minf(hi,maxf(x,lo));}
static float squared(Point a,Point b){
    float dx=b.x-a.x,dy=b.y-a.y;
    return dx*dx+dy*dy;
}
static float rootOf(float v){
    if(v<=0)return 0;
    float x=1;
    while(x*x<v)x*=2;
    for(int i=0;i<4;++i)x=.5f*(x+v/x);
    return x;
}
int Game::quest() const {return save.area*6+save.delivered[save.area];}
bool Game::hasItem(int i) const{return i>=0 && i<6 && (save.picked[save.area] & (1<<i));}
void Game::location(){
    save.posX=int(pip.x+.5f); save.posY=int(pip.y+.5f);persist();
}
void Game::travel(int area,int entry){
    save.area=area;
    pip=entry==0?Point{2080,644}:entry==1?Point{258,644}:entry==2?Point{1145,1030}:Point{1120,644};
    facing=entry==0?-1:1;follower={};
    runTime=focus=flash=thanks=0;transition=1;trailTarget=-1;notice=0;
    begin();show(Explore);
}
void Game::earn(int word,int hearts,int stars){
    int before=save.stars;
    save.hearts+=hearts;save.stars+=stars;
    pickedUp=word;save.lastWord=word+1;
    if(word>=0 && screen==Explore)save.learned[word]|=hearts==2?64:16;
    lastGift=-1;flash=2.7f;
    for(int i=0;i<8;i++)if(Costs[i]>before && Costs[i]<=save.stars)lastGift=i;
    if(lastGift>=0)flash=3.6f;
    persist();
}
Point Game::point(int a) const{
    if(a>=Find && a<Find+6){
        // Different places hide the six keepsakes in different orders.
        int idx=a-Find;
        if(idx)idx=1+(idx-1+save.area*2)%5;
        return Treasures[idx];
    }
    switch(a){
        case Launch:return {966,471};
        case Firefly:return firefly();
        case Resident:return {1410,705};
        case Door:return {709,602};
        case Treasure:return {1624,507};
        case Bridge:return {1158,301};
        case Well:return {253,862};
        case Market:return {2128,814};
        case Hike:return {95,632};
        case Hike+1:return {2245,632};
        case Hike+2:return {1150,1172};
        default:return pip;
    }
}
void Game::describe(){
    const int n=save.delivered[save.area];
    thanks=0;
    if(n==6){
        if(save.opened[save.area]<6){trailTarget=Treasure;focus=9;read(ExploreVoice+3);}
        else{focus=8;trailTarget=Hike+1;read(ExploreVoice+7);}
        return;
    }
    bool held=hasItem(n);
    read(QuestVoice+quest()*3+(held?1:0));
    focus=11;trailTarget=held?Resident:Find+n;
}
// Compute a short path around the solid bases of buildings and trees.
// The few static rectangles make a corner visibility graph small enough for touch.
struct Footprint {float left,top,right,bottom;};
static constexpr Footprint Solid[]={
    {566,424,842,549},{449,426,542,512},{1764,411,1875,489},{1327,270,1416,348},
    {1560,411,1691,470},{1073,197,1220,238},{176,764,322,822},{2040,694,2214,778}
};
static bool blocked(Point p){
    for(auto box:Solid)if(p.x>box.left && p.x<box.right && p.y>box.top && p.y<box.bottom)return true;
    return false;
}
static bool clearLine(Point a,Point b){
    for(auto box:Solid){
        float lo=0,hi=1;
        auto axis=[&](float v,float u,float lower,float upper){
            if(u==v)return lower<v && v<upper;
            float from=(lower-v)/(u-v),to=(upper-v)/(u-v);
            lo=maxf(lo,minf(from,to));hi=minf(hi,maxf(from,to));
            return lo<hi;
        };
        if(axis(a.x,b.x,box.left,box.right)&&axis(a.y,b.y,box.top,box.bottom))return false;
    }
    return true;
}
void Game::route(){
    for(auto box:Solid)if(goal.x>box.left && goal.x<box.right && goal.y>box.top && goal.y<box.bottom)
        goal.y=box.bottom+6;
    via=goal;
    if(clearLine(pip,goal))return;
    constexpr int n=2+4*sizeof(Solid)/sizeof(Footprint);
    Point vertices[n]={pip,goal};int countPoints=2;
    for(auto b:Solid){
        vertices[countPoints++]={b.left-6,b.top-6};vertices[countPoints++]={b.right+6,b.top-6};
        vertices[countPoints++]={b.left-6,b.bottom+6};vertices[countPoints++]={b.right+6,b.bottom+6};
    }
    float costs[n]{};bool used[n]{};int prev[n]{};
    for(int i=1;i<n;i++)costs[i]=1e8f;
    for(int k=0;k<n;k++){
        int u=-1;
        for(int j=0;j<n;j++)if(!used[j] && (u<0 || costs[j]<costs[u]))u=j;
        if(u==1 || u<0)break;
        used[u]=true;
        for(int j=1;j<n;j++){
            if(used[j] || !clearLine(vertices[u],vertices[j]))continue;
            float cost=costs[u]+rootOf(squared(vertices[u],vertices[j]));
            if(cost<costs[j]){costs[j]=cost;prev[j]=u;}
        }
    }
    int step=1;
    while(prev[step]!=0)step=prev[step];
    via=vertices[step];
}
void Game::pointer(float x,float y){
    int a=hit(x,y);
    if(screen==Flight && !a){
        if(!airPhase && width>0 && height>0){
            airGoal={bound(x/(width*scale),.076f,.925f),bound(y/(height*scale),small?.245f:.213f,.84f)};
            aimAt(-2);
        }
        return;
    }
    if(a || screen!=Explore){input(a);return;}
    goal={bound(x/scale/zoom+camera.x,85,2255),bound(y/scale/maxf(zoom,height/LandH)+camera.y,141,1180)};
    walkTo=Step;route();
}
void Game::steer(int dx,int dy){
    walkX=float(dx);walkY=float(dy);
}
void Game::walk(int action){
    goal=point(action);
    if(action==Resident)goal.x-=129;
    if(action==Treasure)goal.y+=75;
    walkTo=action;route();
}
void Game::arrive(int action){
    if(action>=Hike && action<=Hike+2){
        int off=action==Hike?5:action==Hike+1?1:3;
        travel((save.area+off)%6,action-Hike);return;
    }
    if(action>=Find && action<Find+6){
        int i=action-Find;
        if(hasItem(i))return;
        save.picked[save.area]|=1<<i;
        int word=Errands[save.area*6+i].word;
        save.posX=int(pip.x);save.posY=int(pip.y);
        earn(word);read(4*word);sfx(Twinkle);
        if(i==save.delivered[save.area]){focus=10;trailTarget=Resident;thanks=0;}
        return;
    }
    if(action==Resident){
        int& n=save.delivered[save.area];
        if(n>=6 || !hasItem(n)){describe();return;}
        int k=quest();n++;
        if(save.companion==0 && n==1)save.companion=save.area+1;
        earn(Errands[k].word,2,1);
        thanks=3.3f;focus=0;
        read(QuestVoice+3*k+2);sfx(Fanfare);return;
    }
    if(action==Treasure){show(Chest);return;}
    if(action==Door){
        if(save.area==0){notice=0;show(Cottage);}
        else if(save.area%2)show(Shop);
        else{show(Studio);perform();}
        return;
    }
    if(action==Well){show(Studio);perform();}
    if(action==Market){show(Shop);}
    if(action==Bridge){begin();show(River);}
}
void Game::interact(){
    float best=211*211;
    int target=None;
    const int targets[]={Resident,Door,Treasure,Bridge,Well,Market,Launch,Firefly,Hike,Hike+1,Hike+2};
    for(int a:targets){
        float d=squared(pip,point(a));
        if(d<best){target=a;best=d;}
    }
    if(target==Launch)openFlight();else if(target)walk(target);else describe();
}
void Game::hike(float dt){
    if(!save.reduced)clock+=dt;
    runTime+=dt;focus=maxf(0,focus-dt);transition=maxf(0,transition-2.8f*dt);
    thanks=maxf(0,thanks-dt);
    bool keys=walkX || walkY;
    bool was=moving;
    restDash=maxf(0,restDash-dt);
    dash=maxf(0,dash-dt);
    const float speed=(dash>0?976.f:430.f)*dt;
    if(walkTo==Firefly){goal=firefly();if(clearLine(pip,goal))via=goal;}
    int arrival=0;
    if(keys){
        walkTo=None;
        float stride=speed*(walkX&&walkY?.7071f:1.f);
        float nx=bound(pip.x+walkX*stride,85,2255);
        float ny=bound(pip.y+walkY*stride,141,1180);
        if(!blocked({nx,pip.y}))pip.x=nx;
        if(!blocked({pip.x,ny}))pip.y=ny;
        if(walkX)facing=walkX<0?-1:1;
        if(pip.y>=534 && pip.y<=735){
            if(pip.x<=88 && walkX<0)arrival=Hike;
            if(pip.x>=2252 && walkX>0)arrival=Hike+1;
        }
        if(pip.x>1040 && pip.x<1280 && pip.y>=1173 && walkY>0)arrival=Hike+2;
        if(pip.x>1040 && pip.x<1280 && pip.y<=145 && walkY<0)arrival=Bridge;
    }else if(walkTo){
        float d=rootOf(squared(via,pip));
        if(d<=speed || d<1){
            pip=via;
            if(squared(pip,goal)<1){arrival=walkTo;walkTo=None;}
            else route();
        }
        else{
            if(via.x-pip.x>1)facing=1;
            if(via.x-pip.x<-1)facing=-1;
            pip.x=mix(pip.x,via.x,speed/d);pip.y=mix(pip.y,via.y,speed/d);
        }
    }
    moving=keys || walkTo;
    if(save.companion){
        // Let the walking buddy follow the path through turns. Preserve a short gap when Pip stops.
        Point followGoal={pip.x,pip.y+38};
        float distance=rootOf(squared(followGoal,follower));
        if(!follower.x || distance>555 || save.reduced){
            follower={pip.x-facing*109,pip.y+38};
            buddyHeading=facing;
        }else if(distance>105){
            float step=minf(1,dt*9)*(distance-104)/distance;
            if(followGoal.x>follower.x+14)buddyHeading=1;
            if(followGoal.x<follower.x-14)buddyHeading=-1;
            follower.x=mix(follower.x,followGoal.x,step);
            follower.y=mix(follower.y,followGoal.y,step);
        }
    }
    if(was || moving || arrival){
        saveDelay+=dt;
        if(!moving || saveDelay>.75f){location();saveDelay=0;}
        if(squared(pip,firefly())<73*73){
            ++save.fireflies[save.area];takeLight();
            // A short hunt leads the player along a chain of lights. It can be left at any time.
            focus=save.fireflies[save.area]%3?10.f:0.f;trailTarget=Firefly;
            if(!focus){lightFlash=3.5f;sfx(Fanfare);}
            if(walkTo==Firefly){walkTo=None;moving=false;location();}
        }
        for(int j=0;j<6;j++)if(!hasItem(j) && squared(pip,point(Find+j))<63*63)arrive(Find+j);
    }
    if(arrival && arrival!=Step)arrive(arrival);
}
void Game::prepareLock(){
    lockMiss=lockStep=0;notice=0;
    int n=save.opened[save.area];
    if(n==6)return;
    auto& puzzle=Locks[save.area*6+n];
    int off=(n+save.area)%2+1;
    for(int i=0;i<3;i++){
        lockWords[i]=puzzle.word[i];lockOrder[i]=(i+off)%3;
    }
    if(lockWords[2]==-1){
        int decoy=save.area*20+(n+5)*2;
        while(decoy==lockWords[0] || decoy==lockWords[1])++decoy;
        lockWords[2]=decoy;
    }
    if((save.area+n)%3==1){int tmp=lockOrder[0];lockOrder[0]=lockOrder[1];lockOrder[1]=tmp;}
    read(LockVoice+save.area*6+n);
}
void Game::stone(int slot){
    int& n=save.opened[save.area];
    if(notice || n>=6 || slot<0 || slot>=3)return;
    int i=lockOrder[slot];
    if(i<lockStep)return;
    const Lock& puzzle=Locks[save.area*6+n];
    if(i!=lockStep){
        ++lockMiss;read(4*lockWords[i]);sfx(Plop);return;
    }
    read(4*lockWords[i]);sfx(Chime);lockMiss=0;
    if(++lockStep<(puzzle.word[2]<0?2:3))return;
    for(int j=0;j<lockStep;j++)save.learned[lockWords[j]]|=32;
    ++n;notice=1;focus=0;
    earn(lockWords[lockStep-1],1,2);sfx(Fanfare);
}
bool Game::adventureInput(int a){
    if(a==None)return true;
    if(screen==Garden){
        if(a==Back || a==GoHome){show(Cottage);return true;}
        if(a==Next || a==Previous){bedPage=(bedPage+(a==Next?1:5))%6;flower=-1;sfx(Page);}
        if(a>=Bloom && a<Bloom+20){
            int word=bedPage*20+a-Bloom;
            if(save.learned[word]){
                flower=word;read(word*4);sfx(Bubble);
            }
        }
        if(a==Listen && flower>=0)read(flower*4+1);
        if(a==Hang && flower>=0){
            for(int& value:save.learned)value&=~128;
            save.learned[flower]|=128;persist();show(Cottage);sfx(Twinkle);
        }
        return true;
    }
    if(screen==Chest){
        if(a==Back || a==ReturnLoot){show(Explore);return true;}
        if(a==OpenChest){prepareLock();return true;}
        if(a==Listen && save.opened[save.area]<6 && !notice)read(LockVoice+save.area*6+save.opened[save.area]);
        if(a>=Stone && a<Stone+3)stone(a-Stone);
        return true;
    }
    if(screen==Wardrobe){
        if(a==Back){notice=0;show(base);return true;}
        if(a>=PickPet && a<PickPet+7){
            int k=a-PickPet;
            if(!k || save.delivered[k-1]){save.companion=k;sfx(Twinkle);persist();notice=0;}
            else{notice=k;sfx(Tap);}
        }
        if(a>=PickHat && a<PickHat+6){
            int k=a-PickHat;
            if(save.hearts>=StyleCost[k]){save.hat=k;sfx(Chime);persist();notice=0;}
            else{notice=10+k;sfx(Tap);}
        }
        return true;
    }
    if(screen==Pack){
        if(a==Back)show(Explore);
        if(a>=PackItem && a<PackItem+6){
            int ix=a-PackItem;
            read(4*Errands[save.area*6+ix].word);
            if(!hasItem(ix)){
                show(Explore);focus=12;trailTarget=Find+ix;read(4*Errands[save.area*6+ix].word);
            }
        }
        if(a==Guide){show(Explore);describe();}
        return true;
    }
    if(screen==Cottage){
        if(a==Back||a==ToField){show(Explore);return true;}
        if(a==Grow){
            flower=save.lastWord-1;
            for(int i=0;i<120;i++)if(save.learned[i]&128)flower=i;
            if(flower<0)for(int i=0;i<120;i++)if(save.learned[i]){flower=i;break;}
            bedPage=flower<0?save.area:flower/20;
            notice=0;show(Garden);return true;
        }
        if(a==Outfit){notice=0;show(Wardrobe);return true;}
        if(a==Arrange){selected=-1;notice=!notice;if(notice && save.stars)read(ExploreVoice+5);else sfx(Tap);return true;}
        if(a>=Slot && a<Slot+8){
            int ix=a-Slot,id=save.layout[ix];
            if(selected>=0){
                save.layout[ix]=save.layout[selected];save.layout[selected]=id;
                selected=-1;notice=0;sfx(Chime);persist();
            }else if(save.stars>=Costs[id]){
                selected=ix;notice=1;read(ExploreVoice+8+id);sfx(Tap);
            }
            return true;
        }
        if(a==Rest){show(Pause);return true;}
        return true;
    }
    if(screen==River && chosen<0 && (a==ToField || a==GoHome)){
        notice=0;show(a==ToField?Explore:Cottage);return true;
    }
    if(screen!=Explore)return false;
    if(a==Rest)show(Pause);
    if(a==World)show(Map);
    if(a==OpenBag)show(Pack);
    if(a==GoHome){notice=0;show(Cottage);}
    if(a==Outfit){notice=0;show(Wardrobe);}
    if(a==Make){show(Studio);perform();}
    if(a==Journal){bookPage=save.lastWord?(save.lastWord-1)/10:save.area*2;show(Book);}
    if(a==ToRiver){begin();show(River);}
    if(a==Listen || a==Guide){describe();}
    if(a>=Hike && a<=Find+5)walk(a);
    return true;
}
void Game::sprite(int sheet,int slot,float x,float y,float size,float angle,float alpha,bool flip){
    rect(sheet,x,y,size,size,alpha,0xffffff,angle,.5f*((slot%2)+(flip?1:0)),.5f*(slot/2),flip?-.5f:.5f,.5f);
}
void Game::pal(int id,float x,float y,float size,bool flip){
    int k=Pets[id];
    sprite(k<4?T_friends:T_fauna,k%4,x,y,size,0,1,flip);
}
void Game::fox(float x,float feet,float size,int direction,bool running){
    bool left=direction<0;
    rect(T_dot,x,feet,size*.79f,size*.145f,.31f,0x37251b);
    float phase=wave(clock*15);
    float h=feet-((running&&!save.reduced)?phase*phase*size*.074f:0);
    if(running && phase>0 && !save.reduced){
        rect(T_jump,x,h-size*.31f,size*1.32f,size*.66f,1,0xffffff,-4*direction,left?1:0,0,left?-1:1,1);
    }else{
        size*=1+wave(clock*3)*.009f;
        rect(T_pip,x,h-size*.43f,size,size,1,0xffffff,0,left?1:0,0,left?-1:1,1);
    }
    if(save.hat){
        float lift=running&&phase>0&&!save.reduced?.645f:.797f;
        float xoff=running&&phase>0&&!save.reduced?.425f:.239f;
        icon(Styles[save.hat],x+size*xoff*direction,h-size*lift,size*(save.hat==1?.23f:.32f),1,-10*direction);
    }
}
void Game::counter(float x,float y,int pic,int amount,int action){
    panel(T_ink,x,y,137,62,31);
    icon(pic,x-40,y-2,61);number(amount,x+22,y-5,35,White);
    hitbox(action,x,y,136,68);
}
void Game::marker(const char* name,float x,float y,float maxWidth){
    float w=minf(maxWidth,length(name,27)+40);
    panel(T_ink,x,y,w,45,21);
    label(name,x,y-3,27,White,w-25);
}
void Game::rewardRibbon(){
    if(flash<=0 || screen!=base)return;
    float x=width*.5f,y=base==Explore?(small?272:154):height-61;
    float w=lastGift>=0?426:360;
    if(base==River && small)y-=103;
    if(!save.reduced)y-=20*(1-smooth(flash*2));
    panel(T_paper,x,y,w,88,41);
    if(lastGift>=0){
        sprite(lastGift<4?T_goods:T_wares,lastGift%4,x-160,y-6,76);
        label(Presents[lastGift],x-36,y-6,33,Navy,166);
    }else{
        if(pickedUp>=0)icon(pickedUp,x-135,y-5,59);
        label(pickedUp>=0?Cards[pickedUp].word:"Found!",x-41,y-6,31,Sea,119);
    }
    icon(145,x+w/2-106,y-5,45);icon(122,x+w/2-58,y-5,50,1,wave(clock*3)*12);
    hitbox(GoHome,x,y,w,88);
}
void Game::field(){
    const int area=save.area,done=save.delivered[area];
    zoom=maxf(.98f,width/LandW);
    if(!small)zoom=maxf(zoom,height/LandH);
    // The portrait camera fits the whole vertical path and pans across the field.
    float sy=small?maxf(zoom,height/LandH):zoom;
    camera.x=bound(pip.x-width/(2*zoom),0,maxf(0,LandW-width/zoom));
    camera.y=bound(pip.y-height*.575f/sy,0,maxf(0,LandH-height/sy));
    auto X=[&](float wx){return (wx-camera.x)*zoom;};
    auto Y=[&](float wy){return (wy-camera.y)*sy;};
    rect(T_meadow+area,X(LandW/2),Y(LandH/2),LandW*zoom+1,LandH*sy+1);
    float px=X(pip.x),py=Y(pip.y);
    auto plant=[&](int i,float wx,float wy,float size){
        float xx=X(wx),yy=Y(wy);
        if(xx<-size || xx>width+size || yy<-size || yy>height+size)return;
        if(i==0 && area>=4)i=2;
        if(area==2 && !i)i=3;
        rect(T_dot,xx,yy-size*.064f,size*.69f,size*.129f,.19f,0x302a20);
        float fade=squared({xx,yy-size*.36f},{px,py-55})<size*size*.22f?.37f:1;
        sprite(T_plants,i,xx,yy-size*.4f,size,0,fade);
    };
    plant(0,499,500,384);plant(3,537,570,172);plant(1,909,536,152);
    plant(0,1819,476,423);plant(2,1775,543,199);plant(3,1461,425,156);
    plant(0,1372,339,290);plant(1,1497,291,158);plant(2,979,344,150);
    plant(1,317,315,170);plant(3,2041,417,151);plant(0,2122,518,270);
    plant(0,159,1097,346);plant(3,554,1124,181);plant(0,721,1249,303);
    plant(2,625,928,186);plant(3,951,1061,162);plant(1,1494,1005,169);
    plant(0,1779,1200,300);plant(3,1896,1143,160);plant(2,2160,1081,184);
    plant(1,417,827,149);plant(3,2041,930,150);
    for(int i=0;i<36;i++){
        float a=.5f+.45f*wave(i+clock*2);
        float xx=width*fract(.617f*i+.012f*clock),yy=height*fract(.321f*i+.016f*clock);
        rect(T_aura,xx,yy,34,34,a*.6f,0xffef69);
        rect(i%3?T_dot:T_spark,xx,yy,i%3?6:15,i%3?6:19,a,0xfffed1);
    }
    if(save.magic)magic();
    if(save.fireflies[area]>=3){
        // A lantern walk stays in each clearing that Pip has lit.
        for(int j=0;j<9;j++){
            float lx=X(509+163*j),ly=Y(243+27*wave(j*1.57f));
            rect(T_flat,lx,ly-63,3,108,1,0x9d5a23);
            rect(T_aura,lx,ly,158,158,.94f,0xffb62c);
            icon(117,lx,ly,78,1,7*wave(j*3+clock));
        }
    }
    // Landmarks have a visible footprint, an approach point and a generous touch area.
    auto landmark=[&](int id,int spr,float size,const char* title){
        Point p=point(id);
        float xx=X(p.x),yy=Y(p.y),s=size*zoom;
        if(xx<-s || xx>width+s || yy<0 || yy>height+s)return;
        rect(T_dot,xx,yy-17,s*.87f,s*.29f,.27f,0x332316);
        float cy=yy-s*.45f;
        if(hover==id)rect(T_aura,xx,cy,s*1.48f,s*1.48f,.9f,0xffffa1);
        if(spr<0)rect(T_cottage,xx,cy,s,s);
        else sprite(T_places,spr,xx,cy,s);
        if(title)marker(title,xx,yy+1);
        hitbox(id,xx,cy,s,s+43);
    };
    landmark(Door,area==0?-1:area%2?2:3,area==0?339:285,area==0?"Pip's home":area%2?"Market":"Story well");
    if(save.fireflies[area]>=3){
        for(int j=0;j<7;j++){
            float xx=X(589+40*j),yy=Y(488)+17*wave(j*.524f);
            rect(T_aura,xx,yy,92,99,.92f,0xffb129);
            icon(122,xx,yy,34);
        }
    }
    landmark(Well,3,225,"Story well");
    landmark(Market,2,230,"Market");
    if(Y(point(Bridge).y)>153)landmark(Bridge,1,205,"River");
    landmark(Treasure,0,197,nullptr);
    {
        Point perch=point(Launch);
        float xx=X(perch.x),yy=Y(perch.y);
        rect(T_aura,xx,yy-60,209,204,.89f,0xffde4a);
        if(save.flights[area]<3)sprite(T_skykit,0,xx,yy-54+5*wave(clock*2),151);
        else rect(T_glider,xx,yy-60+4*wave(clock*2),172,115);
        marker("Fly",xx,yy+22);
        hitbox(Launch,xx,yy-36,160,173);
    }
    {
        Point pos=firefly();
        float xx=X(pos.x),yy=Y(pos.y)-33;
        rect(T_dot,xx,yy+35,59,14,.25f,0x273516);
        glow(xx,yy,88);
        for(int i=0;i<4;i++)rect(T_spark,xx+49*wave(clock*3+i*1.57f),yy+39*wave(clock*3+(i+1)*1.57f),15,23,.98f,White);
        if(hover==Firefly || (!save.lights && runTime>4))marker("Catch",xx,yy+52);
        hitbox(Firefly,xx,yy,109,115);
    }
    Point c=point(Treasure);
    for(int j=0;j<5;j++){
        float p=fract(clock*.54f+j*.209f);
        float xx=X(c.x)+89*wave(j*8.f+2),yy=Y(c.y)-p*169;
        rect(T_spark,xx,yy,25,40,wave(3.14f*p),0xfff098);
    }
    if(save.opened[area]==6)icon(129,X(c.x)+70,Y(c.y)-132,70);
    // The three outgoing paths link the six clearings. Travel is always reversible.
    for(int i=0;i<3;i++){
        Point p=point(Hike+i);
        float xx=X(p.x),yy=Y(p.y);
        if(xx<-32 || xx>width+32 || yy<-25 || yy>height+42)continue;
        xx=bound(xx,107,width-107);yy=bound(yy,180,height-198);
        int to=(area+(i==0?5:i==1?1:3))%6;
        rect(T_sign,xx,yy,218,89);
        label(Areas[to],xx,yy-3,29,White,161);
        button(Hike+i,T_turq,T_arrow,xx,yy-72,70,i==0?180.f:i==1?0.f:90.f);
        hitbox(Hike+i,xx,yy,206,89);
    }
    for(int i=0;i<6;i++){
        if(hasItem(i))continue;
        int word=Errands[6*area+i].word;
        auto p=point(Find+i);
        float xx=X(p.x),yy=Y(p.y);
        if(xx<-80 || xx>width+80 || yy<-75 || yy>height+94)continue;
        float bob=wave(clock*2.2f+i)*6;
        rect(T_dot,xx,yy+4,70,16,.26f,0x203a19);
        rect(T_aura,xx,yy-45,160,154,.91f,0xffef73);
        icon(word,xx,yy-44+bob,hover==Find+i?102:91,1,6*wave(clock*2+i));
        rect(T_spark,xx+40,yy-71+bob,24,34,1,White);
        if(hover==Find+i || save.level==0 || squared(pip,p)<169*169 || (focus>0 && trailTarget==Find+i))
            marker(Cards[word].word,xx,yy+25);
        hitbox(Find+i,xx,yy-34,128,142);
    }
    if(focus>0 && trailTarget>=0){
        const Point p=point(trailTarget);
        float xx=X(p.x),yy=Y(p.y);
        for(int i=1;i<=12;i++){
            float t=fract(i/12.f+clock*.22f);
            float dx=mix(px,xx,t),dy=mix(py,yy,t);
            rect(T_aura,dx,dy,65,65,.87f,0xffbe0b);
            rect(T_spark,dx,dy,18,26,.94f,White);
        }
        float destX=bound(xx,63,width-63),destY=bound(yy-135,small?259:149,height-154);
        if(trailTarget==Firefly)destY=bound(yy-33,small?259:149,height-172);
        glow(destX,destY,89);
        hitbox(trailTarget,destX,destY,109,110);
    }
    if(walkTo){
        float tx=X(goal.x),ty=Y(goal.y);
        rect(T_dot,tx,ty,62,31,.76f,White);
        icon(125,tx,ty,39);
    }
    Point r=point(Resident);
    float rx=X(r.x),ry=Y(r.y);
    rect(T_dot,rx,ry,133,31,.28f,0x3b2b15);
    pal(area,rx,ry-76,174+wave(clock*2)*3,area==4);
    if(done){
        // Friends keep a visible reminder of the things the player brought them.
        float bx=rx+97,by=ry-25,sz=67;
        if(!area){bx=rx-32;by=ry-128;sz=81;}
        else if(area==4){bx=rx;by=ry-70;sz=83;}
        icon(Errands[area*6].word,bx,by,sz,1,!area?-17:0);
    }
    if(done<6 || thanks>0){
        float ey=ry-197+wave(clock*3)*4;
        rect(T_amber,rx,ey,66,66);
        if(thanks>0)icon(145,rx,ey-3,56);
        else if(hasItem(done))icon(Errands[quest()].word,rx,ey-3,45);
        else label("!",rx,ey-8,46,White);
    }
    marker(Names[area],rx,ry+20);
    hitbox(Resident,rx,ry-88,179,260);
    if(save.companion && (save.companion-1!=area || squared(pip,r)>410*410)){
        float petX=X(follower.x),petY=Y(follower.y);
        rect(T_dot,petX,petY,78,14,.23f,0x40251d);
        pal(save.companion-1,petX,petY-41+(moving?8:3)*wave(clock*(moving?14:4)),98,buddyHeading>0);
    }
    if(moving)trailFx(px,py-52,facing,dash>0?1:save.theme?.56f:0);
    if(save.skyPet){
        float fx=px-facing*142,fy=py-85;
        if(focus>0 && trailTarget==Firefly){
            Point fire=firefly();
            float dx=X(fire.x)-px,dy=Y(fire.y)-py;
            float distance=maxf(1,rootOf(dx*dx+dy*dy));
            fx=px+dx*minf(.58f,180/distance);
            fy=py+dy*minf(.58f,180/distance)-81;
        }
        // Keep the pet from covering destination badges, quest objects and the Fly sign.
        auto openSpot=[&](float xx,float yy){
            if(xx<50 || xx>width-50 || yy<(small?252:137) || yy>height-179)return false;
            for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)
                if(hit((xx+a*46)*scale,(yy+b*46)*scale))return false;
            return true;
        };
        if(!openSpot(fx,fy)){
            Point spots[]={{px+facing*145,py-90},{px-22,py-206},{px-facing*169,py+37}};
            for(auto candidate:spots){
                if(openSpot(candidate.x,candidate.y)){fx=candidate.x;fy=candidate.y;break;}
            }
        }
        if(openSpot(fx,fy)){
            skyPal(save.skyPet-1,fx,fy,101,fx<px);
            if(hover==SeekLight)marker("Find a light",fx,fy+58);
            hitbox(SeekLight,fx,fy,94,95);
        }
    }
    fox(px,py,156,facing,moving);

    if(!save.stars && !moving && runTime>3 && runTime<14 && !focus && !save.area){
        float xx=bound(px,146,width-146),yy=bound(py+68,226,height-177);
        panel(T_ink,xx,yy,250,65,32);
        icon(125,xx-86,yy-1,51);
        label("Tap to walk",xx+20,yy-5,30,White);
    }
    if(transition>0 && !save.reduced)rect(T_flat,width/2,height/2,width,height,transition*.55f,White);
    badge(width*.5f,65);
    // A friend's request doubles as a spoken clue. No pop-up blocks exploration.
    bool all=done==6;
    const char* line=thanks>0 && done?Errands[quest()-1].thanks:
        all?(save.opened[area]==6?"Let's explore a new place!":"Can you open the treasure chest?"):
        hasItem(done)?Errands[quest()].bring:Errands[quest()].clue;
    float w=small?width-48:minf(788,maxf(580,length(line,34)+233));
    float x=width*.5f,y=height-79;
    panel(T_paper,x,y,w,119,52);
    pal(area,x-w*.5f+66,y-8,100);
    lines(line,x+7,y-6,34,Navy,w-222);
    hitbox(Guide,x,y,w,125);
    button(Guide,T_turq,T_audio,x+w/2-62,y-4,87);
    if(!small){
        panel(T_teal,137,y,206,79,38);
        icon(46,80,y-6,50);label("River",164,y-7,36,White);
        hitbox(ToRiver,137,y,206,79);
        button(Make,T_lime,-119,width-73,y,108);
    }
    if(!small){
        button(Dash,restDash>0?T_turq:T_amber,-125,width-202,y,98);
        if(hover==Dash)marker("Dash",width-202,y-74);
    }else button(Dash,restDash>0?T_turq:T_amber,-125,width-67,height-204,93);
    if(lightFlash>0 && flash<=0){
        float ly=small?272:164;
        int n=save.fireflies[area]%3;
        panel(T_paper,x,ly,494,91,42);
        for(int i=0;i<3;i++){
            float xx=x-190+64*i;
            if(i<(n?n:3))glow(xx,ly,57);
            else rect(T_dot,xx,ly,35,35,.35f,0x9c631f);
        }
        label(n?"Firefly market":"Lanterns lit!",x+87,ly-6,33,Sea,256);
        hitbox(ShopDoor,x,ly,494,91);
    }
    rewardRibbon();
}
void Game::badge(float mid,float y){
    rect(T_sign,163,y,311,110);
    icon(120,70,y,65,1,-8);label(Areas[save.area],193,y-3,36,White,180);
    hitbox(World,163,y,308,107);
    float row=small?y+99:y;
    counter(small?96:mid-143,row,145,save.hearts,Outfit);
    counter(small?246:mid+6,row,122,save.stars,GoHome);
    button(GoHome,T_lime,-148,width-365,y,96);
    button(OpenBag,T_amber,-149,width-262,y,94);
    button(Journal,T_turq,-121,width-159,y,94);
    button(Rest,T_turq,T_pause,width-56,y,94);
    if(small){
        bar(ToRiver,"River",width-229,row,185);
        button(Make,T_lime,-119,width-68,row,88);
    }
}
void Game::house(){
    float x=width/2,y=height/2;
    float w=width,h=height;
    rect(small?T_nook:T_home,x,y,w,h);
    auto roomX=[&](float u){return x+(u-.5f)*w;};
    auto roomY=[&](float v){return y+(v-.5f)*h;};
    float u[]={.207f,.5f,.325f,.785f,.451f,.653f,.562f,.711f};
    float v[]={.667f,.767f,.473f,.684f,.446f,.622f,.455f,.455f};
    float sizes[]={.187f,.236f,.161f,.138f,.088f,.133f,.103f,.123f};
    const float unit=minf(w,h*1.83f);
    if(small){
        const float ux[]={.178f,.51f,.342f,.835f,.608f,.771f,.136f,.84f};
        const float vy[]={.644f,.702f,.463f,.69f,.455f,.568f,.492f,.472f};
        for(int i=0;i<8;i++){
            u[i]=ux[i];v[i]=vy[i];
            if(i!=4 && i!=6)sizes[i]*=1.28f;
        }
    }
    float top=small?161:62;
    rect(T_sign,small?x:181,small?68:top,339,128);
    label("Pip's home",small?x:181,small?66:top-2,43,White,266);
    counter(small?96:440,top,145,save.hearts,Outfit);
    counter(small?246:592,top,122,save.stars,Arrange);
    bar(Outfit,"Dress up",width-327,top,233,T_teal);
    bar(Grow,"Garden",small?x:width-574,small?top+94:top,205,T_mint);
    bar(ToField,"Outside",width-110,top,196,T_mint);
    hitbox(ToField,roomX(.105f),roomY(.355f),w*.13f,h*.35f);
    // Stars stay on the window garland even after every piece of furniture is in place.
    const int hanging=save.theme?10:(save.stars>27?10:(save.stars+2)/3);
    for(int j=0;j<hanging;j++){
        float xx=roomX(.323f+.039f*j),yy=roomY((small?.244f:.218f)+.045f*wave(.346f*j));
        rect(T_flat,xx,yy-h*.031f,2,h*.065f,1,Gold);
        rect(T_aura,xx,yy,unit*.064f,unit*.064f,.8f,0xffbe44);
        constexpr int hangingIcons[]={122,143,144,142,137,146,145};
        icon(hangingIcons[save.theme],xx,yy,unit*(save.theme?.046f:.036f),1,wave(clock+j)*12);
    }
    int next=0;
    while(next<8 && Costs[next]<=save.stars)next++;
    float petX=roomX(small?.297f:.361f),petY=roomY(small?.746f:.807f);
    // Draw soft furnishings first, then the two rows of solid objects.
    int orderSlots[]={2,4,6,7,0,1,5,3};
    for(int pass=0;pass<2;pass++)for(int i:orderSlots){
        int id=save.layout[i];
        if((id==1)!=(pass==0))continue;
        float xx=roomX(u[i]),yy=roomY(v[i]),size=sizes[id]*unit;
        if(id==1 && i!=1)size*=.65f;
        if(i!=0 && i!=1 && id==0)size*=.75f;
        if(save.stars>=Costs[id]){
            if(hover==Slot+i || i==selected)rect(T_aura,xx,yy,size*1.5f,size*1.5f,.85f,0xffda3a);
            rect(T_dot,xx,yy+size*(id==1?.2f:.33f),size*.83f,size*.18f,.33f,0x602915);
            sprite(id<4?T_goods:T_wares,id%4,xx,yy,size);
            if(!notice)hitbox(Slot+i,xx,yy,size*.86f,maxf(86,size*.76f));
        }
    }
    if(save.companion){
        rect(T_dot,petX,petY,unit*.078f,unit*.024f,.28f,0x381915);
        pal(save.companion-1,petX,petY-unit*.047f,unit*.112f,true);
    }
    fox(x,roomY(small?.706f:.786f),unit*(small?.21f:.144f),1,false);
    hitbox(Outfit,x,roomY(small?.668f:.728f),unit*.15f,unit*.149f);
    if(save.skyPet)skyPal(save.skyPet-1,roomX(.602f),roomY(small?.608f:.636f),unit*.096f,true);
    if(!notice){
        float trayY=small?height-67:height-66;
        float trayX=small?x-281:129;
        panel(T_ink,trayX,trayY,small?242:221,92,41);
        if(save.skyPet)skyPal(save.skyPet-1,trayX-63,trayY-4,75);
        else sprite(T_skykit,0,trayX-65,trayY-3,78);
        label("Nest",trayX+37,trayY-6,34,White);
        hitbox(OpenNest,trayX,trayY,small?242:221,92);
        float marketX=small?x+281:width-74;
        button(ShopDoor,T_turq,-126,marketX,trayY,92);
        if(hover==ShopDoor)marker("Market",marketX,trayY-75);
    }
    if(save.lastWord>0 || learned()){
        int art=save.lastWord-1;
        if(art<0)for(int i=0;i<120;i++)if(save.learned[i]){art=i;break;}
        for(int i=0;i<120;i++)if(save.learned[i]&128)art=i;
        float xx=roomX(.886f),yy=roomY(small?.25f:.207f);
        rect(T_aura,xx,yy,unit*.124f,unit*.12f,.78f,Gold);
        panel(T_cream,xx,yy,unit*.092f,unit*.085f,23);
        icon(art,xx,yy-3,unit*.063f);
        hitbox(Grow,xx,yy,unit*.112f,unit*.104f);
    }
    if(notice){
        for(int i=0;i<8;i++){
            float xx=roomX(u[i]),yy=roomY(v[i]);
            if(selected>=0 || save.stars>=Costs[save.layout[i]]){
                int ico=selected==i?T_tick:T_arrow;
                if(selected>=0)button(Slot+i,selected==i?T_lime:T_turq,ico,xx,yy,75,selected==i?0:90);
                else marker(Presents[save.layout[i]],xx,yy,small?unit*.173f:195);
                hitbox(Slot+i,xx,yy,unit*.11f,unit*.105f);
            }
        }
    }
    float by=small?height-178:height-66;
    float cx=small?x:x-74,barW=small?width-61:704;
    panel(T_paper,cx,by,barW,93,44);
    if(notice && !next)label("Find your first treasure outside!",cx,by-6,31,Navy);
    else if(notice)label(selected>=0?"Tap a spot to move it here.":"Pick a gift to move.",cx,by-6,34,Navy,barW-48);
    else if(next<8){
        sprite(next<4?T_goods:T_wares,next%4,cx-284,by-7,85);
        label("Next gift",cx-152,by-6,32,Brown);
        label(Presents[next],cx+23,by-6,35,Sea,197);
        number(save.stars,cx+162,by-5,33,Navy);
        label("/",cx+191,by-5,33,Navy);
        number(Costs[next],cx+221,by-5,33,Navy);
        icon(122,cx+280,by-3,61);
    }else label("Your cottage is full of treasures!",cx,by-6,34,Navy);
    bar(Arrange,notice?"Done":"Decorate",small?x:x+415,small?by+111:by,242);
}
void Game::wardrobe(float x,float y){
    float top=y-(small?417:293);
    label("Pip's closet",x,top,53,Navy);
    button(Back,T_amber,T_close,x+(small?335:499),top,82);
    float yy=y-(small?196:116);
    fox(x,yy,183,1,false);
    if(save.companion)pal(save.companion-1,x-153,yy-55,126,true);
    icon(145,x+169,yy-99,54);number(save.hearts,x+229,yy-100,36,Navy);
    label("Hats",x,yy+49,36,Sea);
    float r=yy+126,dx=small?110:143;
    for(int i=0;i<6;i++){
        float xx=x+(i-2.5f)*dx;
        panel(save.hat==i?T_mint:T_cream,xx,r,dx-8,105,34);
        if(!i)label("None",xx,r-6,26,Navy);
        else{
            icon(Styles[i],xx,r-8,76,save.hearts<StyleCost[i]?.36f:1);
            if(save.hearts<StyleCost[i]){
                icon(145,xx-16,r+14,37);number(StyleCost[i],xx+18,r+14,27,Navy);
            }
        }
        hitbox(PickHat+i,xx,r,dx-8,105);
    }
    float friendsY=r+(small?237:174);
    label("Walking buddies",x,friendsY-86,35,Sea);
    dx=small?98:133;
    for(int i=0;i<7;i++){
        float xx=x+(i-3)*dx;
        panel(save.companion==i?T_mint:T_cream,xx,friendsY,dx-6,106,31);
        if(!i)label("Solo",xx,friendsY-6,28,Navy);
        else{
            pal(i-1,xx,friendsY-7,85);
            if(!save.delivered[i-1])icon(123,xx+22,friendsY+17,44);
        }
        hitbox(PickPet+i,xx,friendsY,dx-6,106);
    }
    float note=y+(small?404:288);
    if(notice>0 && notice<7){
        label("Help a friend in",x-100,note,29,Navy);
        label(Areas[notice-1],x+122,note,29,Sea);
    }else label(notice>=10?"Find more words to earn hearts.":"Tap a hat or a buddy to take along.",x,note,29,Navy,647);
}
void Game::bag(float x,float y){
    float top=y-(small?426:291);
    label("Pip's pack",x,top,54,Navy);
    button(Back,T_amber,T_close,x+(small?338:498),top,84);
    label(Areas[save.area],x,top+67,38,Sea);
    for(int i=0;i<6;i++){
        int id=Errands[6*save.area+i].word;
        bool own=hasItem(i);
        float px=x+(i%3-1)*(small?215:263),py=y-94+(i/3)*(small?218:184);
        panel(own?T_mint:T_cream,px,py,small?200:240,small?195:170,36);
        icon(id,px,py-24,109,own?1:.34f);
        label(Cards[id].word,px,py+47,35,Navy,177);
        if(i<save.delivered[save.area])icon(145,px+67,py-49,49);
        else if(!own)icon(155,px+66,py-47,47);
        hitbox(PackItem+i,px,py,small?200:240,small?195:170);
    }
    label("Tap a missing item for a trail of lights.",x,y+(small?268:218),30,Sea,649);
    bar(Guide,"Help my friend",x,y+(small?375:285),373);
}
void Game::chest(float x,float y){
    int n=save.opened[save.area],index=save.area*6+n;
    float top=y-(small?424:290);
    button(Back,T_amber,T_close,x+(small?332:500),top,84);
    if(notice || n==6){
        label("Treasure found!",x,top+32,58,Navy,631);
        sprite(T_places,0,x,y-68,272);
        for(int j=0;j<9;j++){
            float xx=x+215*wave(j*4.5f),yy=y-85+wave(j*4.5f+1.57f)*124;
            rect(T_spark,xx,yy,32,51,.86f,0xffbb14);
        }
        if(notice){
            label("+2",x-124,y+117,48,Navy);icon(122,x-50,y+118,75);
            label("+1",x+54,y+117,48,Navy);icon(145,x+126,y+118,75);
        }else label("All six locks are open!",x,y+119,41,Sea,650);
        if(n<6)bar(OpenChest,"Next lock",x+160,y+235,285,T_mint);
        bar(ReturnLoot,"Explore",x-(n<6?160:0),y+235,285);
        return;
    }
    label("Treasure chest",x,top+4,53,Navy,525);
    sprite(T_places,0,x,top+104,134);
    for(int j=0;j<6;j++)icon(n>j?122:123,x+((j<3?-3:1)+j%3)*64+(j<3?-50:50),top+107,49,n>j?1:.56f);
    button(Listen,T_turq,T_audio,x-(small?287:429),y-44,93);
    lines(Locks[index].clue,x+39,y-50,42,Navy,small?522:738);
    float ty=y+(small?143:106);
    for(int i=0;i<3;i++){
        int k=lockOrder[i],word=lockWords[k];
        float px=x+(i-1)*(small?220:292),w=small?207:273;
        bool used=k<lockStep;
        if(lockMiss>=2 && k==lockStep)rect(T_aura,px,ty,w*1.57f,234,1,Gold);
        panel(used?T_mint:lockMiss>=2&&k==lockStep?T_teal:T_cream,px,ty,w,130,46);
        if(used || lockMiss>0 || save.level==0)icon(word,px,ty-31,54);
        label(Cards[word].word,px,ty+(used||lockMiss>0||save.level==0?20:-6),44,lockMiss>=2&&k==lockStep?White:Navy,w-25);
        if(!used)hitbox(Stone+i,px,ty,w,130);
    }
    label("Tap the words in story order.",x,y+(small?309:247),34,Sea,663);
}
}
namespace Trail
{
void Game::garden(){
    const float x=width*.5f,y=height*.5f;
    rect(T_garden,x,y,width,height);
    rect(T_sign,small?x:189,69,350,130);
    label("Word garden",small?x:189,66,42,White,277);
    const float top=small?181:73;
    panel(T_ink,x,top,326,71,34);
    label(Areas[bedPage],x,top-5,34,White,233);
    button(Previous,T_turq,T_arrow,x-167,top,76,180);
    button(Next,T_turq,T_arrow,x+167,top,76);
    button(Back,T_amber,T_close,width-72,65,95);
    const int columns=small?4:5,rows=20/columns;
    float dx=(width-(small?68:284))/columns;
    float dy=(height-(small?436:262))/rows;
    float s=minf(minf(dx*.91f,dy*1.05f),167);
    int tally=0;
    for(int i=0;i<20;i++){
        int id=20*bedPage+i;
        int seen=save.learned[id]&383;
        int visits=0;while(seen){visits+=seen&1;seen>>=1;}
        if(visits)++tally;
        float xx=x+(i%columns-.5f*(columns-1))*dx;
        float yy=(small?247:131)+dy*(i/columns+.5f);
        float bob=wave(clock*1.9f+i*1.9f)*2;
        rect(T_dot,xx,yy+.395f*s,.57f*s,.138f*s,.29f,0x472912);
        if(id==flower)rect(T_aura,xx,yy,s*1.74f,s*1.7f,1,0xffe844);
        sprite(T_buds,visits>=3?3:visits,xx,yy+bob,s);
        if(visits){
            icon(id,xx,yy-.138f*s+bob,.356f*s);
            if(hover==Bloom+i || id==flower)marker(Cards[id].word,xx,yy+.39f*s,dx-5);
            hitbox(Bloom+i,xx,yy,dx-8,dy);
        }
    }
    counter(small?103:width-222,65,143,tally,None);
    float by=height-(small?128:71);
    if(flower>=0){
        panel(T_paper,x-(small?0:127),by,small?622:563,96,42);
        label(Cards[flower].word,x-(small?0:127),by-6,45,Navy,325);
        button(Listen,T_turq,T_audio,x-(small?250:350),by,79);
        icon(flower,x+(small?223:85),by-2,67);
        bar(Hang,"Hang at home",small?x:x+310,small?by+83:by,296,T_mint);
    }else{
        panel(T_paper,x,by,small?760:872,110,44);
        lines(tally?"Tap a flower to hear its word.":"Find words with Pip to grow flowers here.",x,by-6,36,Navy,small?660:800);
    }
}
}
