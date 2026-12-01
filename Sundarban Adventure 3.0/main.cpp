
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <initializer_list>
#include <fstream>
#include <vector>
#include <string>

// ==========================================
// SUNDARBAN ADVENTURE 3.0
// C++ / OpenGL / GLUT
// Computer Graphics Project
// ==========================================

const float PI=3.14159265359f;
const float W=1100, H=650;

struct C {
    float r,g,b;
};

struct V {
    float x,y;
};

float t=0, day=1;
float deerX=-220, snakeX=-280;
float hour=9, tide=0;

bool rain=false;
bool paused=false;
bool autoDay=false;
bool showHUD=true;

int weatherMode=0;
int lastTime=0;

// ==========================================
// BASIC GRAPHICS FUNCTIONS
// ==========================================

float mixf(float a,float b,float k){
    return a+(b-a)*k;
}

C mix(C a,C b,float k){
    return {
        mixf(a.r,b.r,k),
        mixf(a.g,b.g,k),
        mixf(a.b,b.b,k)
    };
}

C lit(C c){
    return mix(
        {c.r*.28f,c.g*.40f,c.b*.65f+.025f},
        c,day
    );
}

void col(C c,float a=1){
    glColor4f(c.r,c.g,c.b,a);
}

void poly(C c,std::initializer_list<V> p,float a=1){
    col(c,a);
    glBegin(GL_POLYGON);
    for(auto v:p)
        glVertex2f(v.x,v.y);
    glEnd();
}

void rect(float x,float y,float w,float h,C c,float a=1){
    poly(c,{
        {x,y},
        {x+w,y},
        {x+w,y+h},
        {x,y+h}
    },a);
}

void ellipse(float x,float y,float rx,float ry,C c,float a=1){

    col(c,a);

    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x,y);

    for(int i=0;i<=48;i++){
        float q=2*PI*i/48;

        glVertex2f(
            x+rx*cosf(q),
            y+ry*sinf(q)
        );
    }

    glEnd();
}

void gradEllipse(
    float x,float y,
    float rx,float ry,
    C mid,C edge,
    float a=1,float ea=1
){
    glBegin(GL_TRIANGLE_FAN);

    col(mid,a);
    glVertex2f(x,y);

    col(edge,ea);

    for(int i=0;i<=64;i++){
        float q=2*PI*i/64;

        glVertex2f(
            x+rx*cosf(q),
            y+ry*sinf(q)
        );
    }

    glEnd();
}

void line(
    float x,float y,
    float xx,float yy,
    float w,C c,float a=1
){
    col(c,a);
    glLineWidth(w);

    glBegin(GL_LINES);
    glVertex2f(x,y);
    glVertex2f(xx,yy);
    glEnd();
}

void limb(
    float x,float y,
    float xx,float yy,
    float w,C c
){
    float dx=xx-x;
    float dy=yy-y;
    float L=sqrtf(dx*dx+dy*dy);

    if(L<.01f)
        return;

    float nx=-dy*w/L;
    float ny=dx*w/L;

    poly(c,{
        {x+nx,y+ny},
        {x-nx,y-ny},
        {xx-nx,yy-ny},
        {xx+nx,yy+ny}
    });

    ellipse(x,y,w,w,c);
    ellipse(xx,yy,w,w,c);
}

float hash(int x){

    unsigned n=(unsigned)x*747796405u+2891336453u;

    n=((n>>((n>>28)+4))^n)*277803737u;

    return float((n>>22)^n)/4294967295.0f;
}

void gradient(float y1,float y2,C bottom,C top){

    glBegin(GL_QUADS);

    col(bottom);
    glVertex2f(-550,y1);
    glVertex2f(550,y1);

    col(top);
    glVertex2f(550,y2);
    glVertex2f(-550,y2);

    glEnd();
}

float wrap(float x,float lo,float hi){

    float d=hi-lo;
    float r=fmodf(x-lo,d);

    return lo+(r<0?r+d:r);
}

float shore(float x){

    return -151+tide
        +9*sinf(x*.012f)
        +4*sinf(x*.032f);
}

void text(
    float x,float y,
    const char* s,
    void* font=GLUT_BITMAP_HELVETICA_12
){
    glRasterPos2f(x,y);

    for(;*s;s++)
        glutBitmapCharacter(font,*s);
}

// ==========================================
// SUNRISE, SUNSET, DAY AND NIGHT
// ==========================================

void sky(){

    C low=mix(
        {.12f,.19f,.31f},
        {.98f,.86f,.64f},
        day
    );

    C high=mix(
        {.018f,.035f,.105f},
        {.25f,.65f,.86f},
        day
    );

    if(rain){

        low=mix(low,{.38f,.48f,.51f},.48f);
        high=mix(high,{.16f,.23f,.32f},.55f);
    }

    float twilight=std::max(
        0.f,1.f-fabsf(day-.45f)*3.f
    );

    low=mix(
        low,
        {1.f,.47f,.25f},
        twilight*.8f
    );

    gradient(10,325,low,high);

    // Stars

    if(day<.9f){

        for(int i=0;i<100;i++){

            float x=-540+1080*hash(i+81);
            float y=100+215*hash(i+380);

            ellipse(
                x,y,
                .6f+hash(i+4),
                .6f+hash(i+4),
                {.85f,.91f,1},
                (1-day)*(.5f+.5f*sinf(t*1.5f+i))
            );
        }
    }

    // Moving sun

    if(day>.02f){

        float sx=365*cosf((hour-6)*PI/12);
        float sy=42+200*day;

        gradEllipse(
            sx,sy,110,110,
            {1,.86f,.49f},
            {1,.83f,.5f},
            day*.65f,0
        );

        ellipse(
            sx,sy,31,31,
            {1,.91f,.67f},day
        );
    }

    // Moon

    if(day<.98f){

        gradEllipse(
            -365,227,78,78,
            {.67f,.83f,1},
            {.6f,.8f,1},
            .23f*(1-day),0
        );

        ellipse(
            -365,227,25,25,
            {.86f,.92f,.98f},1-day
        );

        ellipse(
            -355,233,23,23,
            high,1-day
        );
    }
}

// ==========================================
// ANIMATED CLOUDS
// ==========================================

void cloud(float x,float y,float s){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s,s,1);

    C sh=mix(
        {.17f,.22f,.34f},
        {.78f,.85f,.86f},
        day
    );

    C top=mix(
        {.32f,.38f,.49f},
        {1,.97f,.90f},
        day
    );

    if(rain)
        top=mix(top,{.44f,.50f,.57f},.65f);

    ellipse(0,-6,58,15,sh,.75f);

    for(int i=0;i<6;i++){

        float xx=-43+i*17;

        gradEllipse(
            xx,3+12*sinf(i*PI/5),
            22,14+8*sinf(i*PI/5),
            top,sh,.9f,.65f
        );
    }

    glPopMatrix();
}

// ==========================================
// DISTANT FOREST LAYERS
// ==========================================

void forestLayer(
    float base,float scale,
    C trunk,C foliage,int seed
){
    for(int i=0;i<48;i++){

        float x=-570+i*24+hash(i+seed)*17;

        float h=(46+hash(i+seed+19)*49)*scale;

        float r=(20+hash(i+seed+31)*12)*scale;

        limb(
            x,base,
            x+3,base+h*.7f,
            2.8f*scale,trunk
        );

        for(int j=0;j<4;j++){

            float q=(j-1.5f)*r*.56f;

            ellipse(
                x+q,
                base+h*(.67f+.19f*hash(seed+i*7+j)),
                r*.77f,r*.57f,
                foliage
            );
        }

        ellipse(
            x,base+h*.89f,
            r*.64f,r*.52f,
            foliage
        );
    }
}

// ==========================================
// MANGROVE TREE AND ROOTS
// ==========================================

