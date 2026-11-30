// PART 1 - Campus geometry
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <cstring>

const float PI = 3.14159265f;
const float DEG = PI / 180.0f;

struct Color {
    float r, g, b;
};

const Color grass = {0.30f, 0.53f, 0.16f};
const Color hedge = {0.16f, 0.36f, 0.12f};
const Color stone = {0.74f, 0.73f, 0.68f};
const Color ivory = {0.88f, 0.88f, 0.84f};
const Color metal = {0.33f, 0.37f, 0.37f};
const Color glass = {0.20f, 0.37f, 0.44f};
const Color wood  = {0.43f, 0.24f, 0.14f};
const Color teal  = {0.10f, 0.63f, 0.72f};

int winW = 1100, winH = 700;
int lastTick=0;
GLuint campusList = 0;

float clampValue(float n, float low, float high) {
    return std::max(low, std::min(n, high));
}

void paint(Color c) {
    glColor3f(c.r, c.g, c.b);
}

void box(float x, float y, float z,
         float w, float h, float d, Color c) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(w, h, d);
    paint(c);
    glutSolidCube(1);
    glPopMatrix();
}

void oval(float x, float y, float z,
          float rx, float ry, float rz, Color c) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(rx, ry, rz);
    paint(c);
    glutSolidSphere(1, 16, 10);
    glPopMatrix();
}

// An open-ended cylinder between two 3D points.
void rod(float ax, float ay, float az, float bx, float by, float bz,
         float radius, Color c, int sides = 10) {
    float dx = bx-ax, dy = by-ay, dz = bz-az;
    float length = std::sqrt(dx*dx + dy*dy + dz*dz);
    if (length < 0.0001f) return;

    glPushMatrix();
    glTranslatef(ax, ay, az);
    float horizontal = std::sqrt(dx*dx + dz*dz);
    if (horizontal > 0.0001f)
        glRotatef(std::acos(clampValue(dy/length,-1,1))/DEG,
                  dz, 0, -dx);
    else if (dy < 0)
        glRotatef(180, 1, 0, 0);

    paint(c);
    glBegin(GL_QUAD_STRIP);
    for (int i=0; i<=sides; ++i) {
        float a = 2*PI*i/sides;
        float u = std::cos(a), v = std::sin(a);
        glNormal3f(u, 0, v);
        glVertex3f(radius*u, 0, radius*v);
        glVertex3f(radius*u, length, radius*v);
    }
    glEnd();
    glPopMatrix();
}

void bench(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x,0,z);
    glRotatef(angle,0,1,0);
    for (int i=0; i<4; ++i)
        box(0,0.85f,-0.45f+i*0.30f, 4.8f,0.15f,0.24f,wood);
    for (int i=-1; i<=1; i+=2)
        box(i*1.75f,0.42f,0, 0.20f,0.84f,1.05f,metal);
    glPopMatrix();
}

void palm(float x, float z, float height, float rotation) {
    glPushMatrix();
    glTranslatef(x,0,z);
    glRotatef(rotation,0,1,0);
    float s = height/10.0f;
    glScalef(s,s,s);
    rod(0,0,0, 0.35f,10,0, 0.31f,stone);
    for (int j=0; j<10; ++j) {
        glPushMatrix();
        glTranslatef(0.35f,10,0);
        glRotatef(j*36.0f,0,1,0);
        Color leaf = {0.18f+0.035f*(j%3),0.40f+0.045f*(j%4),0.11f};
        for (int k=0; k<8; ++k) {
            float t=k/8.0f, next=(k+1)/8.0f;
            float y=2.2f*std::sin(PI*t)-2.8f*t*t;
            float ny=2.2f*std::sin(PI*next)-2.8f*next*next;
            rod(t*5,y,0, next*5,ny,0,0.055f,leaf,5);
            float spread=0.18f+0.65f*std::sin(PI*t);
            paint(leaf);
            glBegin(GL_TRIANGLES);
            glNormal3f(0,1,0);
            for (int side=-1; side<=1; side+=2) {
                glVertex3f(t*5,y,0);
                glVertex3f(next*5,ny,0);
                glVertex3f(next*5+0.45f,ny-0.55f,side*spread);
            }
            glEnd();
        }
        glPopMatrix();
    }
    glPopMatrix();
}




