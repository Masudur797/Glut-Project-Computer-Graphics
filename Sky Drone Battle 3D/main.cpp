











#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cstring>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
const double PI = 3.141592653589793;
const double DEG = PI / 180.0;
struct Color {
    float r,g,b;
};
const Color GREEN  = {0.04f,0.42f,0.26f};
const Color ROOF   = {0.22f,0.57f,0.36f};
const Color RED    = {0.73f,0.09f,0.13f};
const Color SILVER = {0.72f,0.77f,0.77f};
const Color WHITE  = {0.93f,0.93f,0.87f};
const Color DARK   = {0.10f,0.14f,0.15f};
const Color GLASS  = {0.18f,0.34f,0.37f};
const Color STONE  = {0.70f,0.70f,0.65f};
const Color BRICK  = {0.66f,0.35f,0.23f};
const Color YELLOW = {1.00f,0.76f,0.17f};
const Color GRASS  = {0.39f,0.52f,0.29f};
const Color SEAT   = {0.54f,0.76f,0.25f};
const Color BLUE   = {0.29f,0.56f,0.76f};
const Color BANANA = {1.0f,.78f,.08f};
const Color PEEL   = {1.0f,.9f,.28f};
const Color VEST   = {.16f,.30f,.36f};
const Color PANTS  = {.30f,.32f,.19f};
const Color CYAN   = {.16f,.83f,1.0f};
GLUquadric *quad=0;
// ========================================
// BASIC GRAPHICS FUNCTIONS
// ========================================
double clampD(double n,double a,double b) {
    return std::max(a,std::min(n,b));
}
void paint(Color c) {
    glColor3f(c.r,c.g,c.b);
}
void box(double x,double y,double z,
         double w,double h,double d,Color c) {
    glPushMatrix();
    glTranslated(x,y,z);
    glScaled(w,h,d);
    paint(c);
    glutSolidCube(1);
    glPopMatrix();
}
void oval(double x,double y,double z,
          double rx,double ry,double rz,Color c) {
    glPushMatrix();
    glTranslated(x,y,z);
    glScaled(rx,ry,rz);
    paint(c);
    glutSolidSphere(1,16,10);
    glPopMatrix();
}
void rod(double x1,double y1,double z1,
         double x2,double y2,double z2,
         double r,Color c) {
    double dx=x2-x1;
    double dy=y2-y1;
    double dz=z2-z1;
    double len=std::sqrt(dx*dx+dy*dy+dz*dz);
    if(len<0.0001) return;
    glPushMatrix();
    glTranslated(x1,y1,z1);
    if(std::fabs(dx)+std::fabs(dy)>0.00001) {
        glRotated(
            std::acos(clampD(dz/len,-1,1))/DEG,
            -dy,dx,0
        );
    } else if(dz<0) {
        glRotated(180,1,0,0);
    }
    paint(c);
    gluCylinder(quad,r,r,len,9,1);
    glPopMatrix();
}
// ========================================
// BANANA RANGER CHARACTER
// ========================================
void character(
    double x,
    double y,
    double z,
    double heading,
    double gait,
    double swing,
    bool seated=false
) {
    glPushMatrix();
    glTranslated(x,y,z);
    glRotated(heading,0,1,0);
    const double sc=seated?.88:1.0;
    glScaled(sc,sc,sc);
    glTranslated(
        0,
        std::abs(std::sin(gait))*swing*.045,
        0
    );
    // Banana body
    oval(0,1.08,0,.31,.46,.24,BANANA);
    oval(0,1.59,.035,.30,.37,.25,BANANA);
    oval(0,1.91,.055,.20,.28,.18,BANANA);
    // Banana stem
    rod(0,2.00,.04,
        -.045,2.20,.01,.081,BANANA);
    box(-.045,2.19,.01,
        .15,.12,.14,BRICK);
    for(int side=-1;side<=1;side+=2) {
        // Banana peel
        rod(side*.13,1.99,-.05,
            side*.30,1.83,-.10,.065,PEEL);
        rod(side*.30,1.83,-.10,
            side*.34,1.62,-.14,.052,BANANA);
        // Eyes
        oval(side*.115,1.65,.254,
             .086,.105,.034,WHITE);
        oval(side*.113,1.65,.281,
             .052,.071,.025,DARK);
        oval(side*.113-.014,1.68,.302,
             .015,.019,.010,WHITE);
        // Eyebrows
        rod(side*.17,1.77,.25,
            side*.07,1.79,.26,.025,DARK);
        // Goggles
        oval(side*.135,1.89,.218,
             .121,.102,.048,DARK);
        oval(side*.135,1.89,.252,
             .087,.073,.033,BLUE);
        oval(side*.135-.027,1.92,.28,
             .024,.014,.012,CYAN);
    }
    rod(-.06,1.89,.25,
        .06,1.89,.25,.029,DARK);
    // Mouth
    oval(0,1.49,.258,.090,.043,.020,DARK);
    oval(0,1.475,.274,.040,.012,.012,RED);
    // Red scarf
    oval(0,1.36,0,.33,.12,.26,RED);
    glPushMatrix();
    glTranslated(0,1.31,.247);
    glRotated(45,0,0,1);
    box(0,0,0,.24,.24,.045,RED);
    glPopMatrix();
    // Tactical vest
    for(int side=-1;side<=1;side+=2) {
        box(side*.23,1.08,.055,
            .16,.52,.39,VEST);
        box(side*.23,1.04,.273,
            .13,.17,.07,GLASS);
        box(side*.23,1.16,.278,
            .13,.035,.04,SILVER);
    }
    // Backpack
    box(0,1.12,-.245,.49,.52,.17,VEST);
    box(0,1.14,-.35,.24,.20,.06,DARK);
    box(0,1.14,-.39,.11,.09,.035,CYAN);
    // Belt
    box(0,.77,0,.56,.12,.47,DARK);
    box(0,.77,.252,.14,.10,.055,SILVER);
    // Animated arms and legs
    for(int side=-1;side<=1;side+=2) {
        double a=std::sin(gait)*32*swing*side;
        // Legs
        glPushMatrix();
        glTranslated(side*.17,.77,0);
        glRotated(seated?-70:a,1,0,0);
        oval(0,-.15,0,.157,.24,.17,PANTS);
        box(side*.10,-.16,.015,
            .10,.18,.17,PANTS);
        glTranslated(0,-.32,0);
        glRotated(
            seated?78:std::max(0.0,-a*.55),
            1,0,0
        );
        rod(0,0,0,
            0,-.33,0,.090,BANANA);
        // Shoes
        oval(0,-.36,.07,
             .13,.10,.22,DARK);
        box(0,-.42,.065,
            .25,.06,.37,WHITE);
        box(0,-.32,.18,
            .18,.035,.10,YELLOW);
        glPopMatrix();
        // Arms
        glPushMatrix();
        glTranslated(side*.34,1.31,0);
        glRotated(
            seated?-56:-a*.72,
            1,0,0
        );
        glRotated(side*9,0,0,1);
        oval(0,-.08,0,.12,.13,.12,VEST);
        rod(0,-.12,0,
            0,-.33,0,.087,BANANA);
        glTranslated(0,-.33,0);
        glRotated(
            -12-std::max(0.0,a*.45),
            1,0,0
        );
        rod(0,0,0,
            0,-.20,0,.073,BANANA);
        // Gloves
        oval(0,-.23,0,.10,.12,.09,DARK);
        // Wrist controller
        if(side==1) {
            box(0,-.15,.07,
                .13,.12,.07,CYAN);
        }
        glPopMatrix();
    }
    glPopMatrix();
}
// ========================================
// VECTOR SYSTEM
// ========================================
struct Vec {
    double x,y,z;
    Vec operator+(Vec b) const {
        return {x+b.x,y+b.y,z+b.z};
    }
    Vec operator-(Vec b) const {
        return {x-b.x,y-b.y,z-b.z};
    }
    Vec operator*(double k) const {
        return {x*k,y*k,z*k};
    }
};
double dot(Vec a,Vec b) {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
double length(Vec a) {
    return std::sqrt(dot(a,a));
}
Vec unit(Vec a) {
    double n=length(a);
    return n>1e-8?a*(1/n):Vec{0,0,1};
}
double random01() {
    return double(std::rand())/RAND_MAX;
}
// ========================================
// GAME OBJECTS
// ========================================
// === GAME STATE ===
struct Enemy { Vec p; double angle,radius,altitude,phase,cool; int hp,type,maxHP; };
struct Pulse { Vec p,v; double life; bool friendly; int target; };
struct Spark { Vec p,v; double life; Color c; };
struct Drop { Vec p; int kind; double life; }; // 0 coin, 1 health, 2 shield, 3 rapid, 4 freeze
std::vector<Enemy> enemies;
std::vector<Pulse> pulses;
std::vector<Spark> sparks;
std::vector<Drop> drops;
enum Screen { MENU, PLAY, SHOP, DIFFICULTY, HELP, LOST, WON };
Screen screen=MENU, shopReturn=MENU;
int difficulty=0, chosenDifficulty=0, menuIndex=0, shopIndex=0;
const char* difficulties[]={"EASY","MEDIUM","HARD"};
const char* upgradeNames[]={"Engine","Armor","Energy blaster","Shield"};
int upgrades[4]={0,0,0,0};
int wave=1, score=0, kills=0, coins=0, health=100, highScore=0, locked=-1;
int width=1100,height=720,lastTime=0,weather=0;
Vec player={0,32,-48}, walker={4,16.32,0};
double yaw=0,pitch=0,clockTime=0,worldTime=0,cooldown=0,waveWait=0,damageFlash=0;
double shield=0,rapid=0,freezeTime=0,walkAnim=0,walkBlend=0,noticeTime=0;
bool keys[256]={},arrowsHeld[4]={},paused=false,gameOver=false,fp=false,landed=false;
bool autoAim=true,soundOn=true,hasRun=false,dayNight=true;
std::string notice;
GLuint cityList=0;
const char* SAVE_FILE="banana_ranger_save.dat";
const char* HIGH_FILE="banana_ranger_highscore.dat";
int maxHealth(){return 100+20*upgrades[1];}
void notify(const std::string& s){notice=s;noticeTime=3.5;}
void clearKeys(){std::memset(keys,0,sizeof keys);std::memset(arrowsHeld,0,sizeof arrowsHeld);}
void switchScreen(Screen s){screen=s;clearKeys();paused=false;}
// Generated short game tones: no extra audio asset or linker library on Windows.
#ifdef _WIN32
std::vector<unsigned char> tones[5];
void buildTone(int id,int freq,int ms){
    int n=(22050*ms/1000+1)&~1; auto &b=tones[id]; b.assign(44+n,0);
    auto put=[&](int off,unsigned v,int bytes){for(int i=0;i<bytes;++i)b[off+i]=(v>>(8*i))&255;};
    std::memcpy(&b[0],"RIFF",4);put(4,36+n,4);std::memcpy(&b[8],"WAVEfmt ",8);
    put(16,16,4);put(20,1,2);put(22,1,2);put(24,22050,4);put(28,22050,4);
    put(32,1,2);put(34,8,2);std::memcpy(&b[36],"data",4);put(40,n,4);
    for(int i=0;i<n;++i){double t=double(i)/22050; b[44+i]=(unsigned char)(128+60*(1-double(i)/n)*std::sin(2*PI*freq*t));}
}
#endif
void sound(int id){
    if(!soundOn)return;
#ifdef _WIN32
    typedef BOOL (WINAPI *PlayFn)(LPCSTR,HMODULE,DWORD);
    static HMODULE lib=LoadLibraryA("winmm.dll");
    static PlayFn play=lib?reinterpret_cast<PlayFn>(GetProcAddress(lib,"PlaySoundA")):nullptr;
    if(play){if(tones[0].empty()){buildTone(0,850,65);buildTone(1,160,160);buildTone(2,1200,120);buildTone(3,500,280);buildTone(4,230,350);}
        play(reinterpret_cast<LPCSTR>(tones[id].data()),NULL,0x0001|0x0002|0x0004);}
    else MessageBeep(MB_OK);
#else
    if(id!=0){std::fputc('\a',stderr);std::fflush(stderr);}
#endif
}
Vec forward(){return {std::sin(yaw*DEG)*std::cos(pitch*DEG),std::sin(pitch*DEG),std::cos(yaw*DEG)*std::cos(pitch*DEG)};}
Vec muzzle(){return player+Vec{0,3.6,0};}
int aliveCount(){int n=0;for(const auto&e:enemies)if(e.hp>0)++n;return n;}
bool validTarget(int i){return i>=0&&i<int(enemies.size())&&enemies[i].hp>0;}
int nearestEnemy(Vec from){int j=-1;double best=1e30;for(int i=0;i<int(enemies.size());++i)if(validTarget(i)){double d=length(enemies[i].p-from);if(d<best){best=d;j=i;}}return j;}
void cycleLock(){for(int k=1;k<=int(enemies.size());++k){int i=(locked+k)%int(enemies.size());if(validTarget(i)){locked=i;notify("Target locked");return;}}locked=-1;}
void recordHigh(){if(score>highScore){highScore=score;std::ofstream f(HIGH_FILE);f<<highScore<<'\n';}}
void readHigh(){std::ifstream f(HIGH_FILE);int n=0;if(f>>n)highScore=std::max(0,n);}
void spawnWave(){
    enemies.clear();pulses.clear();drops.clear();waveWait=0;locked=-1;cooldown=0;
    int count=std::min(5+2*(wave-1)+difficulty*2,29);
    if(wave==5||wave==10)count=wave==10?6+difficulty*2:4+difficulty*2;
    for(int i=0;i<count;++i){double a=(i+.35)*2*PI/count,r=24+random01()*35,y=28+random01()*24;
        int type=(i+wave)%3,hp=1+(difficulty>0&&type==2?difficulty:0);
        enemies.push_back({{r*std::sin(a),y,r*std::cos(a)},a,r,y,random01()*2*PI,3+random01()*5,hp,type,hp});}
    if(wave==5||wave==10){int hp=(wave==10?22:12)+difficulty*(wave==10?12:8);
        enemies.push_back({{0,42,25},0,25,42,0,4,hp,3,hp});}
}
void newGame(int d){difficulty=d;chosenDifficulty=d;wave=1;score=kills=coins=0;std::fill(upgrades,upgrades+4,0);health=100;
    player={0,32,-48};walker={4,16.32,0};yaw=pitch=clockTime=worldTime=0;shield=rapid=freezeTime=damageFlash=0;
    landed=fp=gameOver=false;autoAim=true;weather=0;dayNight=true;hasRun=true;sparks.clear();spawnWave();switchScreen(PLAY);notify("Hold SPACE to fire. Easy mode has full auto-aim.");}
// Save current level, remaining enemy HP, inventory and position. Active shots/particles are transient.
bool saveGame(){
    if(!hasRun||gameOver||screen==WON||wave<1||wave>10)return false;
    std::ofstream f(SAVE_FILE,std::ios::trunc);if(!f)return false;
    f<<std::setprecision(17)<<"BR2_1\n"<<difficulty<<' '<<wave<<' '<<score<<' '<<kills<<' '<<coins<<' '<<health<<' '<<landed<<' '<<autoAim<<' '<<weather<<' '<<dayNight<<' '<<soundOn<<'\n';
    for(int u:upgrades)f<<u<<' ';f<<'\n';
    f<<player.x<<' '<<player.y<<' '<<player.z<<' '<<walker.x<<' '<<walker.y<<' '<<walker.z<<' '<<yaw<<' '<<pitch<<' '<<clockTime<<' '<<worldTime<<' '<<shield<<' '<<rapid<<' '<<freezeTime<<' '<<waveWait<<'\n';
    f<<enemies.size()<<'\n';for(const auto&e:enemies)f<<e.p.x<<' '<<e.p.y<<' '<<e.p.z<<' '<<e.angle<<' '<<e.radius<<' '<<e.altitude<<' '<<e.phase<<' '<<e.cool<<' '<<e.hp<<' '<<e.type<<' '<<e.maxHP<<'\n';
    f<<drops.size()<<'\n';for(const auto&d:drops)f<<d.p.x<<' '<<d.p.y<<' '<<d.p.z<<' '<<d.kind<<' '<<d.life<<'\n';
    f.flush();return bool(f);
}
bool loadGame(){
    std::ifstream f(SAVE_FILE);std::string tag;int d,w,s,k,c,h,wx;bool land,aim,day,snd;int u[4];Vec p,walk;double ya,pi,ct,wt,sh,ra,fr,ww;size_t n,m;
    if(!(f>>tag>>d>>w>>s>>k>>c>>h>>land>>aim>>wx>>day>>snd)||tag!="BR2_1")return false;
    for(int &v:u)if(!(f>>v)||v<0||v>5)return false;
    if(!(f>>p.x>>p.y>>p.z>>walk.x>>walk.y>>walk.z>>ya>>pi>>ct>>wt>>sh>>ra>>fr>>ww>>n))return false;
    if(d<0||d>2||w<1||w>10||h<1||h>100+20*u[1]||s<0||k<0||c<0||wx<0||wx>2||n>40)return false;
    std::vector<Enemy> es(n);for(auto&e:es)if(!(f>>e.p.x>>e.p.y>>e.p.z>>e.angle>>e.radius>>e.altitude>>e.phase>>e.cool>>e.hp>>e.type>>e.maxHP)||e.type<0||e.type>3||e.hp<0||e.hp>e.maxHP||e.maxHP>100)return false;
    if(!(f>>m)||m>200)return false;std::vector<Drop> ds(m);for(auto&v:ds)if(!(f>>v.p.x>>v.p.y>>v.p.z>>v.kind>>v.life)||v.kind<0||v.kind>4)return false;
    difficulty=chosenDifficulty=d;wave=w;score=s;kills=k;coins=c;health=h;weather=wx;dayNight=day;soundOn=snd;landed=land;autoAim=aim;
    std::copy(u,u+4,upgrades);player=p;walker=walk;yaw=ya;pitch=pi;clockTime=ct;worldTime=wt;shield=sh;rapid=ra;freezeTime=fr;waveWait=ww;
    enemies.swap(es);drops.swap(ds);pulses.clear();sparks.clear();locked=-1;cooldown=damageFlash=0;hasRun=true;gameOver=false;fp=false;switchScreen(PLAY);notify("Saved game loaded");return true;
}
int upgradePrice(int i){return 30+upgrades[i]*25;}
void buyUpgrade(int i){if(!hasRun||gameOver){notify("Start a mission first");return;}if(upgrades[i]>=5){notify("Maximum upgrade reached");return;}
    int price=upgradePrice(i);if(coins<price){notify("Not enough coins");return;}coins-=price;++upgrades[i];if(i==1)health=std::min(maxHealth(),health+20);sound(2);notify("Upgrade purchased");}
void burst(Vec p,Color c){for(int i=0;i<26;++i){Vec v={random01()*2-1,random01()*2-1,random01()*2-1};sparks.push_back({p,unit(v)*(3+random01()*10),.35+random01()*.65,c});}}
bool hitSegment(Vec a,Vec b,Vec center,double radius){Vec d=b-a;double dd=dot(d,d);double t=dd>0?clampD(dot(center-a,d)/dd,0,1):0;return length(a+d*t-center)<=radius;}
void fire(){if(screen!=PLAY||paused||gameOver||landed||cooldown>0)return;
    if(autoAim&&!validTarget(locked))locked=nearestEnemy(muzzle());int t=autoAim?locked:-1;
    if(autoAim&&t<0)return;Vec origin=muzzle(),dir=t>=0?unit(enemies[t].p-origin):forward();
    pulses.push_back({origin+dir*1.8,dir*(difficulty==0?200:150),2.5,true,t});cooldown=rapid>0?.055:(difficulty==0?.09:.17);sound(0);
}
void destroyEnemy(Enemy&e){score+=e.type==3?1500:(e.type==2?200:100);++kills;recordHigh();burst(e.p,YELLOW);sound(1);
    drops.push_back({e.p,0,22});if(e.type==3||kills%3==0)drops.push_back({e.p+Vec{2,1,0},1+std::rand()%4,22});}
void collect(Drop&d){switch(d.kind){case 0:coins+=10;break;case 1:health=std::min(maxHealth(),health+35);notify("Health restored");break;case 2:shield=12+upgrades[3]*3;notify("Shield active");break;case 3:rapid=10;notify("Rapid fire");break;case 4:freezeTime=7;notify("Enemy freeze");break;}d.life=0;sound(2);}
void toggleLand(){if(landed){landed=false;player={0,24,0};shield=std::max(shield,3.0);pulses.clear();notify("Airborne");return;}
    if(std::hypot(player.x,player.z)>25||player.y>38){notify("Fly near the station roof H pad, below altitude 38");return;}
    landed=true;player={0,16.9,0};walker={4,16.32,0};pulses.clear();fp=false;notify("L: take off | F: repair (10 coins) | WASD: walk");}
void update(double dt){
    if(noticeTime>0)noticeTime=std::max(0.0,noticeTime-dt);
    if(screen!=PLAY||paused||gameOver)return;worldTime+=dt;
    yaw=std::fmod(yaw+((arrowsHeld[0]?1:0)-(arrowsHeld[1]?1:0))*90*dt,360.0);
    pitch=clampD(pitch+((arrowsHeld[2]?1:0)-(arrowsHeld[3]?1:0))*65*dt,-65,65);
    Vec f={std::sin(yaw*DEG),0,std::cos(yaw*DEG)},right={-f.z,0,f.x};
    Vec move=f*int(keys['w']-keys['s'])+right*int(keys['d']-keys['a']);
    if(landed){if(length(move)>0){walker=walker+unit(move)*(keys['z']?7:3.5)*dt;walkAnim+=dt*(keys['z']?13:8);walkBlend=1;}else walkBlend=0;
        walker.x=clampD(walker.x,-9,9);walker.z=clampD(walker.z,-21,21);return;}
    clockTime+=dt;cooldown=std::max(0.0,cooldown-dt);damageFlash=std::max(0.0,damageFlash-dt);shield=std::max(0.0,shield-dt);rapid=std::max(0.0,rapid-dt);freezeTime=std::max(0.0,freezeTime-dt);
    move=move+Vec{0,double(int(keys['q'])-int(keys['e'])),0};if(length(move)>0)player=player+unit(move)*((keys['z']?29:16)+upgrades[0]*3)*dt;
    player.x=clampD(player.x,-95,95);player.y=clampD(player.y,22,85);player.z=clampD(player.z,-95,95);
    if(autoAim&&!validTarget(locked))locked=nearestEnemy(muzzle());if(keys[' '])fire();
    for(auto&e:enemies){if(e.hp<=0||freezeTime>0)continue;
        e.angle+=dt*(.12+.04*e.type+.025*difficulty);Vec target={e.radius*std::sin(e.angle),e.altitude+3*std::sin(clockTime+e.phase),e.radius*std::cos(e.angle)};
        e.p=e.p+(target-e.p)*std::min(1.0,dt*2.5);e.cool-=dt;
        if(e.cool<=0){Vec v=unit(player+Vec{0,1,0}-e.p);pulses.push_back({e.p+v*(e.type==3?5:2.3),v*(12+2*difficulty+wave*.6),5,false,-1});e.cool=(e.type==3?3.5:6.5)-difficulty*.8+random01()*2;}}
    for(auto&p:pulses){if(p.life<=0)continue;
        if(p.friendly&&p.target>=0){if(!validTarget(p.target))p.target=nearestEnemy(p.p);if(p.target<0){p.life=0;continue;}p.v=unit(enemies[p.target].p-p.p)*(difficulty==0?200:150);}
        Vec old=p.p;p.p=p.p+p.v*dt;p.life-=dt;
        if(p.friendly){for(auto&e:enemies){if(e.hp<=0)continue;double r=e.type==3?5.5:(difficulty==0?4.0:2.3);if(hitSegment(old,p.p,e.p,r)){e.hp=std::max(0,e.hp-1-upgrades[2]);p.life=0;if(e.hp==0)destroyEnemy(e);else burst(e.p,CYAN);break;}}}
        else if(hitSegment(old,p.p,player+Vec{0,1,0},2.4)){p.life=0;if(shield<=0){health=std::max(0,health-(difficulty==0?2:(difficulty==1?5:8)));damageFlash=.3;burst(player,RED);if(health==0){gameOver=true;recordHigh();sound(4);switchScreen(LOST);return;}}}}
    pulses.erase(std::remove_if(pulses.begin(),pulses.end(),[](const Pulse&p){return p.life<=0;}),pulses.end());
    for(auto&s:sparks){s.p=s.p+s.v*dt;s.life-=dt;}sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](const Spark&s){return s.life<=0;}),sparks.end());
    for(auto&d:drops){d.life-=dt;if(d.life<=0)continue;double dist=length(d.p-player);if(dist<18||difficulty==0)d.p=d.p+unit(player-d.p)*std::min(dist,32*dt);if(length(d.p-player)<3)collect(d);}
    drops.erase(std::remove_if(drops.begin(),drops.end(),[](const Drop&d){return d.life<=0;}),drops.end());
    if(aliveCount()==0){pulses.clear();waveWait+=dt;if(waveWait>=3){for(auto&d:drops)if(d.kind==0)coins+=10;drops.clear();recordHigh();sound(3);
        if(wave==10){hasRun=false;switchScreen(WON);return;}++wave;health=difficulty==0?maxHealth():std::min(maxHealth(),health+(difficulty==1?45:25));shield=std::max(shield,3.0);spawnWave();notify("New level! G opens the garage");saveGame();}}
}
void city() {
    // Ground
    box(0,-.5,0,260,1,260,GRASS);
    // City roads
    for(int i=-100;i<=100;i+=40) {
        box(i,.02,0,8,.04,230,DARK);
        box(0,.03,i,230,.04,8,DARK);
        for(int j=-108;j<=108;j+=9) {
            box(i,.06,j,.15,.02,3,WHITE);
            box(j,.06,i,3,.02,.15,WHITE);
        }
    }
    // Buildings
    for(int i=-3;i<=3;++i) {
        for(int j=-3;j<=3;++j) {
            if(std::abs(i)<=1&&std::abs(j)<=1)
                continue;
            double x=i*28+12;
            double z=j*28+10;
            double h=6+(
                (i*i*7+j*j*11+i*j+42)%14
            );
            box(
                x,h/2,z,
                13,h,13,
                (i+j)%2?STONE:BRICK
            );
            // Roof
            box(
                x,h+.15,z,
                13.5,.3,13.5,
                WHITE
            );
            // Windows
            for(int k=2;k<h-1;k+=3) {
                for(int n=-1;n<=1;++n) {
                    box(
                        x+n*3,k,z+6.53,
                        1.7,1.2,.07,
                        GLASS
                    );
                    box(
                        x+n*3,k,z-6.53,
                        1.7,1.2,.07,
                        GLASS
                    );
                    box(
                        x+6.53,k,z+n*3,
                        .07,1.2,1.7,
                        GLASS
                    );
                    box(
                        x-6.53,k,z+n*3,
                        .07,1.2,1.7,
                        GLASS
                    );
                }
            }
        }
    }
    // ====================================
    // METRO STATION
    // ====================================
    for(int z=-115;z<=115;z+=20) {
        box(0,4,z,2,8,3,STONE);
    }
    // Elevated track
    box(0,8,0,9,.7,240,STONE);
    for(int s=-1;s<=1;s+=2) {
        box(s*2,8.45,0,.15,.15,240,SILVER);
    }
    // Station floor
    box(0,9.1,0,24,.7,48,STONE);
    // Station pillars
    for(int s=-1;s<=1;s+=2) {
        for(int z=-22;z<=22;z+=11) {
            box(s*10,12.5,z,.6,6,.6,SILVER);
        }
    }
    // Station roof
    box(0,16,0,24,.6,50,GREEN);
    for(int i=-1;i<=1;++i) {
        box(i*7,16.5,0,.2,.15,48,WHITE);
    }
    // Trees
    for(int i=0;i<20;++i) {
        double a=i*2*PI/20;
        double x=68*std::sin(a);
        double z=68*std::cos(a);
        rod(x,0,z,x,3,z,.22,BRICK);
        oval(x,4,z,2,2.5,2,ROOF);
    }
}
// ========================================
// 3D DRONE MODEL
// ========================================
void droneBody(
    Vec p,
    double angle,
    int type,
    bool hero
) {
    glPushMatrix();
    glTranslated(p.x,p.y,p.z);
    glRotated(angle,0,1,0);
    double sc=hero?1.35:
        (type==3?2.9:(type==2?1.18:1.0));
    glScaled(sc,sc,sc);
    Color shell=hero?YELLOW:
        (type==0?RED:
         (type==1?BLUE:(type==3?BRICK:VEST)));
    Color glow=hero?CYAN:RED;
    // Main drone body
    oval(0,0,0,.85,.38,1.05,shell);
    box(0,.03,.88,.8,.33,.22,DARK);
    // Drone camera
    oval(0,.03,1.01,.25,.19,.15,glow);
    // Drone arms and rotors
    for(int x=-1;x<=1;x+=2) {
        for(int z=-1;z<=1;z+=2) {
            // Arm
            rod(
                x*.3,0,z*.3,
                x*1.5,.12,z*1.25,
                .12,SILVER
            );
            // Motor
            oval(
                x*1.5,.12,z*1.25,
                .53,.16,.53,DARK
            );
            // Rotor protection ring
            glPushMatrix();
            glTranslated(
                x*1.5,.29,z*1.25
            );
            glRotated(90,1,0,0);
            paint(shell);
            glutSolidTorus(.055,.65,8,24);
            glPopMatrix();
            // Animated propeller
            glPushMatrix();
            glTranslated(
                x*1.5,.29,z*1.25
            );
            glRotated(
                (hero && landed ? 0 : clockTime*1400)+x*45,
                0,1,0
            );
            box(0,0,0,1.25,.04,.13,SILVER);
            box(0,0,0,.13,.04,1.25,SILVER);
            glPopMatrix();
        }
    }
    // ====================================
    // BANANA RANGER PILOT
    // ====================================
    if(hero) {
        // Pilot seat
        box(0,.38,-.12,.8,.13,.8,DARK);
        // Character sitting on drone
        if(!landed) character(
            0,.42,-.14,
            0,0,0,true
        );
        // Control panel
        box(0,.75,.82,.56,.22,.17,GLASS);
        // Fictional energy emitters
        for(int s=-1;s<=1;s+=2) {
            rod(
                s*.57,.04,.65,
                s*.57,.04,1.32,
                .10,SILVER
            );
            oval(
                s*.57,.04,1.33,
                .1,.1,.07,CYAN
            );
        }
    }
    glPopMatrix();
}
// === GRAPHICS / UI ===
void textAt(int x,int y,const std::string&s,Color c,void* font=GLUT_BITMAP_8_BY_13){paint(c);glRasterPos2i(x,y);for(unsigned char ch:s)glutBitmapCharacter(font,ch);}
void centerText(int y,const std::string&s,Color c,void* font=GLUT_BITMAP_8_BY_13){int n=0;for(unsigned char ch:s)n+=glutBitmapWidth(font,ch);textAt((width-n)/2,y,s,c,font);}
void panel(int x,int y,int w,int h,Color c){paint(c);glRecti(x,y,x+w,y+h);}
void bar(int x,int y,int w,int h,double ratio,Color c){panel(x,y,w,h,GLASS);panel(x,y,int(w*clampD(ratio,0,1)),h,c);}
const char* menuItems[]={"NEW GAME","LOAD SAVED GAME","RESUME GAME","DIFFICULTY","DRONE GARAGE","CONTROLS","EXIT"};
void menuRow(int y,const std::string&s,bool selected){int w=std::min(480,width-24),x=(width-w)/2;panel(x,y-12,w,32,selected?YELLOW:VEST);centerText(y,s,selected?DARK:WHITE,GLUT_BITMAP_HELVETICA_18);}
void drawRadar(){if(width<640)return;int x=width-91,y=height-175;panel(x-70,y-70,140,140,DARK);textAt(x-23,y+55,"RADAR",WHITE);panel(x-3,y-3,6,6,CYAN);
    Vec f={std::sin(yaw*DEG),0,std::cos(yaw*DEG)},r={-f.z,0,f.x};for(int i=0;i<int(enemies.size());++i)if(validTarget(i)){Vec d=enemies[i].p-player;int a=x+int(clampD(dot(d,r)*.42,-63,63)),b=y+int(clampD(dot(d,f)*.42,-63,49));panel(a-2,b-2,5,5,i==locked?YELLOW:RED);}}