void mangrove(float x,float y,float s,int seed){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s,s,1);

    float bend=5*sinf(t*.65f+seed);

    C bark=lit({.27f,.22f,.13f});
    C barkL=lit({.47f,.35f,.19f});

    ellipse(
        0,-2,38,8,
        lit({.12f,.20f,.10f}),.32f
    );

    // Mangrove roots

    for(int j=-3;j<=3;j++){

        float r=j*11;

        limb(0,17,r,-4,2.3f,bark);
        limb(r,-4,r+4,-8,1.0f,barkL);
    }

    // Trunk

    poly(bark,{
        {-8,0},
        {8,0},
        {5+bend,73},
        {-3+bend,76}
    });

    limb(-4,2,-1+bend,67,1.8f,barkL);

    // Branches

    for(int j=-2;j<=2;j++){

        float xx=j*21+bend;

        limb(
            bend,44,
            xx,78+hash(seed+j)*14,
            3.2f,bark
        );
    }

    C dark=lit({.055f,.23f,.15f});
    C green=lit({.12f,.39f,.20f});
    C light=lit({.33f,.56f,.22f});

    // Leaves

    for(int j=0;j<10;j++){

        float xx=(hash(seed*31+j)-.5f)*108+bend;
        float yy=72+hash(seed*17+j)*40;

        float r=19+hash(seed+j*9)*12;

        gradEllipse(
            xx,yy,r,r*.63f,
            green,dark
        );
    }

    for(int j=0;j<13;j++){

        float xx=(hash(seed*11+j)-.5f)*91+bend;
        float yy=88+hash(seed*7+j)*27;

        float r=7+hash(seed*4+j)*9;

        gradEllipse(
            xx,yy,r,r*.6f,
            light,green,.82f,.55f
        );
    }

    glPopMatrix();
}

// ==========================================
// PALM TREE
// ==========================================

void palm(float x,float y,float s,int seed){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s,s,1);

    C bark=lit({.42f,.30f,.17f});

    for(int i=0;i<12;i++){

        limb(
            i*i*.085f,i*10,
            (i+1)*(i+1)*.085f,(i+1)*10,
            4.4f-i*.17f,bark
        );
    }

    float bx=12.24f;
    float by=120;

    for(int j=0;j<8;j++){

        float a=j*PI/4+.18f*sinf(t+seed);

        float dx=cosf(a);
        float dy=sinf(a);

        float len=42+hash(seed+j)*16;

        float ex=bx+dx*len;
        float ey=by+dy*len*.52f-9;

        poly(
            lit({.12f,.38f,.16f}),
            {
                {bx,by},

                {
                    bx+dx*len*.5f-dy*8,
                    by+dy*len*.28f+dx*9
                },

                {ex,ey},

                {
                    bx+dx*len*.5f+dy*7,
                    by+dy*len*.28f-dx*5
                }
            }
        );

        line(
            bx,by,ex,ey,1,
            lit({.39f,.55f,.19f})
        );
    }

    ellipse(
        bx,by-5,7,6,
        lit({.27f,.20f,.10f})
    );

    glPopMatrix();
}

// ==========================================
// FOREST AND RIVER BANK
// ==========================================

void bank(){

    C distant=mix(
        {.09f,.18f,.22f},
        {.37f,.57f,.48f},
        day
    );

    C middle=mix(
        {.055f,.13f,.17f},
        {.18f,.40f,.29f},
        day
    );

    rect(-550,-126,1100,161,distant);

    forestLayer(
        20,1.15f,distant,distant,133
    );

    forestLayer(
        -20,.99f,middle,middle,233
    );

    C soil=lit({.44f,.31f,.19f});
    C grass=lit({.23f,.37f,.16f});

    glBegin(GL_QUAD_STRIP);

    for(int i=0;i<=110;i++){

        float x=-550+i*10;

        col(grass);
        glVertex2f(x,-35+5*sinf(x*.02f));

        col(soil);
        glVertex2f(x,shore(x));
    }

    glEnd();

    for(int i=0;i<22;i++){

        float x=-550+i*51+hash(i+55)*12;
        float y=-52+hash(i+94)*18;

        mangrove(
            x,y,
            .76f+hash(i+13)*.23f,
            40+i
        );
    }

    palm(-470,-90,1.02f,4);
    palm(430,-92,1.15f,5);
    palm(495,-105,.83f,6);

    // Grass details

    for(int i=0;i<240;i++){

        float x=-550+1100*hash(i+311);
        float y=-125+48*hash(i+911);
        float h=3+hash(i+77)*9;

        C c=lit({
            .29f+hash(i)*.11f,
            .38f,.16f
        });

        line(x,y,x-3,y+h,1,c,.65f);
        line(x,y,x+4,y+h*.8f,1,c,.65f);
    }

    for(int i=0;i<110;i++){

        float x=-550+i*10;

        ellipse(
            x,shore(x)+3,
            10,3,
            lit({.29f,.23f,.14f})
        );
    }
}

// ==========================================
// RIVER, TIDE AND REFLECTION
// ==========================================

void river(){

    C waterDeep=lit({.10f,.38f,.43f});
    C distant=lit({.35f,.65f,.64f});

    gradient(-325,-100,waterDeep,distant);

    // Mangrove reflection

    for(int i=0;i<58;i++){

        float x=-550+i*19;
        float top=shore(x)-2;

        float h=15+38*hash(i+763);

        for(int j=0;j<7;j++){

            float y=top-j*h/7;

            float w=(8+hash(i+j*5)*13)
                *(1-j*.06f);

            ellipse(
                x+5*sinf(t*.9f+j+i),
                y,w,2.6f,
                lit({.08f,.28f,.24f}),
                .26f*(1-j/8.f)
            );
        }
    }

    // Sun and moon reflection

    float sx=day>.12f?
        365*cosf((hour-6)*PI/12):-365;

    for(int i=0;i<38;i++){

        float y=-322+i*4.8f;

        float w=(11+hash(i+83)*46)
            *(1+(-y-150)/125);

        ellipse(
            sx+13*sinf(i*.6f+t),
            y,w,1.4f,

            mix(
                {.65f,.80f,1},
                {1,.80f,.40f},
                day
            ),

            .1f+.15f*hash(i)
        );
    }

    // Animated water waves

    for(int i=0;i<190;i++){

        float x=wrap(
            -550+1100*hash(i+17)
            +t*(6+hash(i)*9),
            -585,585
        );

        float y=-325+184*hash(i+872);
        float w=8+39*hash(i+98);

        line(
            x,y,x+w,y+1,1,
            lit({.73f,.92f,.87f}),
            .10f+.18f*hash(i+41)
        );
    }
}

// ==========================================
// SPOTTED DEER
// ==========================================

void deer(float x,float y,float s,float phase){

    glPushMatrix();

    glTranslatef(
        x,y+1.8f*sinf(t*12+phase),0
    );

    glScalef(s,s,1);

    C fur=lit({.70f,.43f,.23f});
    C dark=lit({.45f,.28f,.16f});
    C cream=lit({.96f,.83f,.58f});

    ellipse(
        1,-24,36,5,
        {.07f,.09f,.06f},.25f
    );

    // Animated legs

    for(int i=0;i<4;i++){

        float xx=i<2?
            -17+i*6:15+(i-2)*6;

        float a=sinf(
            t*12+phase+(i%2)*PI
            +(i<2?0:PI*.65f)
        );

        float kx=xx+a*8;
        float ky=-10;
        float fx=kx-a*12;

        limb(
            xx,9,kx,ky,2.6f,
            i%2?fur:dark
        );

        limb(
            kx,ky,fx,
            -24+4*fmaxf(0,a),
            1.7f,dark
        );

        ellipse(
            fx,-24+4*fmaxf(0,a),
            3,1.7f,
            lit({.15f,.12f,.09f})
        );
    }

    gradEllipse(
        0,13,27,13,fur,dark
    );

    ellipse(0,6,19,5,cream);

    limb(17,18,30,39,6,fur);

    ellipse(34,39,11,6,fur);
    ellipse(41,37,5,3.5f,dark);

    poly(fur,{
        {27,42},{21,55},{33,46}
    });

    poly(fur,{
        {34,43},{39,54},{40,45}
    });

    ellipse(
        37,41,1.5f,1.7f,
        lit({.08f,.07f,.06f})
    );

    ellipse(
        37.4f,41.5f,.5f,.5f,
        {1,1,1}
    );

    poly(cream,{
        {-24,15},{-33,23},{-30,12}
    });

    // White spots

    for(int i=0;i<13;i++){

        ellipse(
            -18+hash(i+93)*34,
            12+hash(i+16)*10,
            1.9f,1.4f,cream
        );
    }

    // Antlers

    if(phase<.1f){

        for(int k=-1;k<=1;k+=2){

            line(
                29,45,
                27+k*5,57,
                1.6f,dark
            );

            line(
                27+k*5,57,
                27+k*9,63,
                1.4f,dark
            );

            line(
                27+k*5,55,
                29+k*2,60,
                1.2f,dark
            );
        }
    }

    glPopMatrix();
}