// ===== Reference-inspired procedural architecture (no external textures) =====
const Color brick={.57f,.28f,.17f}, greenRoof={.15f,.46f,.33f}, white={.95f,.96f,.93f};
const Color blue={.025f,.23f,.60f}, dark={.16f,.20f,.22f}, asphalt={.29f,.30f,.31f};
const Color glassBlue={.17f,.42f,.56f}, red={.66f,.12f,.12f};
float rnd(int i) { unsigned int n=(unsigned int)i*747796405u+2891336453u; n=((n>>((n>>28)+4))^n)*277803737u; return float((n>>22)^n)/4294967295.0f; }
void lineGround(float x,float z,float X,float Z,float w,Color c,float y=.11f) {
    float dx=X-x,dz=Z-z,l=std::sqrt(dx*dx+dz*dz); if(l<.001f)return;
    float a=-dz/l*w/2,b=dx/l*w/2;paint(c);glBegin(GL_QUADS);glNormal3f(0,1,0);
    glVertex3f(x+a,y,z+b);glVertex3f(X+a,y,Z+b);glVertex3f(X-a,y,Z-b);glVertex3f(x-a,y,z-b);glEnd();
}
void ring(float x,float z,float r,float w,Color c,float y=.12f) {
    for(int i=0;i<80;++i){float a=i*2*PI/80,b=(i+1)*2*PI/80;lineGround(x+r*std::cos(a),z+r*std::sin(a),x+r*std::cos(b),z+r*std::sin(b),w,c,y);}
}
void tree(float x,float z,float h,int seed) {
    rod(x,0,z,x,h*.72f,z,.22f,wood,8);
    for(int k=0;k<7;++k){float a=k*2.4f;float r=h*(.12f+.045f*rnd(seed+k));Color c={.12f+.07f*rnd(seed+k),.34f+.17f*rnd(seed+k+31),.09f};oval(x+std::cos(a)*r,h*(.72f+.16f*rnd(seed+k+15)),z+std::sin(a)*r,r*1.6f,h*.23f,r*1.5f,c);}
}
void planter(float x,float z,float w,float d){box(x,.25f,z,w,.5f,d,brick);box(x,.53f,z,w-.3f,.12f,d-.3f,hedge);for(int i=0;i<int(w/2);++i)oval(x-w/2+1+i*2,.8f,z,1,.55f,d*.43f,hedge);}
void lamp(float x,float z){rod(x,0,z,x,6,z,.10f,dark);rod(x,6,z,x+.8f,6.3f,z,.08f,dark);box(x+.8f,6.22f,z,.65f,.15f,.30f,white);}
void pavement(float x,float z,float w,float d){box(x,.015f,z,w,.08f,d,stone);for(float i=-w/2+1;i<w/2;i+=2)lineGround(x+i,z-d/2,x+i,z+d/2,.035f,metal,.065f);for(float i=-d/2+1;i<d/2;i+=2)lineGround(x-w/2,z+i,x+w/2,z+i,.035f,metal,.065f);}
void car(float x,float z,float angle,int seed){glPushMatrix();glTranslatef(x,0,z);glRotatef(angle,0,1,0);Color c={.2f+.55f*rnd(seed),.2f+.55f*rnd(seed+1),.2f+.55f*rnd(seed+2)};box(0,.66f,0,1.75f,.6f,4.1f,c);box(0,1.17f,-.10f,1.55f,.55f,2.05f,glassBlue);box(0,1.49f,-.10f,1.5f,.10f,1.85f,c);for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)oval(a*.88f,.39f,b*1.25f,.20f,.37f,.37f,dark);for(int a=-1;a<=1;a+=2){box(a*.55f,.73f,-2.07f,.45f,.19f,.08f,white);box(a*.55f,.73f,2.07f,.45f,.19f,.08f,red);}glPopMatrix();}
void parking(){box(-24,.025f,-91,58,.08f,27,asphalt);for(int j=0;j<2;++j)for(int i=0;i<11;++i){float x=-49+i*5,z=-99+j*16;lineGround(x-2.4f,z-3,x-2.4f,z+3,.09f,white);if(rnd(i+j*50)>.17f)car(x,z,j*180,i+j*20);}for(int i=0;i<5;++i)lamp(-49+i*11,-91);}
// Red-brick academic wings with window frames and continuous covered verandas.
// PART 2 - Campus geometry
void brickWing(float x,float z,float w,float d,int floors,float angle){
    glPushMatrix();glTranslatef(x,0,z);glRotatef(angle,0,1,0);float h=floors*4.2f;
    box(0,h/2,0,w,h,d,brick);box(0,h+.18f,0,w+.8f,.36f,d+.8f,greenRoof);
    for(int f=0;f<floors;++f){float y=f*4.2f+2.2f;box(0,f*4.2f+.12f,0,w+.15f,.25f,d+.15f,ivory);
      for(int side=-1;side<=1;side+=2){float zz=side*(d/2+.08f);int n=int(w/3.4f);for(int i=0;i<n;++i){float xx=-w/2+1.7f+i*(w-3.4f)/std::max(1,n-1);box(xx,y,zz,2.6f,2.15f,.14f,ivory);box(xx,y,zz+side*.09f,2.35f,1.90f,.10f,glassBlue);box(xx,y,zz+side*.16f,.09f,1.95f,.10f,ivory);box(xx,y+.2f,zz+side*.16f,2.35f,.08f,.10f,ivory);}}
      for(int side=-1;side<=1;side+=2){float xx=side*(w/2+.07f);int n=int(d/3.3f);for(int i=0;i<n;++i){float zz=-d/2+1.7f+i*3.3f;box(xx,y,zz,.13f,2.15f,2.45f,ivory);box(xx+side*.08f,y,zz,.10f,1.9f,2.20f,glassBlue);}}
    }
    for(int s=-1;s<=1;s+=2){box(0,3.45f,s*(d/2+2),w+.5f,.28f,4.4f,stone);for(float xx=-w/2;xx<=w/2+.01f;xx+=4)rod(xx,0,s*(d/2+3.7f),xx,3.45f,s*(d/2+3.7f),.10f,metal);}
    for(int i=0;i<8;++i)box(-w/2+.2f+i*w/8,h+.35f,0,.10f,.10f,d,ivory);
    glPopMatrix();
}
void courtyardWing(){
    brickWing(-73,-21,45,12,2,90);brickWing(-42,-21,45,12,2,90);brickWing(-57,-47,43,11,4,0);
    box(-55,9,-40,5,18,5,ivory);box(-55,9,-37.4f,4.6f,17.6f,.15f,glassBlue);for(int i=0;i<5;++i)box(-55,1+i*3.7f,-37.2f,4.7f,.16f,.16f,metal);
    box(-57,.04f,-20,17,.10f,40,grass);
    for(int i=0;i<20;++i)for(int s=-1;s<=1;s+=2)box(-57+s*5.5f,.13f,-38+i*1.9f,1.4f,.13f,1.35f,stone);
    for(int i=0;i<6;++i)for(int s=-1;s<=1;s+=2){palm(-57+s*8,-37+i*6.6f,5.5f,i*31);oval(-57+s*8,.4f,-37+i*6.6f,1.5f,.6f,1.4f,hedge);}
    brickWing(-75,42,48,19,3,0);brickWing(-44,46,24,21,2,0);brickWing(22,5,77,13,2,0);
}
// Globe: curved silver panels, distinct dark-blue glass bands, fine seams.
void globePoint(float lat,float lon,float scale=1){float a=lat*DEG,b=lon*DEG,x=std::cos(a)*std::cos(b),y=std::sin(a),z=std::cos(a)*std::sin(b);glNormal3f(x,y,z);glVertex3f(19*x*scale,24+21*y*scale,19*z*scale);}
bool band(float a){return (a>-49&&a<-40)||(a>-29&&a<-19)||(a>-8&&a<2)||(a>13&&a<23)||(a>34&&a<44);}
void globeBuilding(){
    glPushMatrix();glTranslatef(-9,0,-42);rod(0,0,0,0,12,0,10.2f,glassBlue,80);rod(0,0,0,0,.7f,0,12,stone,64);
    for(int i=0;i<32;++i){float a=i*2*PI/32;rod(10.25f*std::cos(a),.8f,10.25f*std::sin(a),10.25f*std::cos(a),9.3f,10.25f*std::sin(a),.075f,metal,6);}
    for(int lat=-56;lat<90;lat+=2){int top=std::min(90,lat+2);for(int j=0;j<80;++j){float lon=j*4.5f;bool b=band(lat+1);float t=.04f*rnd(j+lat*11);Color c=b?Color{.12f+t,.28f+t,.36f+t}:Color{.76f+t,.76f+t,.73f+t};paint(c);glBegin(GL_QUADS);globePoint(lat,lon);globePoint(top,lon);globePoint(top,lon+4.5f);globePoint(lat,lon+4.5f);glEnd();}}
    paint(metal);glBegin(GL_LINES);for(int j=0;j<80;j+=2)for(int a=-56;a<90;a+=2){globePoint(a,j*4.5f,1.006f);globePoint(std::min(90,a+2),j*4.5f,1.006f);}for(int a=-56;a<90;a+=8)for(int j=0;j<80;++j){globePoint(a,j*4.5f,1.006f);globePoint(a,(j+1)*4.5f,1.006f);}glEnd();
    ring(0,0,22,.25f,stone,.1f);for(int i=0;i<20;++i){float a=i*2*PI/20;oval(21*std::cos(a),.55f,21*std::sin(a),1.9f,.6f,1.9f,hedge);}
    for(int i=0;i<6;++i){float x=-17+i*6;box(x,2.4f,22,.22f,4.8f,.22f,red);box(x,4.8f,22,6,.22f,.35f,red);}
    glPopMatrix();
}
// Tall modern academic block: blue curtain wall and white floor ribbons.
void tower(){glPushMatrix();glTranslatef(59,0,-62);float w=43,d=23;box(0,24,0,w,48,d,glassBlue);
    for(int f=0;f<12;++f){float y=f*4+.15f;box(0,y,0,w+1.2f,.55f,d+1.2f,white);for(int s=-1;s<=1;s+=2){for(int i=0;i<16;++i)box(-w/2+i*w/15,y+1.9f,s*(d/2+.04f),.10f,3.1f,.13f,ivory);for(int i=0;i<8;++i)box(s*(w/2+.04f),y+1.9f,-d/2+i*d/7,.13f,3.1f,.10f,ivory);}
        if(f%3==1){box(0,y+.2f,d/2+1.5f,w, .3f,3,ivory);for(int i=0;i<15;++i)oval(-19+i*2.7f,y+.75f,d/2+2.5f,1.2f,.55f,.7f,hedge);}}
    box(-w/2,24,0,3.2f,48,24,ivory);box(w/2,24,0,3.2f,48,24,ivory);box(0,48.35f,0,w+1.6f,.7f,d+1.6f,ivory);box(0,49,0,26,.6f,14,greenRoof);box(10,50,-4,9,3,7,ivory);
    for(int i=0;i<8;++i){box(-14+i*2,49.3f,2,1.7f,.16f,7,glassBlue);}glPopMatrix();}