void hud(){glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_FOG);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();gluOrtho2D(0,width,0,height);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    char b[200];int cx=width/2,cy=height/2;
    if(screen==PLAY){panel(0,height-84,width,84,DARK);panel(0,0,width,55,DARK);
        textAt(14,height-22,"BANANA RANGER 2.0 / SKY DRONE BATTLE",YELLOW,GLUT_BITMAP_HELVETICA_18);
        std::snprintf(b,sizeof b,"LEVEL %d/10   %s   SCORE %d   COINS %d   LEFT %d   BEST %d",wave,difficulties[difficulty],score,coins,aliveCount(),highScore);textAt(14,height-42,b,WHITE);
        std::snprintf(b,sizeof b,"HP %d/%d",health,maxHealth());textAt(14,height-64,b,WHITE);bar(115,height-68,145,12,double(health)/maxHealth(),SEAT);
        std::snprintf(b,sizeof b,"SHIELD %.0fs  RAPID %.0fs  FREEZE %.0fs",shield,rapid,freezeTime);textAt(278,height-64,b,CYAN);
        std::snprintf(b,sizeof b,"%s | %s | %s",autoAim?"AUTO AIM ON":"MANUAL AIM",weather==0?"CLEAR":weather==1?"RAIN":"STORM",dayNight?"DAY/NIGHT":"FIXED DAY");textAt(12,39,b,YELLOW);
        textAt(12,22,landed?"WASD walk | Z run | L take off | F repair | G garage":"WASD fly | Q/E altitude | Arrows aim | SPACE fire | Z boost | T lock | B aim",WHITE);
        textAt(12,6,"L land | H shield (10 coins) | G shop | K save | C camera | J time | V weather | M menu | P pause | U sound",CYAN);
        drawRadar();
        if(!landed){paint(damageFlash>0?RED:CYAN);glLineWidth(2);glBegin(GL_LINES);glVertex2i(cx-20,cy);glVertex2i(cx-6,cy);glVertex2i(cx+6,cy);glVertex2i(cx+20,cy);glVertex2i(cx,cy-20);glVertex2i(cx,cy-6);glVertex2i(cx,cy+6);glVertex2i(cx,cy+20);glEnd();
            if(validTarget(locked)&&autoAim){std::snprintf(b,sizeof b,"LOCKED: DRONE %d | %.0f m",locked+1,length(enemies[locked].p-player));centerText(cy-31,b,YELLOW);}}
        if(landed)centerText(cy+120,"ROOFTOP SAFE ZONE / WALK MODE",CYAN,GLUT_BITMAP_HELVETICA_18);
        for(const auto&e:enemies)if(e.type==3&&e.hp>0){int w=std::min(400,width-40);centerText(height-103,wave==10?"FINAL BOSS":"BOSS DRONE",YELLOW,GLUT_BITMAP_HELVETICA_18);bar((width-w)/2,height-120,w,12,double(e.hp)/e.maxHP,RED);break;}
        if(!aliveCount()){std::snprintf(b,sizeof b,"LEVEL CLEARED! %.0f",std::ceil(std::max(0.0,3-waveWait)));centerText(cy+70,b,YELLOW,GLUT_BITMAP_HELVETICA_18);}
        if(noticeTime>0)centerText(74,notice,YELLOW);
        if(paused){panel(cx-180,cy-44,360,88,DARK);centerText(cy+12,"PAUSED",YELLOW,GLUT_BITMAP_HELVETICA_18);centerText(cy-15,"P resume | M menu | K save",WHITE);}
    }else{int w=std::min(620,width-24),h=std::min(620,height-24);panel((width-w)/2,(height-h)/2,w,h,DARK);
        int top=cy+h/2-45;centerText(top,"BANANA RANGER 2.0",YELLOW,GLUT_BITMAP_TIMES_ROMAN_24);centerText(top-27,"SKY DRONE BATTLE / 3D",CYAN,GLUT_BITMAP_HELVETICA_18);
        if(screen==MENU){centerText(top-53,std::string("Difficulty: ")+difficulties[chosenDifficulty]+"    Best: "+std::to_string(highScore),WHITE);for(int i=0;i<7;++i)menuRow(top-94-i*41,menuItems[i],menuIndex==i);centerText(top-390,"UP / DOWN + ENTER",SILVER);}
        else if(screen==DIFFICULTY){for(int i=0;i<3;++i)menuRow(top-100-i*51,difficulties[i],chosenDifficulty==i);centerText(top-280,"Easy: full heal | Medium: balanced | Hard: stronger enemies",WHITE);centerText(top-315,"Enter confirm | Esc back (applies to new game)",CYAN);}
        else if(screen==SHOP){centerText(top-60,"DRONE GARAGE   COINS: "+std::to_string(coins),YELLOW);for(int i=0;i<4;++i){std::string s=std::string(upgradeNames[i])+"  Lv "+std::to_string(upgrades[i])+"/5  "+(upgrades[i]==5?"MAX":std::to_string(upgradePrice(i))+" coins");menuRow(top-105-i*45,s,shopIndex==i);}centerText(top-315,"UP/DOWN select | ENTER purchase | ESC back",CYAN);}
        else if(screen==HELP){const char* help[]={"WASD fly or walk / Z boost or run","Q/E climb or descend / ARROWS look","SPACE fire / B toggle auto aim / T cycle lock","L land near station H pad, altitude <= 38 / L take off","F repair while landed (10 coins) / H shield (10 coins)","G garage / K save / M main menu / P pause","C camera / J day-night / V weather / U sound","R restart mission / ESC back","Easy auto-collects nearby and distant power-ups."};for(int i=0;i<9;++i)centerText(top-80-i*30,help[i],WHITE);centerText(top-380,"ESC to return",CYAN);}
        else{centerText(top-110,screen==WON?"VICTORY - FINAL BOSS DEFEATED!":"MISSION FAILED",screen==WON?YELLOW:RED,GLUT_BITMAP_HELVETICA_18);centerText(top-155,"Score: "+std::to_string(score)+"  Best: "+std::to_string(highScore),WHITE);centerText(top-190,"Kills: "+std::to_string(kills)+"  Coins: "+std::to_string(coins),WHITE);centerText(top-240,"ENTER / ESC main menu | R new mission",CYAN);}
        if(noticeTime>0)centerText((height-h)/2+24,notice,YELLOW);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();}