// ==========================================
// ROYAL BENGAL TIGER
// ==========================================

void tiger(float x,float y,float s){

    glPushMatrix();

    glTranslatef(x,y+2*sinf(t*11),0);
    glScalef(s,s,1);

    C orange=lit({.95f,.48f,.10f});
    C dark=lit({.13f,.12f,.10f});
    C cream=lit({.98f,.87f,.68f});

    ellipse(
        0,-26,53,6,
        {.05f,.08f,.04f},.30f
    );

    for(int i=0;i<4;i++){

        float xx=i<2?
            -32+i*9:27+(i-2)*8;

        float a=sinf(
            t*11+(i%2)*PI
            +(i<2?0:1.5f)
        );

        float kx=xx+a*12;

        limb(xx,9,kx,-8,5,orange);

        limb(
            kx,-8,
            kx-a*14,
            -25+5*fmaxf(0,a),
            3.7f,orange
        );

        ellipse(
            kx-a*14+2,
            -25+5*fmaxf(0,a),
            6,3.2f,cream
        );

        line(
            kx-3,-7,kx+3,-10,
            2.6f,dark
        );
    }

    gradEllipse(
        0,14,43,17,
        orange,
        lit({.69f,.29f,.07f})
    );

    ellipse(0,5,32,6,cream);

    // Tiger stripes

    for(int i=0;i<7;i++){

        float xx=-32+i*10;

        poly(dark,{
            {xx-4,27},
            {xx+3,28},
            {xx+1,19},
            {xx+5,10},
            {xx-3,16}
        });
    }

    // Head

    ellipse(39,22,17,16,orange);
    ellipse(49,15,11,7,cream);

    ellipse(36,34,6,6,dark);
    ellipse(36,34,3.7f,3.7f,cream);

    ellipse(49,34,5,5,dark);
    ellipse(49,34,3,3,orange);

    ellipse(48,25,3,2.1f,cream);
    ellipse(49,25,1.3f,1.8f,dark);

    ellipse(57,18,3,2.5f,dark);

    line(54,14,47,12,1.2f,dark);
    line(31,32,39,24,2.8f,dark);
    line(30,24,36,19,2.4f,dark);

    // Whiskers

    for(int j=0;j<3;j++){

        line(
            52,15+j*2,
            64,12+j*4,
            1,cream
        );
    }

    // Animated tail

    float px=-38;
    float py=19;

    for(int i=1;i<=10;i++){

        float xx=-38-i*4.2f;

        float yy=19+12*sinf(
            i*.4f+t*2
        );

        limb(
            px,py,xx,yy,
            3.5f-i*.16f,
            i%3==0?dark:orange
        );

        px=xx;
        py=yy;
    }

    glPopMatrix();
}

// ==========================================
// ANIMATED FISH
// ==========================================

void fish(
    float x,float y,
    float s,int dir,int seed
){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s*dir,s,1);

    C c=lit({.81f,.62f,.24f});

    ellipse(0,0,7,3.4f,c,.82f);

    poly(c,{
        {-5,0},
        {-12,4+sinf(t*7+seed)},
        {-12,-4+sinf(t*7+seed)}
    },.8f);

    ellipse(
        4,1,.85f,.85f,
        lit({.1f,.17f,.16f})
    );

    glPopMatrix();
}

// ==========================================
// SWIMMING SNAKE
// ==========================================

void snake(float x,float y){

    C c=lit({.31f,.48f,.19f});

    float px=x;
    float py=y;

    for(int i=1;i<=38;i++){

        float xx=x+i*2.7f;

        float yy=y+4.5f*sinf(
            i*.26f+t*4
        );

        limb(
            px,py,xx,yy,
            1.1f+i*.065f,c
        );

        px=xx;
        py=yy;
    }

    ellipse(px+3,py,6,4.2f,c);

    ellipse(
        px+5,py+1.8f,1,1,
        lit({.12f,.12f,.06f})
    );

    line(
        px+8,py,px+13,py,1,
        lit({.65f,.18f,.15f})
    );
}

// ==========================================
// TRADITIONAL BOAT
// ==========================================

void boat(float x,float y,float s,int id){

    glPushMatrix();

    glTranslatef(
        x,y+1.3f*sinf(t*2+id),0
    );

    glScalef(s,s,1);

    C wood=lit({.30f,.16f,.09f});
    C trim=lit({.70f,.39f,.17f});

    // Reflection

    for(int i=0;i<7;i++){

        ellipse(
            0,-13-i*2,
            35-i*3,1.3f,
            wood,.22f
        );
    }

    // Water wake

    for(int i=0;i<3;i++){

        line(
            -60-i*11,-5-i*3,
            -36-i*8,-5-i*3,
            1,
            lit({.73f,.91f,.87f}),
            .45f
        );
    }

    poly(wood,{
        {-48,8},{43,8},
        {30,-7},{-30,-7}
    });

    poly(trim,{
        {-46,8},{42,8},
        {38,4},{-43,4}
    });

    line(-31,-3,30,-3,1.5f,trim);

    // Covered boat

    if(id%2==0){

        poly(
            lit({.71f,.56f,.28f}),
            {
                {-23,9},{18,9},
                {18,23},{-23,23}
            }
        );

        ellipse(
            -2,23,23,8,
            lit({.53f,.38f,.19f})
        );

        for(int i=0;i<7;i++){

            line(
                -20+i*6,25,
                -20+i*6,11,1,
                lit({.40f,.29f,.14f})
            );
        }

        rect(-12,10,9,12,wood);
    }

    // Sailing boat

    else{

        line(0,8,0,51,2.2f,wood);

        poly(
            lit({.95f,.85f,.60f}),
            {
                {2,49},{2,13},
                {31,13},{19,37}
            }
        );

        poly(
            lit({.73f,.67f,.45f}),
            {
                {2,49},{2,13},{13,13}
            }
        );
    }

    // Boatman

    ellipse(
        30,17,3.3f,3.8f,
        lit({.72f,.47f,.29f})
    );

    limb(
        30,14,28,6,3.6f,
        lit({.23f,.39f,.44f})
    );

    line(27,12,39,-7,1.6f,trim);

    // Night lantern

    if(day<.5f){

        gradEllipse(
            -24,15,13,13,
            {1,.75f,.28f},
            {1,.65f,.2f},
            .65f,0
        );
    }

    glPopMatrix();
}

// ==========================================
// FLYING BIRDS
// ==========================================

void birds(){

    for(int i=0;i<9;i++){

        int rank=i-4;

        float x=wrap(
            570-t*38,-710,710
        )-fabsf(float(rank))*22;

        float y=185
            -fabsf(float(rank))*12
            +4*sinf(t*2+i);

        float flap=5+6*sinf(
            t*8+i*.6f
        );

        C c=mix(
            {.55f,.64f,.69f},
            {.12f,.22f,.25f},
            day
        );

        line(x-9,y+flap,x,y,1.6f,c);
        line(x,y,x+9,y+flap,1.6f,c);
    }
}

// ==========================================
// RAIN AND FIREFLIES
// ==========================================