void courtyard(){
    pavement(-12,-6,42,25);oval(-12,.12f,-7,15,.19f,9,grass);
    for(int i=0;i<2;++i){glPushMatrix();glTranslatef(-12,.30f,-7);paint(i?teal:stone);glBegin(GL_TRIANGLE_FAN);glNormal3f(0,1,0);glVertex3f(0,i*.04f,0);for(int k=0;k<=90;++k){float a=k*2*PI/90,r=(1+.16f*std::cos(3*a))*(i?.90f:1);glVertex3f(8*r*std::cos(a),i*.04f,4.7f*r*std::sin(a));}glEnd();glPopMatrix();}
    for(int i=0;i<12;++i){float a=i*2*PI/12;palm(-12+18*std::cos(a),-7+10*std::sin(a),5.5f+(i%3),i*29);}
    bench(-25,1,0);bench(0,1,0);
    for(int i=0;i<4;++i){float x=-29+i*11,z=18;rod(x,0,z,x,5.4f,z,.16f,ivory);for(int j=0;j<8;++j){float a=j*PI/4,b=(j+1)*PI/4;float ax=x+5.5f*std::cos(a),az=z+5.5f*std::sin(a),bx=x+5.5f*std::cos(b),bz=z+5.5f*std::sin(b);rod(x,5.4f,z,ax,4.1f,az,.07f,metal);paint(white);glBegin(GL_TRIANGLES);glNormal3f(0,1,0);glVertex3f(x,5.7f,z);glVertex3f(ax,4.1f,az);glVertex3f(bx,4.1f,bz);glEnd();}bench(x,z+2.5f,0);}
}

// PART 3 - Campus geometry
void goal(float x,float z,int sign){float d=2.2f;for(int s=-1;s<=1;s+=2){rod(x+s*3.7f,0,z,x+s*3.7f,2.45f,z,.075f,white);rod(x+s*3.7f,2.45f,z,x+s*3.7f,2.45f,z+sign*d,.055f,white);rod(x+s*3.7f,0,z+sign*d,x+s*3.7f,2.45f,z+sign*d,.055f,white);}rod(x-3.7f,2.45f,z,x+3.7f,2.45f,z,.075f,white);rod(x-3.7f,2.45f,z+sign*d,x+3.7f,2.45f,z+sign*d,.055f,white);paint(ivory);glBegin(GL_LINES);for(int i=0;i<=30;++i){float xx=x-3.7f+i*7.4f/30;glVertex3f(xx,0,z+sign*d);glVertex3f(xx,2.45f,z+sign*d);glVertex3f(xx,2.45f,z);glVertex3f(xx,2.45f,z+sign*d);}for(int i=0;i<=10;++i){float y=i*.245f;glVertex3f(x-3.7f,y,z+sign*d);glVertex3f(x+3.7f,y,z+sign*d);}glEnd();}
void football(){glPushMatrix();glTranslatef(39,0,46);box(0,.025f,0,64,.08f,68,grass);for(int i=0;i<12;++i){Color c=i%2?Color{.29f,.53f,.15f}:Color{.34f,.59f,.18f};box(0,.074f,-31.1f+i*5.65f,63,.025f,5.65f,c);}float x=28,z=30;lineGround(-x,-z,x,-z,.16f,white);lineGround(x,-z,x,z,.16f,white);lineGround(x,z,-x,z,.16f,white);lineGround(-x,z,-x,-z,.16f,white);lineGround(-x,0,x,0,.16f,white);ring(0,0,6,.15f,white);oval(0,.12f,0,.22f,.025f,.22f,white);for(int s=-1;s<=1;s+=2){for(int k=0;k<2;++k){float a=k?9:17,b=k?5:11;lineGround(-a,s*z,-a,s*(z-b),.14f,white);lineGround(-a,s*(z-b),a,s*(z-b),.14f,white);lineGround(a,s*(z-b),a,s*z,.14f,white);}goal(0,s*z,s);}glPopMatrix();}
// Gallery: stepped blue/gray seating, red stair aisles, white scalloped roof.
void gallery(){glPushMatrix();glTranslatef(39,0,88);box(0,.45f,0,65,.9f,13,stone);
    for(int r=0;r<10;++r){float y=.9f+r*.45f,z=-5.5f+r*1.05f;box(0,y/2,z,64,y,1.06f,stone);for(int i=0;i<60;++i){float x=-30+i*1.02f;bool stair=(i<2||i>57||(i>=19&&i<=20)||(i>=39&&i<=40));if(stair){box(x,y+.035f,z,1.02f,.08f,1.04f,red);continue;}Color c=i>=21&&i<=38?Color{.60f,.62f,.62f}:blue;box(x,y+.12f,z,.77f,.18f,.73f,c);box(x,y+.43f,z+.30f,.77f,.65f,.15f,c);}}
    for(int i=0;i<=6;++i){float x=-32+i*64.0f/6;for(int s=-1;s<=1;s+=2)rod(x,0,s*6,x,10.2f,s*6,.15f,metal);rod(x,9.4f,-6,x,9.4f,6,.09f,metal);}
    for(int b=0;b<6;++b){float left=-32+b*64.0f/6,w=64.0f/6;for(int j=0;j<20;++j){float a=j*PI/20,beta=(j+1)*PI/20;float x=left+w*j/20,X=left+w*(j+1)/20,y=10.1f+2.4f*std::sin(a),Y=10.1f+2.4f*std::sin(beta);paint(ivory);glBegin(GL_QUADS);glNormal3f(-std::cos(a)*.45f,1,0);glVertex3f(x,y,-7.3f);glVertex3f(X,Y,-7.3f);glVertex3f(X,Y,7);glVertex3f(x,y,7);glEnd();rod(x,y,-7.3f,X,Y,-7.3f,.055f,metal,6);rod(x,y,7,X,Y,7,.055f,metal,6);}}
    rod(-32,1.7f,-6.3f,32,1.7f,-6.3f,.055f,metal);for(int i=0;i<33;++i)rod(-32+i*2,.9f,-6.3f,-32+i*2,1.7f,-6.3f,.045f,metal,6);glPopMatrix();}