void landingPad(){box(0,16.34,0,8,.06,8,DARK);box(-2,16.39,0,1,.04,5,WHITE);box(2,16.39,0,1,.04,5,WHITE);box(0,16.42,0,5,.04,1,WHITE);}
void ringAt(Vec p,double r,Color c){glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT);glDisable(GL_LIGHTING);paint(c);glLineWidth(2);glPushMatrix();glTranslated(p.x,p.y,p.z);glRotated(yaw,0,1,0);glBegin(GL_LINE_LOOP);for(int i=0;i<40;++i){double a=2*PI*i/40;glVertex3d(r*std::cos(a),r*std::sin(a),0);}glEnd();glPopMatrix();glPopAttrib();}
void environment(){double light=dayNight?(.58+.42*std::cos(worldTime*2*PI/100)):1;light=clampD(light,.18,1);double storm=weather==2?.56:weather==1?.78:1;light*=storm;
    if(weather==2&&std::fmod(worldTime,8.0)<.11)light=1;
    GLfloat sky[]={float(.08+.44*light),float(.11+.62*light),float(.21+.70*light),1};glClearColor(sky[0],sky[1],sky[2],1);glFogfv(GL_FOG_COLOR,sky);glFogf(GL_FOG_START,weather==2?55:110);glFogf(GL_FOG_END,weather==2?150:285);
    GLfloat ambient[]={float(.25+.25*light),float(.25+.25*light),float(.30+.20*light),1};GLfloat sun[]={float(.87*light),float(.85*light),float(.78*light),1};glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);glLightfv(GL_LIGHT0,GL_DIFFUSE,sun);}