void weather(){

    if(rain){

        rect(
            -550,-325,1100,650,
            {.17f,.25f,.36f},.17f
        );

        for(int i=0;i<360;i++){

            float x=wrap(
                -550+1100*hash(i+114)-t*78,
                -570,570
            );

            float y=wrap(
                -325+650*hash(i+411)
                -t*(220+hash(i+7)*180),
                -340,340
            );

            line(
                x,y,x-5,y-16,1,
                {.75f,.86f,.96f},
                .23f+.24f*hash(i)
            );
        }

        // Rainwater ripples

        for(int i=0;i<23;i++){

            float x=-540+1080*hash(i+400);

            float y=-300+120*hash(i+224);

            float a=fmodf(
                t*1.4f+hash(i),1
            );

            col(
                {.75f,.90f,.91f},
                .30f*(1-a)
            );

            glBegin(GL_LINE_LOOP);

            for(int j=0;j<30;j++){

                float q=2*PI*j/30;

                glVertex2f(
                    x+12*a*cosf(q),
                    y+3*a*sinf(q)
                );
            }

            glEnd();
        }
    }

    // Fireflies

    if(day<.8f){

        for(int i=0;i<40;i++){

            float x=-525+1050*hash(i+500)
                +5*sinf(t+i);

            float y=-105+85*hash(i+911)
                +7*sinf(t*.8f+i);

            float a=(1-day)*(
                .45f+.55f*
                (.5f+.5f*sinf(t*2+i))
            );

            gradEllipse(
                x,y,7,7,
                {.98f,1,.45f},
                {.9f,1,.35f},
                a*.50f,0
            );

            ellipse(
                x,y,1.4f,1.4f,
                {1,1,.60f},a
            );
        }
    }
}

// ==========================================
// NEW WILDLIFE POSITIONS
// ==========================================

float crocX(){
    return wrap(-480+t*24,-640,640);
}

float monkeyX(){
    return 180+24*sinf(t*1.6f);
}

float monkeyY(){
    return 48+8*sinf(t*3.2f);
}

float birdX(){
    return wrap(570-t*38,-710,710);
}

float fishX0(){

    return wrap(
        -550+1100*hash(85)
        -t*(14+hash(2)*9),
        -570,570
    );
}

float fishY0(){

    return -278+47*hash(38)
        +3*sinf(t*1.6f);
}

float butterflyX(){
    return -210+56*sinf(t*.9f);
}

float butterflyY(){
    return -42+22*cosf(t*1.4f);
}

// ==========================================
// CROCODILE
// ==========================================

void crocodile(float x,float y){

    glPushMatrix();
    glTranslatef(x,y,0);

    C olive=lit({.30f,.39f,.16f});
    C dark=lit({.13f,.23f,.12f});
    C cream=lit({.78f,.76f,.42f});

    ellipse(0,-5,55,7,dark,.25f);

    gradEllipse(
        0,2,40,12,olive,dark
    );

    // Head and mouth

    poly(olive,{
        {30,6},{56,7},
        {75,2},{73,-5},{35,-5}
    });

    line(46,-1,73,-1,1.4f,dark);

    ellipse(47,7,6,4,olive);
    ellipse(49,7,2,2,cream);
    ellipse(50,7,1,1,dark);

    // Back scales

    for(int i=0;i<7;i++){

        float a=-31+i*9;

        poly(dark,{
            {a,8},{a+4,15},{a+8,8}
        });
    }

    // Tail animation

    float ax=-32;
    float ay=2;

    for(int i=1;i<=14;i++){

        float bx=-32-i*4.4f;

        float by=2+5*sinf(
            i*.4f+t*3
        );

        limb(
            ax,ay,bx,by,
            7-i*.43f,olive
        );

        ax=bx;
        ay=by;
    }

    // Legs

    for(int i=-1;i<=1;i+=2){

        limb(
            i*19,-4,
            i*19-8,-12,3,dark
        );

        limb(
            i*19-8,-12,
            i*19-2,-14,2,dark
        );
    }

    glPopMatrix();
}

// ==========================================
// ANIMATED MONKEY
// ==========================================

void monkey(){

    float x=monkeyX();
    float y=monkeyY();

    C fur=lit({.35f,.24f,.14f});
    C face=lit({.83f,.66f,.43f});
    C dark=lit({.12f,.09f,.07f});

    // Tree branch

    limb(155,74,225,74,4,fur);

    // Arms

    limb(x-4,y+12,x-13,74,2.6f,fur);

    limb(
        x+4,y+10,
        x+11,y+2,2.5f,fur
    );

    ellipse(x,y,9,13,fur);
    ellipse(x,y+15,8,8,fur);
    ellipse(x,y+14,6,5,face);

    ellipse(x-8,y+15,3,3,fur);
    ellipse(x+8,y+15,3,3,fur);

    ellipse(x-2,y+16,1,1,dark);
    ellipse(x+2,y+16,1,1,dark);

    limb(
        x-4,y-8,x-10,y-17,
        2.5f,fur
    );

    limb(
        x+4,y-8,x+10,y-15,
        2.5f,fur
    );

    // Curved tail

    float ax=x-6;
    float ay=y-6;

    for(int i=1;i<=12;i++){

        float a=i*.20f;

        float bx=x-6-14*sinf(a);

        float by=y-6-12*(1-cosf(a));

        limb(ax,ay,bx,by,1.6f,fur);

        ax=bx;
        ay=by;
    }
}

// ==========================================
// BUTTERFLIES
// ==========================================

void butterflies(){

    for(int i=0;i<8;i++){

        float x=butterflyX()+i*27;

        float y=butterflyY()
            +9*sinf(i+t);

        float w=2+5*fabsf(
            sinf(t*12+i)
        );

        C c=lit(
            i%2?
            C{1,.65f,.12f}:
            C{.73f,.48f,.94f}
        );

        ellipse(x-w*.7f,y+2,w,5,c);
        ellipse(x+w*.7f,y+2,w,5,c);

        ellipse(
            x-w*.5f,y-2,w*.7f,3,c
        );

        ellipse(
            x+w*.5f,y-2,w*.7f,3,c
        );

        ellipse(
            x,y,1,4,
            lit({.12f,.09f,.06f})
        );
    }
}

// ==========================================
// FOREST VILLAGE
// ==========================================

void hut(float x,float y,float s){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s,s,1);

    C wood=lit({.55f,.33f,.16f});
    C roof=lit({.36f,.23f,.13f});

    // House

    rect(-30,0,60,35,wood);

    poly(roof,{
        {-38,35},{0,62},{38,35}
    });

    // Door

    rect(
        -8,0,16,24,
        lit({.19f,.12f,.08f})
    );

    // Windows

    for(int i=-1;i<=1;i+=2){

        rect(
            i*19-5,15,10,11,
            lit({.88f,.72f,.36f})
        );

        line(
            i*19,15,i*19,26,1,wood
        );
    }

    for(int i=0;i<5;i++){

        line(
            -30,4+i*6,
            30,4+i*6,
            1,roof,.45f
        );
    }

    glPopMatrix();
}

void village(){

    hut(-405,-79,.86f);
    hut(-325,-82,.72f);
    hut(-255,-76,.88f);
}

// ==========================================
// FOREST WATCHTOWER
// ==========================================

void tower(){

    C wood=lit({.49f,.32f,.16f});
    C dark=lit({.27f,.20f,.12f});

    float x=310;
    float y=-83;

    // Support pillars

    for(int i=-1;i<=1;i+=2){

        limb(
            x+i*22,y,
            x+i*15,y+105,
            3,wood
        );
    }

    limb(
        x-21,y+8,
        x+16,y+88,2,dark
    );

    limb(
        x+21,y+8,
        x-16,y+88,2,dark
    );

    // Ladder

    for(int i=0;i<9;i++){

        line(
            x-12,y+10+i*10,
            x+12,y+10+i*10,
            2,wood
        );
    }

    rect(x-27,y+98,54,7,wood);

    for(int i=-1;i<=1;i+=2){

        rect(
            x+i*24,y+105,
            3,28,wood
        );
    }

    rect(x-26,y+116,52,3,wood);

    // Roof

    poly(dark,{
        {x-34,y+133},
        {x,y+155},
        {x+34,y+133}
    });
}

// ==========================================
// BOAT DOCK
// ==========================================

const float DOCK=385;

float dockY(){
    return shore(DOCK)-37;
}

void dock(){

    C wood=lit({.56f,.35f,.17f});

    for(int i=0;i<8;i++){

        rect(
            DOCK-17,
            shore(DOCK)-45+i*7,
            34,6,wood
        );
    }

    for(int i=-1;i<=1;i+=2){

        limb(
            DOCK+i*18,
            shore(DOCK)-50,
            DOCK+i*18,
            shore(DOCK)-15,
            2,wood
        );
    }
}