void courts(){glPushMatrix();glTranslatef(84,0,32);box(0,.025f,0,22,.08f,44,teal);for(int k=0;k<2;++k){float z=-11+k*22;box(0,.09f,z,19,.03f,20,Color{.10f,.48f,.66f});lineGround(-9,z-9,9,z-9,.13f,white);lineGround(-9,z+9,9,z+9,.13f,white);lineGround(-9,z-9,-9,z+9,.13f,white);lineGround(9,z-9,9,z+9,.13f,white);lineGround(-9,z,9,z,.13f,white);ring(0,z,2.2f,.12f,white);for(int s=-1;s<=1;s+=2){box(0,.12f,z+s*7,5,.03f,4,Color{.82f,.50f,.24f});rod(0,0,z+s*10,0,3.5f,z+s*10,.10f,metal);box(0,3.4f,z+s*9.4f,1.9f,1.1f,.12f,white);glPushMatrix();glTranslatef(0,3.05f,z+s*8.8f);glRotatef(90,1,0,0);paint(red);glutSolidTorus(.04,.36,8,24);glPopMatrix();}}
    for(int j=0;j<2;++j){float x=j?11:-11;for(int i=0;i<=22;++i)rod(x,0,-22+i*2,x,3.2f,-22+i*2,.045f,metal,5);for(int k=0;k<7;++k)rod(x,k*.5f,-22,x,k*.5f,22,.017f,metal,5);}glPopMatrix();}