void rain(){if(!weather)return;glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT);glDisable(GL_LIGHTING);paint({.65f,.78f,.94f});glBegin(GL_LINES);for(int i=0;i<(weather==2?420:190);++i){double x=player.x+(i*73%100)-50,z=player.z+(i*43%100)-50,y=player.y+std::fmod(i*3.71-worldTime*18+18000,65.0)-25;glVertex3d(x,y,z);glVertex3d(x+.4,y-1.7,z+.15);}glEnd();glPopAttrib();}
void display(){environment();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_MODELVIEW);glLoadIdentity();Vec f=forward(),origin=muzzle(),eye=fp?origin:origin-f*10+Vec{0,1.8,0},look=origin+f*42;
    if(screen==MENU||screen==DIFFICULTY||screen==HELP){eye={48,46,-70};look={0,18,0};}else if(landed){Vec flat={std::sin(yaw*DEG),0,std::cos(yaw*DEG)};eye=walker-flat*6+Vec{0,3.3,0};look=walker+flat*3+Vec{0,1.3,0};}
    gluLookAt(eye.x,eye.y,eye.z,look.x,look.y,look.z,0,1,0);GLfloat sunDir[]={-.4f,.9f,.4f,0};glLightfv(GL_LIGHT0,GL_POSITION,sunDir);glCallList(cityList);landingPad();
    if(!fp||landed||screen!=PLAY)droneBody(player,yaw,0,true);if(landed)character(walker.x,walker.y,walker.z,yaw,walkAnim,walkBlend);
    for(int i=0;i<int(enemies.size());++i)if(validTarget(i)){const Enemy&e=enemies[i];droneBody(e.p,std::atan2(player.x-e.p.x,player.z-e.p.z)/DEG,e.type,false);if(i==locked&&autoAim)ringAt(e.p,e.type==3?6:3,YELLOW);}
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);glDisable(GL_LIGHTING);for(const auto&p:pulses){Vec a=p.p-unit(p.v)*1.5;rod(a.x,a.y,a.z,p.p.x,p.p.y,p.p.z,.12,p.friendly?CYAN:RED);oval(p.p.x,p.p.y,p.p.z,.15,.15,.15,p.friendly?WHITE:RED);}for(const auto&s:sparks)oval(s.p.x,s.p.y,s.p.z,.16,.16,.16,s.c);
    for(const auto&d:drops){Color c=d.kind==0?YELLOW:d.kind==1?SEAT:d.kind==2?CYAN:d.kind==3?RED:BLUE;oval(d.p.x,d.p.y,d.p.z,.48,.48,.48,c);}glPopAttrib();if(shield>0&&!landed)ringAt(player,3.4,CYAN);rain();hud();glutSwapBuffers();}