// ==========================================
// BANANA RANGER CHARACTER
// ==========================================

void banana(
    float x,float y,
    float s,int dir,bool walking
){

    glPushMatrix();

    glTranslatef(x,y,0);
    glScalef(s*dir,s,1);

    C yellow=lit({1,.78f,.08f});
    C gold=lit({.86f,.54f,.04f});
    C vest=lit({.16f,.30f,.36f});
    C dark=lit({.10f,.14f,.15f});
    C red=lit({.73f,.09f,.13f});
    C blue=lit({.29f,.56f,.76f});
    C pants=lit({.30f,.32f,.19f});

    // Shadow

    ellipse(0,0,12,3,dark,.3f);

    // Walking animation

    for(int i=-1;i<=1;i+=2){

        float step=walking?
            5*sinf(t*12)*i:0;

        limb(
            i*5,18,
            i*5+step*.5f,8,
            4,pants
        );

        limb(
            i*5+step*.5f,8,
            i*5+step,2,
            2.6f,yellow
        );

        ellipse(
            i*5+step+2,2,
            5,2.5f,dark
        );
    }

    // Banana body and head

    gradEllipse(
        0,33,11,22,
        yellow,gold
    );

    ellipse(1,48,9,13,yellow);

    limb(0,58,-2,65,2.8f,gold);

    rect(
        -5,64,6,4,
        lit({.38f,.22f,.10f})
    );

    limb(-6,55,-14,48,2.4f,yellow);
    limb(6,55,14,48,2.4f,yellow);

    // Face, goggles and hands

    for(int i=-1;i<=1;i+=2){

        ellipse(
            i*4.5f,51,
            4.5f,3.7f,dark
        );

        ellipse(
            i*4.5f,51,
            3.2f,2.7f,blue
        );

        ellipse(
            i*4,43,
            2.4f,3.2f,dark
        );

        ellipse(
            i*4+.6f,44,
            .7f,.8f,{1,1,1}
        );

        rect(
            i*8-2,21,4,16,vest
        );

        float a=walking?
            4*sinf(t*12)*i:0;

        limb(
            i*10,34,
            i*13+a,23,
            3,yellow
        );

        ellipse(
            i*13+a,22,
            3.6f,3.6f,dark
        );
    }

    // Mouth

    ellipse(0,38,3.2f,1.5f,dark);

    // Red scarf

    ellipse(0,34,11,3,red);

    poly(red,{
        {-8,33},{8,33},{2,24}
    });

    // Belt

    rect(-9,18,18,3,dark);
    rect(-2,18,4,3,blue);

    glPopMatrix();
}

// ==========================================
// GAME STATE
// ==========================================

enum Mode {
    WALK,
    BOAT,
    DRONE
};

Mode mode=WALK;
Mode returnMode=WALK;

float px=350;
float py=-112;

float bx=DOCK;
float by=-190;

float dx=350;
float dy=-112;

int facing=1;

int mask=0;
int score=0;
int best=0;

int menu=0;

bool inMenu=true;
bool help=false;
bool moving=false;
bool soundOn=true;

float moveTimer=0;
float noticeUntil=0;
float flashUntil=0;

std::string notice=
    "Explore and photograph eight wildlife subjects.";

const char* animalNames[]={

    "Royal Bengal Tiger",
    "Spotted Deer",
    "Crocodile",
    "Monkey",
    "Birds",
    "Butterfly",
    "Fish",
    "Snake"
};

V animals[8];

// ==========================================
// WILDLIFE TRACKING
// ==========================================

void locate(){

    animals[0]={deerX-160,-97};

    animals[1]={deerX,-95};

    animals[2]={
        crocX(),-204+tide
    };

    animals[3]={
        monkeyX(),monkeyY()+8
    };

    animals[4]={
        birdX(),185+4*sinf(t*2+4)
    };

    animals[5]={
        butterflyX(),
        butterflyY()+9*sinf(t)
    };

    animals[6]={
        fishX0(),fishY0()
    };

    animals[7]={
        snakeX+50,-279
    };
}

float distance2(
    float x,float y,
    float xx,float yy
){
    return (x-xx)*(x-xx)
        +(y-yy)*(y-yy);
}

float bound(float n,float lo,float hi){

    return std::max(
        lo,std::min(n,hi)
    );
}

void message(const std::string& s){

    notice=s;

    noticeUntil=t+4;
}

// ==========================================
// HIGH SCORE
// ==========================================

void saveBest(){

    std::ofstream f(
        "sundarban_highscore.txt"
    );

    if(f)
        f<<best;
}

// ==========================================
// WILDLIFE PHOTOGRAPHY MISSION
// ==========================================

void photo(float x,float y,bool click){

    locate();

    float cx=mode==DRONE?
        dx:(mode==BOAT?bx:px);

    float cy=mode==DRONE?
        dy:(mode==BOAT?by:py+26);

    int hit=-1;

    float nearest=click?
        42*42.f:100*100.f;

    for(int i=0;i<8;i++){

        V a=animals[i];

        if(a.x<-550||a.x>550)
            continue;

        if(
            distance2(cx,cy,a.x,a.y)>
            (mode==DRONE?
                100.f*100:270.f*270)
        )
            continue;

        float d=distance2(
            x,y,a.x,a.y
        );

        if(d<nearest){

            nearest=d;
            hit=i;
        }
    }

    if(hit<0){

        message(
            "No wildlife in range. Move closer."
        );

        return;
    }

    // Camera flash effect

    flashUntil=t+.15f;

    // Prevent duplicate scoring

    if(mask&(1<<hit)){

        message(
            std::string(animalNames[hit])
            +" already photographed."
        );

        return;
    }

    mask|=1<<hit;

    score+=100;

    if(score>best){

        best=score;

        saveBest();
    }

    if(mask==255){

        message(
            "MISSION COMPLETE! All 8 wildlife photos collected."
        );
    }

    else{

        message(
            std::string(animalNames[hit])
            +" photographed! +100"
        );
    }
}

// ==========================================
// PROCEDURAL NATURE SOUND
// WINDOWS AUDIO SYSTEM
// ==========================================

#ifdef _WIN32

using AudioFn=BOOL (WINAPI *)(
    LPCSTR,HMODULE,DWORD
);

AudioFn playAudio=0;

std::vector<unsigned char> wav[3];

void putLE(
    std::vector<unsigned char>& a,
    unsigned v,int n
){
    for(int i=0;i<n;i++){

        a.push_back(
            (v>>(8*i))&255
        );
    }
}

void tag(
    std::vector<unsigned char>& a,
    const char* s
){
    for(int i=0;i<4;i++)
        a.push_back(s[i]);
}

void buildAudio(int kind){

    auto& a=wav[kind];

    const int rate=11025;
    const int N=rate*8;

    // WAV file structure in memory

    tag(a,"RIFF");
    putLE(a,36+N*2,4);

    tag(a,"WAVE");
    tag(a,"fmt ");

    putLE(a,16,4);
    putLE(a,1,2);
    putLE(a,1,2);

    putLE(a,rate,4);
    putLE(a,rate*2,4);

    putLE(a,2,2);
    putLE(a,16,2);

    tag(a,"data");
    putLE(a,N*2,4);

    float low=0;
    float rumble=0;

    for(int i=0;i<N;i++){

        float sec=float(i)/rate;

        float n=hash(
            i+kind*17001
        )*2-1;

        low=.96f*low+.04f*n;

        rumble=.996f*rumble+.004f*n;

        float chirp=fmodf(sec,2.7f);

        float bird=chirp<.35f?

            sinf(
                2*PI*(
                    1200*chirp
                    +800*chirp*chirp
                )
            )*sinf(PI*chirp/.35f):0;

        // River ambience

        float v=low*(
            .16f+.12f*sinf(sec*PI/2)
        );

        if(kind==0){

            v+=bird*.09f;
        }

        else{

            v+=n*.07f;
        }

        // Thunder sound

        if(kind==2){

            v+=rumble*.8f

                +sinf(2*PI*41*sec)
                *.08f

                *std::max(
                    0.f,sinf(sec*PI/4)
                );
        }

        float fade=std::min(
            1.f,
            std::min(
                i/300.f,
                (N-1-i)/300.f
            )
        );

        short sample=(short)(
            bound(v,-1,1)*fade*28000
        );

        putLE(
            a,(unsigned short)sample,2
        );
    }
}