void amphitheater(){glPushMatrix();glTranslatef(28,0,-82);for(int r=0;r<7;++r){float radius=5+r*1.25f,y=.24f+r*.25f;for(int i=0;i<25;++i){float a=(i/25.0f)*PI,b=((i+1)/25.0f)*PI;float rr=radius+.95f;paint(i%2?stone:ivory);glBegin(GL_QUADS);glNormal3f(0,1,0);glVertex3f(radius*std::cos(a),y,radius*std::sin(a));glVertex3f(rr*std::cos(a),y,rr*std::sin(a));glVertex3f(rr*std::cos(b),y,rr*std::sin(b));glVertex3f(radius*std::cos(b),y,radius*std::sin(b));glEnd();}}box(0,.16f,-2,12,.3f,6,brick);glPopMatrix();}
void cityBlock(float x,float z,int seed){float w=9+6*rnd(seed),d=10+6*rnd(seed+1),h=15+28*rnd(seed+2);Color c={.56f+.22f*rnd(seed+3),.58f+.17f*rnd(seed+4),.57f+.19f*rnd(seed+5)};box(x,h/2,z,w,h,d,c);box(x,h+.15f,z,w+.4f,.30f,d+.4f,stone);for(float y=2.8f;y<h-1;y+=3.2f){for(int s=-1;s<=1;s+=2){for(float xx=x-w/2+1.2f;xx<x+w/2-.8f;xx+=2.4f)box(xx,y,z+s*(d/2+.05f),1.15f,1.45f,.10f,glass);for(float zz=z-d/2+1.2f;zz<z+d/2-.8f;zz+=2.4f)box(x+s*(w/2+.05f),y,zz,.10f,1.45f,1.15f,glass);}}}
void makeCampus(){
    box(0,-.45f,0,420,.8f,420,grass);box(0,-.12f,-4,204,.24f,215,stone);
    box(0,.01f,102,210,.09f,9,asphalt);box(100,.01f,-4,8,.09f,208,asphalt);box(-99,.01f,-4,8,.09f,208,asphalt);box(0,.01f,-108,205,.09f,8,asphalt);
    pavement(-11,30,13,108);pavement(0,-19,180,8);parking();courtyardWing();globeBuilding();tower();courtyard();football();gallery();courts();amphitheater();
    for(int i=0;i<16;++i){float z=-96+i*12;tree(-93,z,5.5f+rnd(i)*3,i);tree(95,z,5.5f+rnd(i+22)*3,i+24);}
    for(int i=0;i<18;++i){float x=-92+i*10.8f;tree(x,97,5.5f,i+40);tree(x,-104,5.2f,i+80);}
    for(int i=0;i<10;++i){lamp(-11,-19+i*11);if(i<6)lamp(73,7+i*15);}
    for(int i=0;i<8;++i){planter(-88,-72+i*20,5,2);planter(89,-72+i*12,5,2);}
    for(int i=0;i<14;++i){cityBlock(-126+i*20,-135,i);cityBlock(-126+i*20,133,i+60);}for(int i=0;i<10;++i){cityBlock(-128,-103+i*22,i+110);cityBlock(128,-103+i*22,i+150);}
    // entrance plaza and small gatehouse
    box(-57,.025f,76,55,.12f,30,grass);pavement(-57,76,4,30);pavement(-57,76,55,4);for(int i=0;i<5;++i){tree(-79+i*11,64,5.5f,i+200);tree(-79+i*11,88,5.5f,i+220);}for(int i=0;i<4;++i)bench(-75+i*12,80,0);pavement(-14,87,24,13);box(-29,1.7f,98,6,3.4f,4,ivory);box(-29,3.5f,98,6.5f,.25f,4.5f,greenRoof);for(int s=-1;s<=1;s+=2)box(-14+s*9,2.5f,98,.7f,5,.7f,brick);box(-14,5.1f,98,19,.7f,.65f,glassBlue);
}
// PART 4 - Parkour course, collision and player simulation
struct Pad { float x,z,y,w,d,amplitude,phase; };
struct Solid { float x,z,y,w,d,h; };
std::vector<Pad> pads;
std::vector<Solid> solids;
const char* levelNames[]={"Stadium Rush","Garden Escape","Rooftop Runner","Globe Adventure","Sky Tower Challenge"};
const char* weatherNames[]={"Morning","Afternoon","Sunset","Rain","Night"};
const Color skies[]={{.53f,.76f,.95f},{.35f,.67f,.92f},{.94f,.49f,.27f},{.31f,.39f,.48f},{.035f,.06f,.14f}};
const Color gold={1,.68f,.12f}, cyan={.08f,.9f,.95f};
float px=0,py=0,pz=0,vy=0,yaw=0,face=0,clockTime=0,walkPhase=0;
float timeLeft=120,stamina=100,groundFloor=0;
int level=0,checkpoint=0,nextPad=1,health=3,score=0,levelBase=0,best=0,jumps=0,support=-1;
// state: 0 menu, 1 playing, 2 paused, 3 level clear, 4 game over, 5 victory, 6 level select
int state=0;
bool keys[256]={}, special[256]={}, freeRoam=false, firstPerson=false, mapOn=true, moving=false, sprint=false;
void clearKeys(){std::memset(keys,0,sizeof(keys));std::memset(special,0,sizeof(special));}
void addPad(float x,float z,float y,float w=3.8f,float d=3.8f,float a=0,float phase=0){pads.push_back({x,z,y,w,d,a,phase});}
float padX(const Pad &p,float t){return p.x+p.amplitude*std::sin(t*1.45f+p.phase);}
void solid(float x,float z,float top,float w,float d,float bottom=0){solids.push_back({x,z,bottom,w,d,top-bottom});}
void buildSolids(){
    solids.clear();
    solid(-73,-21,8.76f,12.8f,45.8f);solid(-42,-21,8.76f,12.8f,45.8f);
    solid(-57,-47,17.16f,43.8f,11.8f);solid(-55,-40,18,5,5);
    solid(-75,42,12.96f,48.8f,19.8f);solid(-44,46,8.76f,24.8f,21.8f);
    solid(22,5,8.76f,77.8f,13.8f);solid(59,-62,48.7f,44.6f,24.6f);
    solid(59,-62,49.6f,26,14,48.7f);solid(69,-66,51.5f,9,7,48.7f);
    solid(-9,-42,45,37,37,8);solid(-9,-42,12,20.4f,20.4f);
    solid(39,88,5.5f,65,13);solid(-29,98,3.65f,6.5f,4.5f);
}
void loadBest(){FILE*f=std::fopen("parkour_highscore.txt","r");if(f){if(std::fscanf(f,"%d",&best)!=1)best=0;std::fclose(f);}}
void saveBest(){if(score>best){best=score;FILE*f=std::fopen("parkour_highscore.txt","w");if(f){std::fprintf(f,"%d\n",best);std::fclose(f);}}}
void aimAt(float x,float z){yaw=std::atan2(x-px,pz-z);face=yaw;}
void spawn(){
    const Pad&p=pads[checkpoint];px=padX(p,clockTime);pz=p.z;py=p.y;vy=0;jumps=0;support=checkpoint;
    if(checkpoint+1<(int)pads.size())aimAt(padX(pads[checkpoint+1],clockTime),pads[checkpoint+1].z);
    clearKeys();moving=false;
}
void startLevel(int n,bool roam=false){
    level=n;freeRoam=roam;state=1;firstPerson=false;clockTime=0;walkPhase=0;timeLeft=120;health=3;stamina=100;checkpoint=0;nextPad=1;pads.clear();
    if(n==0){ // football field: low ascending platforms and hurdles
        addPad(28,70,.7f,5,5);addPad(28,63,1.2f);addPad(31,56,2);addPad(28,49,2.8f);addPad(28,42,1.4f);addPad(31,35,2.4f);addPad(28,28,1.2f);addPad(28,21,.7f,5,5);groundFloor=-1;
    }else if(n==1){ // pond crossing: moving platforms
        addPad(-24,-7,.9f,4,4);addPad(-18,-7,1.1f,3,3,.9f);addPad(-12,-7,1.4f,3,3,1.1f,2);addPad(-6,-7,1.6f,3,3,.9f,4);addPad(0,-7,1.1f,4,4);addPad(5,-10,1.2f,4,4);groundFloor=-1;
    }else if(n==2){ // brick building roofs
        addPad(-94,42,13.5f,5,5);addPad(-87,42,14.7f);addPad(-80,44,16);addPad(-73,42,14.5f);addPad(-66,44,16.1f);addPad(-59,44,14);addPad(-52,46,14.1f);addPad(-45,46,10.3f);addPad(-38,46,9.5f,5,5);groundFloor=8;
    }else if(n==3){ // elevated route around globe, in rain
        addPad(-16,-14,11,5,5);addPad(-9,-14,12.2f,3.5f,3.5f,1);addPad(-2,-14,13.6f,3.5f,3.5f,1,2);addPad(5,-16,14.5f,4,4);addPad(12,-19,16,3.5f,3.5f,1,3);addPad(16,-26,17.2f);addPad(17,-33,18.1f,3.5f,3.5f,1);addPad(17,-40,19,5,5);groundFloor=8;
    }else{ // high tower course: moving bridge and final rooftop
        addPad(39,-54,50.4f,4.5f,4.5f);addPad(46,-54,51.6f,3.5f,3.5f,1);addPad(53,-54,53,3.5f,3.5f);addPad(60,-54,54.2f,3.3f,3.3f,1.2f,3);addPad(67,-54,53.2f,3.5f,3.5f);addPad(74,-54,52.4f,4,4);addPad(80,-59,54,4,4,.8f,2);addPad(75,-66,55.3f,5,5);groundFloor=48;
    }
    levelBase=score;
    if(roam){px=-11;py=.14f;pz=75;yaw=face=0;vy=0;jumps=0;support=-1;clearKeys();}
    else spawn();
}
bool overlap(float x,float z,float bx,float bz,float w,float d,float margin=0){return std::fabs(x-bx)<w*.5f+margin&&std::fabs(z-bz)<d*.5f+margin;}
// Player is a small upright bounding box. Course decks have one-way landing surfaces.
bool blocked(float x,float z,float feet){
    for(const Solid&s:solids)if(feet<s.y+s.h-.04f&&feet+1.8f>s.y+.04f&&overlap(x,z,s.x,s.z,s.w,s.d,.28f))return true;
    if(!freeRoam)for(const Pad&p:pads)if(feet<p.y-.05f&&feet+1.8f>p.y-.45f&&overlap(x,z,padX(p,clockTime),p.z,p.w,p.d,.26f))return true;
    return false;
}
void loseLife(){
    if(freeRoam){px=-11;py=.14f;pz=75;vy=0;jumps=0;support=-1;clearKeys();return;}
    if(--health<=0){state=4;clearKeys();return;}nextPad=checkpoint+1;score=levelBase+checkpoint*100;spawn();
}
void jump(){if(state==1&&jumps<2){vy=jumps==0?9.4f:8.2f;support=-1;++jumps;}}
void climb(){ // assisted vault onto the next nearby course platform
    if(state!=1||freeRoam||nextPad>=(int)pads.size())return;
    const Pad&p=pads[nextPad];float x=padX(p,clockTime);
    if(overlap(px,pz,x,p.z,p.w,p.d,1.1f)&&p.y>=py-.1f&&p.y-py<=2.1f){px=x;pz=p.z;py=p.y;vy=0;support=nextPad;jumps=0;}
}
void landed(int i){
    if(freeRoam||i!=nextPad)return;
    score+=100;nextPad++;
    if(i%3==0)checkpoint=i;
    if(nextPad==(int)pads.size()){score+=int(timeLeft)*5+health*100;state=level==4?5:3;saveBest();clearKeys();}
}
void update(float dt){
    if(state!=1)return;
    float oldTime=clockTime;clockTime+=dt;
    if(!freeRoam){timeLeft-=dt;if(timeLeft<=0){timeLeft=0;state=4;clearKeys();return;}}
    if(support>=0){const Pad&p=pads[support];px+=padX(p,clockTime)-padX(p,oldTime);}
    if(special[GLUT_KEY_LEFT])yaw-=dt*1.8f;
    if(special[GLUT_KEY_RIGHT])yaw+=dt*1.8f;
    float f=(keys['w']||special[GLUT_KEY_UP]?1.f:0.f)-(keys['s']||special[GLUT_KEY_DOWN]?1.f:0.f);
    float r=(keys['d']?1.f:0.f)-(keys['a']?1.f:0.f);
    float len=std::sqrt(f*f+r*r);moving=len>.01f;
    sprint=keys['q']&&stamina>1&&moving;
    stamina=clampValue(stamina+(sprint?-25:17)*dt,0,100);
    float speed=sprint?9.2f:6.2f;if(keys['x'])speed=3.2f;
    if(moving){float dx=(std::sin(yaw)*f+std::cos(yaw)*r)/len,dz=(-std::cos(yaw)*f+std::sin(yaw)*r)/len;face=std::atan2(dx,-dz);float nx=clampValue(px+dx*speed*dt,-101,101),nz=clampValue(pz+dz*speed*dt,-104,99);if(!blocked(nx,pz,py))px=nx;if(!blocked(px,nz,py))pz=nz;walkPhase+=dt*(sprint?16:10);}
    float floor=.14f;int floorPad=-1;
    for(const Solid&s:solids){float top=s.y+s.h;if(py>=top-.05f&&top>floor&&overlap(px,pz,s.x,s.z,s.w,s.d))floor=top;}
    if(!freeRoam)for(int i=0;i<(int)pads.size();++i){const Pad&p=pads[i];if(py>=p.y-.06f&&p.y>floor&&overlap(px,pz,padX(p,clockTime),p.z,p.w,p.d,.12f)){floor=p.y;floorPad=i;}}
    vy-=19*dt;py+=vy*dt;
    if(vy<=0&&py<=floor){py=floor;vy=0;jumps=0;support=floorPad;landed(floorPad);}else support=-1;
    if(state!=1)return;
    // In course mode, falling onto the ground/roof away from a platform costs a life.
    if(!freeRoam&&support<0&&vy==0&&((level<=1&&floor<.5f)||(level>=2&&floor<=groundFloor+.8f)))loseLife();
    if(!freeRoam&&py<groundFloor-.5f)loseLife();
}
// PART 5 - Character, level graphics and camera
void limb(float x,float y,float z,float angle,float length,float radius,Color c){
    glPushMatrix();glTranslatef(x,y,z);glRotatef(angle,1,0,0);
    rod(0,0,0,0,-length,0,radius,c,12);oval(0,-length,0,radius,radius,radius,c);glPopMatrix();
}
void character(){
    const Color skin={.76f,.51f,.34f},shirt={.75f,.10f,.13f},jeans={.12f,.24f,.43f},hair={.08f,.055f,.04f};
    glPushMatrix();glTranslatef(px,py,pz);glRotatef(-face/DEG,0,1,0);
    float swing=moving?std::sin(walkPhase)*38:0;
    if(vy!=0)swing=18;
    if(keys['x']){glTranslatef(0,.12f,0);glScalef(1,.72f,1);}
    oval(0,1.12f,0,.31f,.38f,.18f,shirt);box(0,.79f,0,.43f,.23f,.29f,jeans);
    oval(0,1.63f,0,.225f,.27f,.21f,skin);oval(0,1.77f,.025f,.23f,.15f,.22f,hair);
    oval(-.075f,1.66f,-.19f,.027f,.025f,.015f,dark);oval(.075f,1.66f,-.19f,.027f,.025f,.015f,dark);
    oval(0,1.59f,-.21f,.035f,.036f,.035f,skin);
    box(0,1.12f,.20f,.43f,.48f,.19f,dark);box(0,1.13f,.305f,.32f,.08f,.03f,teal);
    for(int s=-1;s<=1;s+=2){
        limb(s*.34f,1.36f,0,s*swing,.25f,.10f,shirt);
        glPushMatrix();glTranslatef(s*.34f,1.36f,0);glRotatef(s*swing,1,0,0);limb(0,-.25f,0,-12,.31f,.075f,skin);glPopMatrix();
        glPushMatrix();glTranslatef(s*.14f,.79f,0);glRotatef(-s*swing,1,0,0);
        limb(0,0,0,0,.36f,.115f,jeans);glTranslatef(0,-.36f,0);glRotatef(moving?12:0,1,0,0);
        limb(0,0,0,0,.33f,.09f,jeans);oval(0,-.34f,-.07f,.12f,.075f,.20f,white);glPopMatrix();
    }
    glPopMatrix();
}
void drawCourse(){
    if(freeRoam)return;
    for(int i=0;i<(int)pads.size();++i){const Pad&p=pads[i];float x=padX(p,clockTime);
        Color c=i<nextPad?Color{.14f,.59f,.38f}:i==nextPad?gold:Color{.18f,.37f,.54f};
        box(x,p.y-.29f,p.z,p.w,.42f,p.d,dark);box(x,p.y-.035f,p.z,p.w,.07f,p.d,c);
        for(int s=-1;s<=1;s+=2){box(x+s*(p.w/2-.12f),p.y+.015f,p.z,.16f,.025f,p.d,white);box(x,p.y+.015f,p.z+s*(p.d/2-.12f),p.w,.025f,.16f,white);}
        if(i%3==0||i==(int)pads.size()-1){rod(x-p.w*.38f,p.y,p.z-p.d*.36f,x-p.w*.38f,p.y+2.4f,p.z-p.d*.36f,.05f,metal);box(x-p.w*.38f+.48f,p.y+2.15f,p.z-p.d*.36f,.95f,.48f,.07f,i==0?cyan:gold);}
        if(i>=nextPad){glPushMatrix();glTranslatef(x,p.y+1.0f+.15f*std::sin(clockTime*3+i),p.z);glRotatef(clockTime*100+i*40,0,1,0);paint(gold);glutSolidTorus(.10,.33,10,24);glPopMatrix();}
        if(i==nextPad){glPushMatrix();glTranslatef(x,p.y+3.3f+.2f*std::sin(clockTime*4),p.z);paint(cyan);glRotatef(45,0,1,0);glutSolidCube(.45);glPopMatrix();}
    }
}
void drawSkyDetails(){
    glDisable(GL_LIGHTING);glDisable(GL_FOG);
    if(level==4){for(int i=0;i<80;++i){float a=rnd(i+700)*2*PI;oval(160*std::cos(a),75+100*rnd(i+900),160*std::sin(a),.35f,.35f,.35f,white);}oval(-120,100,-120,8,8,8,ivory);}
    else if(level!=3){oval(-135,level==2?35:110,-120,9,9,9,level==2?gold:white);for(int i=0;i<12;++i){float x=-150+std::fmod(clockTime*1.4f+i*29,300.f);for(int j=0;j<3;++j)oval(x+j*8,65+i%3*9,-100+i%4*55,11,2.8f,5,Color{.86f,.89f,.91f});}}
    glEnable(GL_LIGHTING);glEnable(GL_FOG);
}
void drawRain(){
    if(level!=3)return;
    glDisable(GL_LIGHTING);paint(Color{.60f,.73f,.85f});glBegin(GL_LINES);
    for(int i=0;i<180;++i){float x=px+(rnd(i+400)-.5f)*55,z=pz+(rnd(i+800)-.5f)*55,y=py-8+std::fmod(rnd(i+1200)*30+1000-clockTime*12,30.f);glVertex3f(x,y,z);glVertex3f(x+.22f,y-.95f,z);}
    glEnd();glEnable(GL_LIGHTING);
}
void camera(){
    if(state==0||state==6){float a=clockTime*.08f;gluLookAt(145*std::cos(a),95,145*std::sin(a),0,5,0,0,1,0);return;}
    float dx=std::sin(yaw),dz=-std::cos(yaw);
    if(firstPerson)gluLookAt(px,py+1.65f,pz,px+dx*15,py+1.3f,pz+dz*15,0,1,0);
    else gluLookAt(px-dx*5.5f,py+3.7f,pz-dz*5.5f,px+dx*5,py+1.2f,pz+dz*5,0,1,0);
}