void reshape(int w,int h){width=std::max(1,w);height=std::max(1,h);glViewport(0,0,width,height);glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(65,double(width)/height,.15,400);glMatrixMode(GL_MODELVIEW);}
// === INPUT ===
void openShop(){if(!hasRun||gameOver){notify("Start or load a game first");return;}shopReturn=screen;shopIndex=0;switchScreen(SHOP);}
void activateMenu(){switch(menuIndex){case 0:newGame(chosenDifficulty);saveGame();break;case 1:if(!loadGame())notify("No valid save file found");break;case 2:if(hasRun&&!gameOver&&wave<=10)switchScreen(PLAY);else notify("No active mission");break;case 3:switchScreen(DIFFICULTY);break;case 4:openShop();break;case 5:switchScreen(HELP);break;case 6:std::exit(0);}}
unsigned char lower(unsigned char k){return k>='A'&&k<='Z'?k-'A'+'a':k;}
void keyDown(unsigned char k,int,int){k=lower(k);if(keys[k])return;keys[k]=true;
    if(screen==MENU){if(k==13)activateMenu();else if(k==27)std::exit(0);return;}
    if(screen==DIFFICULTY){if(k==13||k==27)switchScreen(MENU);return;}
    if(screen==HELP){if(k==27||k==13)switchScreen(MENU);return;}
    if(screen==SHOP){if(k==13)buyUpgrade(shopIndex);else if(k==27||k=='g')switchScreen(shopReturn);return;}
    if(screen==WON||screen==LOST){if(k=='r')newGame(difficulty);else if(k==13||k==27)switchScreen(MENU);return;}
    if(k=='m'||k==27){switchScreen(MENU);return;}if(k=='p'){paused=!paused;return;}if(k=='k'){notify(saveGame()?"Game saved":"Save failed");return;}if(k=='r'){newGame(difficulty);return;}if(paused)return;
    switch(k){case ' ':fire();break;case 'b':autoAim=!autoAim;locked=-1;notify(autoAim?"Auto aim ON":"Manual aim ON");break;case 't':autoAim=true;cycleLock();break;case 'c':if(!landed)fp=!fp;break;case 'g':openShop();break;case 'l':toggleLand();break;case 'f':if(landed&&coins>=10&&health<maxHealth()){coins-=10;health=std::min(maxHealth(),health+40);notify("Drone repaired");sound(2);}else notify("Repair requires landing, damage and 10 coins");break;
        case 'h':if(!landed&&coins>=10){coins-=10;shield=12+upgrades[3]*3;notify("Shield enabled");}else notify("Shield requires flight and 10 coins");break;case 'j':dayNight=!dayNight;break;case 'v':weather=(weather+1)%3;break;case 'u':soundOn=!soundOn;notify(soundOn?"Sound ON":"Sound OFF");break;}}