void audioInit(){

    HMODULE lib=LoadLibraryA("winmm.dll");

    if(lib){

        playAudio=(AudioFn)GetProcAddress(
            lib,"PlaySoundA"
        );
    }

    for(int i=0;i<3;i++)
        buildAudio(i);
}

void audioRefresh(){

    if(!playAudio)
        return;

    playAudio(0,0,0);

    if(soundOn&&!inMenu&&!paused&&!help){

        int k=weatherMode==2?
            2:weatherMode==1?1:0;

        playAudio(
            (LPCSTR)wav[k].data(),
            0,
            0x0001|0x0002|0x0004|0x0008
        );
    }
}

#else

void audioInit(){}
void audioRefresh(){}

#endif

// ==========================================
// SAVE GAME
// ==========================================

void saveGame(){

    std::ofstream f(
        "sundarban_save.txt"
    );

    if(!f){

        message("Save failed.");

        return;
    }

    f<<"SUNDARBAN3 "

        <<mask<<' '
        <<int(mode)<<' '
        <<int(returnMode)<<' '

        <<px<<' '
        <<py<<' '

        <<bx<<' '
        <<by<<' '

        <<dx<<' '
        <<dy<<' '

        <<hour<<' '
        <<t<<' '

        <<deerX<<' '
        <<snakeX<<' '

        <<weatherMode<<' '
        <<autoDay<<' '
        <<facing<<'\n';

    message(
        f?"Game saved!":"Save failed."
    );
}

// ==========================================
// LOAD GAME
// ==========================================

void loadGame(){

    std::ifstream f(
        "sundarban_save.txt"
    );

    std::string tagName;

    int m,md,ret,w,aut,face;

    float a,b,c,d,e,g,h,tm,dr,sn;

    if(
        !(f>>tagName
            >>m>>md>>ret
            >>a>>b>>c>>d
            >>e>>g>>h>>tm
            >>dr>>sn>>w>>aut>>face)

        ||tagName!="SUNDARBAN3"

        ||m<0||m>255
        ||md<0||md>2
        ||ret<0||ret>1

        ||w<0||w>3
        ||aut<0||aut>1

        ||tm<0||tm>1e7f
        ||!std::isfinite(tm)
    ){

        message("No valid saved game.");

        return;
    }

    float vals[]={
        a,b,c,d,e,g,h,dr,sn
    };

    for(float v:vals){

        if(!std::isfinite(v)){

            message("Invalid save.");

            return;
        }
    }

    mask=m;
    score=0;

    for(int i=0;i<8;i++){

        if(mask&(1<<i))
            score+=100;
    }

    best=std::max(best,score);

    saveBest();

    mode=(Mode)md;

    returnMode=(Mode)ret;

    t=tm;

    tide=10*sinf(t*.08f);

    px=bound(a,-510,510);

    py=bound(
        b,shore(px)+12,-77
    );

    bx=bound(c,-500,500);

    by=bound(
        d,-280,shore(bx)-35
    );

    dx=bound(e,-530,530);

    dy=bound(g,-300,260);

    hour=wrap(h,0,24);

    deerX=wrap(dr,-740,760);

    snakeX=wrap(sn,-680,570);

    weatherMode=w;

    rain=w==1||w==2;

    autoDay=aut!=0;

    facing=face<0?-1:1;

    inMenu=false;
    help=false;
    paused=false;

    flashUntil=0;
    moveTimer=0;
    moving=false;

    message("Saved game loaded.");

    audioRefresh();
}

// ==========================================
// NEW GAME
// ==========================================

void newGame(){

    mask=score=0;

    mode=returnMode=WALK;

    px=350;
    py=-112;

    bx=DOCK;
    by=-190;

    dx=350;
    dy=-112;

    t=0;
    tide=0;

    hour=9;
    day=1;

    deerX=-220;
    snakeX=-280;

    weatherMode=0;

    rain=false;
    autoDay=false;
    paused=false;

    inMenu=false;
    help=false;

    facing=1;

    moveTimer=flashUntil=0;

    moving=false;

    message(
        "Photograph 8 wildlife subjects. Use G for drone."
    );

    audioRefresh();
}

// ==========================================
// TOP-DOWN DRONE CAMERA
// ==========================================

void overhead(){

    // Forest terrain

    rect(
        -550,-325,1100,650,
        lit({.24f,.43f,.23f})
    );

    // River

    glBegin(GL_QUAD_STRIP);

    for(int i=0;i<=110;i++){

        float x=-550+i*10;

        col(lit({.12f,.40f,.46f}));

        glVertex2f(x,-325);

        col(lit({.38f,.64f,.60f}));

        glVertex2f(x,shore(x));
    }

    glEnd();

    // Forest from above

    for(int i=0;i<160;i++){

        float x=-540+1080*hash(i+233);

        float y=-45+300*hash(i+77);

        ellipse(
            x,y,
            10+8*hash(i),
            7+7*hash(i),
            lit({.09f,.28f,.17f})
        );

        ellipse(
            x-2,y+2,7,5,
            lit({.29f,.48f,.23f})
        );
    }

    // Village

    for(int i=0;i<3;i++){

        rect(
            -425+i*75,-90,
            42,26,
            lit({.55f,.33f,.16f})
        );
    }

    // Watchtower

    rect(
        294,-95,28,28,
        lit({.73f,.58f,.31f})
    );

    dock();

    // Boat marker

    ellipse(
        bx,by,14,6,
        lit({.58f,.34f,.16f})
    );

    // Character marker

    ellipse(
        px,py,5,5,
        {1,.79f,.1f}
    );

    // Wildlife markers

    locate();

    for(int i=0;i<8;i++){

        V a=animals[i];

        if(a.x<-550||a.x>550)
            continue;

        ellipse(
            a.x,a.y,6,6,

            (mask&(1<<i))?

            C{.3f,.9f,.45f}:

            C{1,.74f,.22f}
        );

        col({1,1,1});

        text(
            a.x+9,a.y+4,
            animalNames[i]
        );
    }

    // Player drone

    ellipse(
        dx,dy,9,9,
        {.1f,.85f,1},.85f
    );

    for(int i=-1;i<=1;i+=2){

        for(int j=-1;j<=1;j+=2){

            line(
                dx,dy,
                dx+i*13,dy+j*13,
                2,{.1f,.85f,1}
            );

            ellipse(
                dx+i*13,dy+j*13,
                5,5,
                {.12f,.22f,.24f}
            );
        }
    }

    // Photography crosshair

    line(
        dx-20,dy,
        dx+20,dy,
        1,{1,1,1}
    );

    line(
        dx,dy-20,
        dx,dy+20,
        1,{1,1,1}
    );
}

// ==========================================
// PROFESSIONAL HUD COLORS
// ==========================================

C panel={.035f,.105f,.13f};
C white={.94f,.96f,.90f};
C gold={1,.8f,.35f};

void label(
    float x,float y,
    const std::string& s,
    C c=white,
    void* font=GLUT_BITMAP_HELVETICA_12
){
    col(c);

    text(
        x,y,s.c_str(),font
    );
}

// ==========================================
// MINI MAP AND WILDLIFE RADAR
// ==========================================

void minimap(){

    rect(
        340,201,195,109,
        panel,.9f
    );

    label(
        350,294,
        "WILDLIFE RADAR",gold
    );

    rect(
        350,212,175,70,
        {.17f,.36f,.23f}
    );

    rect(
        350,212,175,23,
        {.15f,.46f,.53f}
    );

    locate();

    for(int i=0;i<8;i++){

        V a=animals[i];

        if(a.x>=-550&&a.x<=550){

            ellipse(
                350+(a.x+550)/1100*175,

                212+(a.y+325)/650*70,

                2.6f,2.6f,

                (mask&(1<<i))?

                C{.35f,1,.5f}:gold
            );
        }
    }

    float x=mode==DRONE?
        dx:mode==BOAT?bx:px;

    float y=mode==DRONE?
        dy:mode==BOAT?by:py;

    ellipse(
        350+(x+550)/1100*175,
        212+(y+325)/650*70,

        3.5f,3.5f,

        {.1f,.9f,1}
    );
}