// PART 6 - HUD, menus, keyboard controls and main function
void textAt(int x,int y,const char*s){glRasterPos2i(x,y);while(*s)glutBitmapCharacter(GLUT_BITMAP_8_BY_13,*s++);}
void rect2(float x,float y,float w,float h,Color c){paint(c);glBegin(GL_QUADS);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();}
void center(int y,const char*s){textAt(std::max(4,(winW-int(std::strlen(s))*8)/2),y,s);}
void hud(){
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();gluOrtho2D(0,winW,0,winH);glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);
    const Color panel={.045f,.085f,.13f};char buf[180];
    if(state==1){
        rect2(0,winH-66,winW,66,panel);rect2(0,winH-68,winW,2,cyan);paint(white);
        std::snprintf(buf,sizeof(buf),"AIUB PARKOUR | %s | %s",freeRoam?"FREE ROAM":levelNames[level],weatherNames[level]);textAt(12,winH-18,buf);
        if(freeRoam)std::snprintf(buf,sizeof(buf),"Explore campus | N: change weather | Best: %d",best);
        else std::snprintf(buf,sizeof(buf),"LEVEL %d/5   TIME %02d:%02d   LIVES %d   SCORE %d   PLATFORMS %d/%d",level+1,int(timeLeft)/60,int(timeLeft)%60,health,score,nextPad-1,int(pads.size())-1);
        textAt(12,winH-37,buf);textAt(12,winH-55,"STAMINA");rect2(84,winH-58,110,9,dark);rect2(84,winH-58,110*stamina/100,9,gold);
        rect2(0,0,winW,30,panel);paint(white);textAt(10,10,"WASD Move | Arrows turn | Space Jump x2 | Q Sprint | X Slow | E Vault | C View | Esc Pause");
        if(!freeRoam&&nextPad<(int)pads.size()){
            const Pad&p=pads[nextPad];float tx=padX(p,clockTime),tz=p.z;
            float delta=std::atan2(tx-px,pz-tz)-yaw;
            std::snprintf(buf,sizeof(buf),"NEXT PAD: %.1f m | %s",std::hypot(tx-px,tz-pz),std::cos(delta)<0?"TURN AROUND":std::sin(delta)>.26f?"RIGHT":std::sin(delta)<-.26f?"LEFT":"AHEAD");
            rect2(12,winH-101,310,25,panel);paint(cyan);textAt(20,winH-92,buf);
        }
        if(mapOn&&winW>550&&winH>350){float x=winW-172,y=40,k=150.f/220;rect2(x-5,y-5,160,160,panel);rect2(x,y,150,150,Color{.25f,.39f,.29f});
            auto mapRect=[&](float a,float b,float w,float d,Color c){rect2(x+(a-w/2+110)*k,y+(110-b-d/2)*k,w*k,d*k,c);};
            mapRect(-57,-21,43,45,brick);mapRect(-75,42,48,19,brick);mapRect(39,46,64,68,grass);mapRect(-9,-42,38,38,ivory);mapRect(59,-62,43,23,glassBlue);mapRect(84,32,22,44,teal);
            if(!freeRoam)for(int i=0;i<(int)pads.size();++i)mapRect(padX(pads[i],clockTime),pads[i].z,4,4,i==nextPad?gold:cyan);
            mapRect(px,pz,4,4,red);paint(white);textAt(int(x+4),int(y+136),"CAMPUS MAP");
        }
    }else{
        float w=std::min(490,winW-20),x=(winW-w)/2,y=winH/2-145;rect2(x,y,w,290,panel);rect2(x,y+286,w,4,cyan);paint(gold);center(int(y+260),"AIUB PARKOUR CHALLENGE 3D");paint(white);
        if(state==0){center(int(y+230),"BEYOND THE CAMPUS");center(int(y+190),"[ENTER] STORY MODE - 5 LEVELS");center(int(y+160),"[L] SELECT LEVEL");center(int(y+130),"[F] FREE ROAM");center(int(y+100),"[ESC] EXIT");std::snprintf(buf,sizeof(buf),"HIGH SCORE: %d",best);center(int(y+52),buf);center(int(y+25),"C++ / OpenGL / GLUT");}
        else if(state==6){center(int(y+230),"SELECT A SCENARIO");for(int i=0;i<5;++i){std::snprintf(buf,sizeof(buf),"[%d] %s - %s",i+1,levelNames[i],weatherNames[i]);center(int(y+194-i*28),buf);}center(int(y+25),"[ESC] MAIN MENU");}
        else if(state==2){center(int(y+220),"PAUSED");center(int(y+155),"[ESC / ENTER] RESUME");center(int(y+120),"[R] RESTART LEVEL");center(int(y+85),"[B] MAIN MENU");}
        else {center(int(y+220),state==3?"LEVEL COMPLETE!":state==4?"GAME OVER":"ALL LEVELS COMPLETE!");std::snprintf(buf,sizeof(buf),"SCORE: %d",score);center(int(y+180),buf);center(int(y+140),state==3?"[ENTER] NEXT LEVEL":state==4?"[R] TRY AGAIN":"[ENTER] MAIN MENU");center(int(y+90),"[B] MAIN MENU");}
    }
    glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glEnable(GL_FOG);glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
}
void display(){
    Color sky=skies[level];glClearColor(sky.r,sky.g,sky.b,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_MODELVIEW);glLoadIdentity();camera();
    GLfloat pos[]={-.4f,.8f,.3f,0},amb[]={level==4?.22f:.43f,level==4?.25f:.43f,level==4?.38f:.43f,1};
    GLfloat sun[]={level==4?.38f:.85f,level==2?.55f:level==4?.42f:.82f,level==2?.32f:level==4?.68f:.78f,1},fog[]={sky.r,sky.g,sky.b,1};
    glLightfv(GL_LIGHT0,GL_POSITION,pos);glLightfv(GL_LIGHT0,GL_DIFFUSE,sun);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,amb);glFogfv(GL_FOG_COLOR,fog);glFogf(GL_FOG_START,level==3?55:180);glFogf(GL_FOG_END,level==3?180:420);
    drawSkyDetails();glCallList(campusList);if(state!=0&&state!=6){drawCourse();if(!firstPerson)character();drawRain();}hud();glutSwapBuffers();
}
void reshape(int w,int h){winW=std::max(1,w);winH=std::max(1,h);glViewport(0,0,winW,winH);glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(65,double(winW)/winH,.12,650);glMatrixMode(GL_MODELVIEW);}
void menu(){state=0;freeRoam=false;level=0;clearKeys();}
void keyDown(unsigned char k,int,int){
    if(k>='A'&&k<='Z')k=k-'A'+'a';
    bool fresh=!keys[k];keys[k]=true;if(!fresh)return;
    if(state==0){if(k==13){score=0;startLevel(0);}else if(k=='l'){state=6;clearKeys();}else if(k=='f'){score=0;startLevel(0,true);}else if(k==27)std::exit(0);return;}
    if(state==6){if(k>='1'&&k<='5'){score=0;startLevel(k-'1');}else if(k==27)menu();return;}
    if(k=='b'&&state!=1){menu();return;}
    if(k=='r'&&(state==1||state==2||state==4)){score=levelBase;startLevel(level,freeRoam);return;}
    if(state==3&&k==13){startLevel(level+1);return;}
    if(state==5&&k==13){menu();return;}
    if(state==2&&(k==27||k==13)){state=1;clearKeys();return;}
    if(state!=1)return;
    if(k==27){state=2;clearKeys();}else if(k==' ')jump();else if(k=='e')climb();else if(k=='c')firstPerson=!firstPerson;else if(k=='m')mapOn=!mapOn;else if(k=='n'&&freeRoam)level=(level+1)%5;
}
void keyUp(unsigned char k,int,int){if(k>='A'&&k<='Z')k=k-'A'+'a';keys[k]=false;}
void specialDown(int k,int,int){if(k>=0&&k<256)special[k]=true;}
void specialUp(int k,int,int){if(k>=0&&k<256)special[k]=false;}
void tick(int){int now=glutGet(GLUT_ELAPSED_TIME);float dt=clampValue((now-lastTick)/1000.f,0,.05f);lastTick=now;if(state==0||state==6)clockTime+=dt;else update(dt);glutPostRedisplay();glutTimerFunc(16,tick,0);}
int main(int argc,char**argv){
    glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);glutInitWindowSize(winW,winH);glutCreateWindow("AIUB Parkour Challenge - Beyond the Campus");
    glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);glShadeModel(GL_SMOOTH);glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);
    campusList=glGenLists(1);glNewList(campusList,GL_COMPILE);makeCampus();glEndList();buildSolids();loadBest();
    glutDisplayFunc(display);glutReshapeFunc(reshape);glutKeyboardFunc(keyDown);glutKeyboardUpFunc(keyUp);glutSpecialFunc(specialDown);glutSpecialUpFunc(specialUp);glutIgnoreKeyRepeat(1);
    lastTick=glutGet(GLUT_ELAPSED_TIME);glutTimerFunc(16,tick,0);glutMainLoop();return 0;
}