void keyUp(unsigned char k,int,int){keys[lower(k)]=false;}
int arrowIndex(int k){return k==GLUT_KEY_LEFT?0:k==GLUT_KEY_RIGHT?1:k==GLUT_KEY_UP?2:k==GLUT_KEY_DOWN?3:-1;}
void specialDown(int k,int,int){int i=arrowIndex(k);if(i<0)return;if(screen==PLAY){arrowsHeld[i]=true;return;}if(i!=2&&i!=3)return;int step=i==2?-1:1;if(screen==MENU)menuIndex=(menuIndex+step+7)%7;else if(screen==SHOP)shopIndex=(shopIndex+step+4)%4;else if(screen==DIFFICULTY)chosenDifficulty=(chosenDifficulty+step+3)%3;}
void specialUp(int k,int,int){int i=arrowIndex(k);if(i>=0)arrowsHeld[i]=false;}
void timer(int){int now=glutGet(GLUT_ELAPSED_TIME);double dt=clampD((now-lastTime)/1000.0,0,.05);lastTime=now;update(dt);glutPostRedisplay();glutTimerFunc(16,timer,0);}
int main(int argc,char**argv){std::srand(unsigned(std::time(nullptr)));readHigh();glutInit(&argc,argv);glutInitDisplayMode(GLUT_RGB|GLUT_DOUBLE|GLUT_DEPTH);glutInitWindowSize(width,height);glutCreateWindow("Banana Ranger 2.0 - Sky Drone Battle");quad=gluNewQuadric();if(!quad)return 1;gluQuadricNormals(quad,GLU_SMOOTH);glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);cityList=glGenLists(1);if(!cityList)return 1;glNewList(cityList,GL_COMPILE);city();glEndList();glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyDown);glutKeyboardUpFunc(keyUp);glutSpecialFunc(specialDown);glutSpecialUpFunc(specialUp);glutIgnoreKeyRepeat(1);lastTime=glutGet(GLUT_ELAPSED_TIME);glutTimerFunc(16,timer,0);glutMainLoop();return 0;}