// ==========================================
// GAME HUD
// ==========================================

void hud(){

    if(!showHUD)
        return;

    rect(
        -535,248,350,62,
        panel,.91f
    );

    rect(
        -535,248,4,62,gold
    );

    label(
        -520,283,
        "SUNDARBAN ADVENTURE 3.0",
        gold,
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    char b[160];

    int count=score/100;

    std::snprintf(
        b,sizeof b,
        "Photos %d/8 | Score %d | Best %d",
        count,score,best
    );

    label(-520,263,b);

    minimap();

    // Bottom panel

    rect(
        -535,-314,
        1070,48,
        panel,.88f
    );

    std::snprintf(
        b,sizeof b,

        "%s | %02d:%02d | %s | Tide %+.0f | Sound %s",

        mode==WALK?
        "WALK":mode==BOAT?
        "BOAT":"DRONE",

        int(hour),

        int((hour-int(hour))*60),

        weatherMode==0?
        "CLEAR":weatherMode==1?
        "RAIN":weatherMode==2?
        "STORM":"FOG",

        tide,

        soundOn?"ON":"OFF"
    );

    label(-520,-280,b,gold);

    label(
        -520,-301,

        "Arrows Move | B Boat | G Drone | Space Photo | M Menu | K Save | I Help"
    );

    // Notifications

    if(t<noticeUntil){

        rect(
            -260,213,520,25,
            panel,.9f
        );

        label(
            -250,222,
            notice,gold
        );
    }

    if(paused){

        label(
            -45,0,
            "PAUSED",
            gold,
            GLUT_BITMAP_TIMES_ROMAN_24
        );
    }

    // Mission victory

    if(mask==255){

        label(
            -125,185,
            "ALL 8 PHOTOS COMPLETE!",
            gold,
            GLUT_BITMAP_TIMES_ROMAN_24
        );
    }
}

// ==========================================
// PROFESSIONAL MAIN MENU
// ==========================================

const char* menuItems[]={

    "NEW ADVENTURE",
    "LOAD SAVED GAME",
    "RESUME",
    "CONTROLS",
    "EXIT"
};

void overlay(){

    rect(
        -550,-325,1100,650,
        {.02f,.06f,.08f},.53f
    );

    rect(
        -280,-245,560,490,
        panel,.98f
    );

    rect(
        -280,238,560,7,gold
    );

    label(
        -170,192,
        "SUNDARBAN ADVENTURE 3.0",
        gold,
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    // Instructions screen

    if(help){

        const char* rows[]={

            "Arrow keys: walk, steer boat or fly drone",

            "B: board / leave boat near the dock on right",

            "G: enter / exit overhead drone camera",

            "Space: photo near your position",

            "Left mouse: photo selected wildlife in range",

            "D / N: day / night | 1 / 2: sunrise / sunset",

            "A: automatic day-night | R: rain | T: storm",

            "F: fog | U: sound | P: pause | H: hide HUD",

            "K: save game | M or Esc: menu",

            "Photograph 8 different subjects for 800 points",

            "I or Esc: return"
        };

        for(int i=0;i<11;i++){

            label(
                -246,146-i*28,
                rows[i]
            );
        }

        return;
    }

    // Menu buttons

    for(int i=0;i<5;i++){

        float y=117-i*56;

        rect(
            -220,y,440,40,

            i==menu?

            gold:C{.12f,.25f,.26f}
        );

        label(
            -195,y+15,

            menuItems[i],

            i==menu?panel:white
        );
    }

    label(
        -170,-202,
        "UP / DOWN to select | ENTER to confirm"
    );

    if(t<noticeUntil){

        label(
            -250,-228,
            notice,gold
        );
    }
}

// ==========================================
// THUNDERSTORM AND FOG
// ==========================================

void extraWeather(){

    // Fog effect

    if(weatherMode==3){

        for(int i=0;i<10;i++){

            gradEllipse(

                -480+i*110
                +20*sinf(t*.4f+i),

                -20+i%3*55,

                180,45,

                {.83f,.87f,.86f},

                {.83f,.87f,.86f},

                .25f,0
            );
        }

        rect(
            -550,-325,1100,650,
            {.76f,.82f,.82f},.20f
        );
    }

    // Lightning effect

    if(
        weatherMode==2
        &&fmodf(t,9.f)<.17f
    ){

        C c={.9f,.96f,1};

        line(120,325,80,240,3,c);
        line(80,240,110,245,3,c);
        line(110,245,55,155,3,c);

        rect(
            -550,-325,1100,650,
            c,.18f
        );
    }
}

// ==========================================
// MAIN DISPLAY
// ==========================================

void display(){

    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Drone exploration view

    if(mode==DRONE){

        overhead();
    }

    else{

        // Sky and forest

        sky();

        cloud(
            wrap(40-t*12,-680,650),
            253,1.1f
        );

        cloud(
            wrap(430-t*8,-680,650),
            283,.86f
        );

        cloud(
            wrap(-280-t*10,-680,650),
            210,.7f
        );

        birds();

        river();

        bank();

        village();

        tower();

        dock();

        // Fish

        for(int i=0;i<10;i++){

            int dir=i%2?1:-1;

            fish(

                wrap(

                    -550+1100*hash(i+85)

                    +dir*t*
                    (14+hash(i+2)*9),

                    -570,570
                ),

                -278+47*hash(i+38)

                +3*sinf(t*1.6f+i),

                .8f+hash(i+64)*.7f,

                dir,i
            );
        }

        // Snake and crocodile

        snake(snakeX,-279);

        crocodile(
            crocX(),-204+tide
        );

        // Four automatically moving boats

        for(int i=0;i<4;i++){

            boat(

                wrap(
                    540-i*230
                    -t*(22+i*4),

                    -650,650
                ),

                -196-i*23+tide*.4f,

                .72f+i*.14f,

                i
            );
        }

        // Player-controlled boat

        boat(bx,by,.95f,0);

        // Tiger and deer

        tiger(
            deerX-160,-111,1
        );

        deer(
            deerX,-110,.99f,0
        );

        deer(
            deerX+64,-105,.87f,1.2f
        );

        deer(
            deerX+124,-114,1.04f,2.7f
        );

        monkey();

        butterflies();

        // Controllable Banana Ranger

        if(mode==WALK){

            banana(
                px,py,.8f,
                facing,moving
            );
        }

        else{

            banana(
                bx-28,by+8,.52f,
                facing,false
            );
        }

        // Environmental effects

        weather();

        extraWeather();
    }

    // Camera flash

    if(t<flashUntil){

        rect(
            -550,-325,1100,650,
            {1,1,1},.55f
        );
    }

    hud();

    if(inMenu||help){

        overlay();
    }

    glutSwapBuffers();
}

// ==========================================
// BOARD AND LEAVE BOAT
// ==========================================

void board(){

    if(mode==DRONE){

        message(
            "Exit drone mode first."
        );

        return;
    }

    if(mode==WALK){

        if(

            fabsf(px-DOCK)<45

            &&fabsf(bx-DOCK)<48

            &&fabsf(by-dockY())<35
        ){

            mode=BOAT;

            message(
                "Boat boarded. Arrow keys steer."
            );
        }

        else{

            message(
                "Go to the dock on the right; boat must be at dock."
            );
        }
    }

    else{

        if(

            fabsf(bx-DOCK)<45

            &&fabsf(by-dockY())<30
        ){

            mode=WALK;

            px=DOCK-20;
            py=-112;

            bx=DOCK;
            by=dockY();

            message(
                "Back on land."
            );
        }

        else{

            message(
                "Return boat to the dock first."
            );
        }
    }
}

// ==========================================
// DRONE CAMERA TOGGLE
// ==========================================

void droneToggle(){

    if(mode==DRONE){

        mode=returnMode;

        message(
            "Returned from drone camera."
        );
    }

    else{

        returnMode=mode;

        dx=mode==BOAT?bx:px;

        dy=mode==BOAT?by:py;

        mode=DRONE;

        message(
            "Drone view: arrows move, Space takes nearby photo."
        );
    }
}

// ==========================================
// KEYBOARD CONTROLS
// ==========================================

void key(unsigned char k,int,int){

    if(k>='A'&&k<='Z')
        k+=32;

    // Help screen

    if(help){

        if(
            k=='i'||k==27||k=='m'
        ){

            help=false;

            audioRefresh();
        }

        return;
    }

    // Main menu controls

    if(inMenu){

        if(k==13){

            switch(menu){

                case 0:

                    newGame();

                    break;

                case 1:

                    loadGame();

                    break;

                case 2:

                    inMenu=false;

                    audioRefresh();

                    break;

                case 3:

                    help=true;

                    break;

                case 4:

                    std::exit(0);
            }
        }

        else if(k=='m'||k==27){

            inMenu=false;

            audioRefresh();
        }

        return;
    }

    switch(k){

        // Main menu

        case 'm':

        case 27:

            inMenu=true;

            menu=2;

            audioRefresh();

            break;

        // Instructions

        case 'i':

            help=true;

            audioRefresh();

            break;

        // Pause

        case 'p':

            paused=!paused;

            audioRefresh();

            break;

        // Hide HUD

        case 'h':

            showHUD=!showHUD;

            break;

        // Sound

        case 'u':

            soundOn=!soundOn;

            audioRefresh();

            break;

        // Save

        case 'k':

            saveGame();

            break;

        default:

            if(paused)
                return;

            switch(k){

                // Day mode

                case 'd':

                    hour=12;

                    autoDay=false;

                    break;

                // Night mode

                case 'n':

                    hour=0;

                    autoDay=false;

                    break;

                // Sunrise

                case '1':

                    hour=6.7f;

                    autoDay=false;

                    break;

                // Sunset

                case '2':

                    hour=17.3f;

                    autoDay=false;

                    break;

                // Automatic day-night cycle

                case 'a':

                    autoDay=!autoDay;

                    break;

                // Rain

                case 'r':

                    weatherMode=
                        weatherMode==1?0:1;

                    break;

                // Thunderstorm

                case 't':

                    weatherMode=
                        weatherMode==2?0:2;

                    break;

                // Fog

                case 'f':

                    weatherMode=
                        weatherMode==3?0:3;

                    break;

                // Manual boat

                case 'b':

                    board();

                    break;

                // Drone exploration

                case 'g':

                    droneToggle();

                    break;

                // Take wildlife photo

                case ' ':

                    photo(

                        mode==DRONE?
                        dx:mode==BOAT?
                        bx:px,

                        mode==DRONE?
                        dy:mode==BOAT?
                        by:py+26,

                        false
                    );

                    break;
            }

            rain=
                weatherMode==1
                ||weatherMode==2;

            if(
                k=='r'||k=='t'||k=='f'
            ){

                audioRefresh();
            }

            break;
    }

    glutPostRedisplay();
}

// ==========================================
// ARROW KEY MOVEMENT
// ==========================================

void special(int k,int,int){

    if(help)
        return;

    // Menu navigation

    if(inMenu){

        if(k==GLUT_KEY_UP){

            menu=(menu+4)%5;
        }

        if(k==GLUT_KEY_DOWN){

            menu=(menu+1)%5;
        }

        return;
    }

    if(paused)
        return;

    float x=0;
    float y=0;

    if(k==GLUT_KEY_LEFT)
        x=-1;

    if(k==GLUT_KEY_RIGHT)
        x=1;

    if(k==GLUT_KEY_UP)
        y=1;

    if(k==GLUT_KEY_DOWN)
        y=-1;

    if(x==0&&y==0)
        return;

    if(x!=0){

        facing=x>0?1:-1;
    }

    // Character walking

    if(mode==WALK){

        px=bound(
            px+x*12,-510,510
        );

        py=bound(
            py+y*8,
            shore(px)+12,
            -77
        );

        moving=true;

        moveTimer=t+.22f;
    }

    // Boat driving

    else if(mode==BOAT){

        bx=bound(
            bx+x*16,-500,500
        );

        by=bound(
            by+y*12,
            -280,
            shore(bx)-35
        );
    }

    // Drone flying

    else{

        dx=bound(
            dx+x*20,-530,530
        );

        dy=bound(
            dy+y*20,-300,260
        );
    }

    glutPostRedisplay();
}

// ==========================================
// MOUSE PHOTOGRAPHY
// ==========================================

int vw=1100;
int vh=650;

int ox=0;
int oy=0;

int winH=650;

void mouse(
    int button,int state,
    int x,int y
){

    if(

        button!=GLUT_LEFT_BUTTON

        ||state!=GLUT_DOWN

        ||inMenu||help||paused
    ){

        return;
    }

    float xx=(x-ox)*1100.f/vw-550;

    float yy=
        (winH-y-oy)*650.f/vh-325;

    if(

        xx>=-550&&xx<=550

        &&yy>=-325&&yy<=325
    ){

        photo(xx,yy,true);
    }
}

// ==========================================
// WINDOW RESIZE
// ==========================================

void reshape(int w,int h){

    w=std::max(1,w);

    h=std::max(1,h);

    winH=h;

    float s=std::min(
        w/W,h/H
    );

    vw=std::max(
        1,int(W*s)
    );

    vh=std::max(
        1,int(H*s)
    );

    ox=(w-vw)/2;

    oy=(h-vh)/2;

    glViewport(
        ox,oy,vw,vh
    );

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    glOrtho(
        -550,550,
        -325,325,
        -1,1
    );

    glMatrixMode(GL_MODELVIEW);
}

// ==========================================
// GAME UPDATE AND ANIMATION
// ==========================================

void update(int){

    int now=glutGet(
        GLUT_ELAPSED_TIME
    );

    float dt=bound(
        (now-lastTime)*.001f,
        0,.05f
    );

    lastTime=now;

    if(!paused&&!inMenu&&!help){

        t+=dt;

        // Automatic time cycle

        if(autoDay){

            hour=wrap(
                hour+dt*.25f,
                0,24
            );
        }

        // Environmental lighting

        day=bound(

            .15f+1.1f*sinf(
                (hour-6)*PI/12
            ),

            0,1
        );

        // River tide

        tide=10*sinf(t*.08f);

        // Deer and tiger chase

        deerX=wrap(
            deerX+dt*100,
            -740,760
        );

        // Snake swimming

        snakeX=wrap(
            snakeX+dt*58,
            -680,570
        );

        // Keep character on land

        py=bound(
            py,shore(px)+12,-77
        );

        // Keep boat in water

        by=bound(
            by,-280,shore(bx)-35
        );

        if(t>moveTimer){

            moving=false;
        }
    }

    glutPostRedisplay();

    glutTimerFunc(
        16,update,0
    );
}

// ==========================================
// MAIN FUNCTION
// ==========================================

int main(int argc,char** argv){

    // Load saved high score

    std::ifstream f(
        "sundarban_highscore.txt"
    );

    if(
        !(f>>best)
        ||best<0||best>800
    ){

        best=0;
    }

    glutInit(&argc,argv);

    // Double buffering

    glutInitDisplayMode(
        GLUT_DOUBLE|GLUT_RGB
    );

    glutInitWindowSize(
        1100,650
    );

    glutCreateWindow(
        "Sundarban Adventure 3.0"
    );

    glClearColor(
        .025f,.05f,.07f,1
    );

    // Alpha blending

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    // Smooth graphics

    glEnable(GL_LINE_SMOOTH);

    glHint(
        GL_LINE_SMOOTH_HINT,
        GL_NICEST
    );

    // Nature audio

    audioInit();

    // Register callbacks

    glutDisplayFunc(display);

    glutReshapeFunc(reshape);

    glutKeyboardFunc(key);

    glutSpecialFunc(special);

    glutMouseFunc(mouse);

    // Animation timer

    lastTime=glutGet(
        GLUT_ELAPSED_TIME
    );

    glutTimerFunc(
        16,update,0
    );

    // Main game loop

    glutMainLoop();

    return 0;
}
