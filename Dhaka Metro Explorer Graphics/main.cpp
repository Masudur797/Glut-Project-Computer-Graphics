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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cstring>

const double PI = 3.141592653589793;
const double DEG = PI / 180.0;

struct Color {
    float r, g, b;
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

const char *stations[] = {
    "Uttara North",
    "Uttara Center",
    "Uttara South",
    "Pallabi",
    "Mirpur 11",
    "Mirpur 10",
    "Kazipara",
    "Shewrapara",
    "Agargaon",
    "Bijoy Sarani",
    "Farmgate",
    "Karwan Bazar",
    "Shahbag",
    "Dhaka University",
    "Bangladesh Secretariat",
    "Motijheel"
};

const int START = 1;
const int GOAL = 8;

const double CONCOURSE = 5.0;
const double PLATFORM = 10.0;
const double TRAIN_X = 2.8;
const double CAR_STEP = 10.0;
const double SPACING = 180.0;

enum Area {
    STREET,
    HALL,
    ESCALATOR,
    DECK,
    COACH,
    FINISHED
};

enum Phase {
    OPENING,
    DWELL,
    CLOSING,
    TRAVEL
};

enum GameMode {
    PASSENGER,
    DRIVER
};

GameMode mode = PASSENGER;

bool thirdPerson = true;
bool droneFlight = false;
bool driverDone = false;

bool held[256] = {};
bool arrowHeld[4] = {};

int driverScore = 0;
int droneScore = 0;
int droneHits = 0;
int droneRound = 1;

double moveAnim = 0;
double walkBlend = 0;
double jumpY = 0;
double jumpV = 0;

double driveDist = 0;
double speed = 0;
double throttle = 0;
double driverBrake = 0;

double dxFly = 0;
double dyFly = 25;
double dzFly = 0;

double droneYaw = 0;
double dronePitch = 0;
double droneBase = 0;

double shotTimer = 0;
double beamTime = 0;
double beamX = 0;
double beamY = 0;
double beamZ = 0;

struct Target {
    double x, y, z;
    bool live;
};

std::vector<Target> targets;

int width = 1100;
int height = 700;
int lastTime = 0;

int stopIndex = START;
int riderStation = START;

Area area = STREET;
Phase phase = OPENING;

double px = 10;
double pz = 35;
double yaw = 180;

double phaseTime = 0;
double elapsed = 0;
double animation = 0;
double liftProgress = 0;

double coachLocalZ = 0;
double orbit = 32;
double tipTime = 0;

int boardedCar = 0;

bool ticket = false;
bool paid = false;
bool ticketMenu = false;
bool guided = true;
bool drone = false;
bool showMap = false;
bool paused = false;

int destinationChoice = 0;

std::string tip;

GLUquadric *quad = 0;

GLuint architecture = 0;
GLuint surroundings = 0;

// ========================================
// BASIC GRAPHICS FUNCTIONS
// ========================================

double clampD(double n,double a,double b) {
    return std::max(a,std::min(n,b));
}

void say(const char *s) {
    tip = s;
    tipTime = 3.4;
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

    double dx = x2-x1;
    double dy = y2-y1;
    double dz = z2-z1;

    double len = std::sqrt(dx*dx+dy*dy+dz*dz);

    if(len<0.0001) return;

    glPushMatrix();
    glTranslated(x1,y1,z1);

    if(std::fabs(dx)+std::fabs(dy)>0.00001) {
        glRotated(
            std::acos(clampD(dz/len,-1,1))/DEG,
            -dy,dx,0
        );
    }
    else if(dz<0) {
        glRotated(180,1,0,0);
    }

    paint(c);

    gluCylinder(quad,r,r,len,9,1);

    glPopMatrix();
}

void label(double x,double y,double z,
           const char *s,Color c) {

    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);

    glDisable(GL_LIGHTING);

    paint(c);
    glRasterPos3d(x,y,z);

    while(*s) {
        glutBitmapCharacter(
            GLUT_BITMAP_HELVETICA_12,*s++
        );
    }

    glPopAttrib();
}

void arch(double cx,double base,
          double z1,double z2,
          double rx,double ry,Color c) {

    paint(c);

    glBegin(GL_QUAD_STRIP);

    for(int i=0;i<=32;++i) {

        double a = PI*i/32;

        glNormal3d(
            std::cos(a)/rx,
            std::sin(a)/ry,0
        );

        glVertex3d(
            cx+rx*std::cos(a),
            base+ry*std::sin(a),z1
        );

        glVertex3d(
            cx+rx*std::cos(a),
            base+ry*std::sin(a),z2
        );
    }

    glEnd();
}

// ========================================
// TRAIN POSITION AND DOORS
// ========================================

double travelFraction() {

    double t = clampD(phaseTime/10.0,0,1);

    if(mode==DRIVER) {
        return clampD(driveDist/SPACING,0,1);
    }

    return t*t*(3-2*t);
}

double trainZ() {

    return SPACING*(stopIndex-START)
        +(phase==TRAVEL?
          SPACING*travelFraction():0);
}

double doorOpen() {

    if(phase==OPENING)
        return clampD(phaseTime/1.2,0,1);

    if(phase==DWELL)
        return 1;

    if(phase==CLOSING)
        return clampD(1-phaseTime/1.2,0,1);

    return 0;
}

double carZ(int i) {
    return (2.5-i)*CAR_STEP;
}

bool at(double x,double z,double radius) {

    double dx = px-x;
    double dz = pz-z;

    return dx*dx+dz*dz<=radius*radius;
}

double localStationBase() {
    return (riderStation-START)*SPACING;
}

// ========================================
// RESET GAME
// ========================================

void resetGame() {

    stopIndex = riderStation = START;

    phase = OPENING;
    phaseTime = 0;
    elapsed = 0;
    animation = 0;

    area = STREET;

    px = 10;
    pz = 35;
    yaw = 180;

    coachLocalZ = 0;
    liftProgress = 0;
    boardedCar = 0;

    ticket = false;
    paid = false;
    ticketMenu = false;
    drone = false;
    showMap = false;
    paused = false;

    guided = true;
    destinationChoice = 0;

    mode = PASSENGER;

    thirdPerson = true;
    droneFlight = false;
    driverDone = false;

    speed = 0;
    throttle = 0;
    driverBrake = 0;
    driveDist = 0;

    driverScore = 0;

    moveAnim = 0;
    walkBlend = 0;
    jumpY = 0;
    jumpV = 0;

    droneScore = 0;
    droneHits = 0;
    droneRound = 1;

    targets.clear();

    beamTime = 0;
    shotTimer = 0;

    std::memset(held,0,sizeof held);
    std::memset(arrowHeld,0,sizeof arrowHeld);

    say("Welcome. Walk to the covered entrance.");
}

// ========================================
// STATION ARCHITECTURE
// ========================================

void stairs(double x,double startZ,
            double floorY,double rise,
            double run,int count,double w) {

    for(int i=0;i<count;++i) {

        double h = rise*(i+1)/count;
        double z = startZ-run*(i+.5)/count;

        box(x,floorY+h/2,z,
            w,h,run/count+.015,STONE);

        box(x,floorY+h+.012,
            z+run/count*.40,
            w,.025,.045,YELLOW);
    }

    for(int s=-1;s<=1;s+=2) {

        rod(
            x+s*w/2,floorY+1,startZ,
            x+s*w/2,floorY+rise+1,
            startZ-run,.075,DARK
        );
    }
}

void vendingMachine(double x) {

    box(x,6.12,20,1.25,2.24,.74,SILVER);

    box(x,6.49,20.39,.77,.57,.045,DARK);

    box(x,6.49,20.42,.62,.43,.018,BLUE);

    box(x+.27,5.96,20.40,.19,.13,.04,DARK);

    box(x-.18,5.65,20.40,.43,.10,.04,DARK);

    box(x,7.10,20.40,1.17,.23,.05,GREEN);
}

void stationShell() {

    stairs(10,34,0,CONCOURSE,8,28,4.5);

    arch(10,5.5,26,34,2.6,1.1,ROOF);

    box(10,5.45,34,4.6,.67,.18,GREEN);

    label(8.4,5.35,34.12,
          "MRT 6 | ENTRY",WHITE);

    box(0,4.75,0,24,.5,54,STONE);

    for(int side=-1;side<=1;side+=2) {

        box(side*11.8,7.4,0,
            .35,4.6,53,BRICK);

        box(side*11.58,7.7,0,
            .10,1.45,50,GLASS);

        for(int z=-24;z<=24;z+=8) {

            box(side*11.38,9.3,z,
                .55,14.0,.60,WHITE);
        }

        box(side*8.35,9.75,0,
            7.2,.50,62,STONE);

        box(side*5.05,10.015,0,
            .31,.03,61,YELLOW);
    }

    for(int i=0;i<3;++i) {
        vendingMachine(3+i*1.55);
    }

    box(4.55,7.65,20,5.3,.52,.18,GREEN);

    label(2.4,7.54,20.12,
          "TICKET VENDING MACHINES",WHITE);

    for(int i=0;i<4;++i) {

        double x = 3+2*i;

        box(x,5.57,12,.55,1.14,1.9,SILVER);

        box(x,6.16,12.62,.34,.06,.42,GREEN);
    }

    box(6,8.10,12,5.7,.55,.20,WHITE);

    label(3.5,7.99,12.13,
          "PLATFORMS ^",DARK);

    for(int i=0;i<3;++i) {

        box(7.65+i*.12,5.025,6,
            .07,.04,29,YELLOW);
    }

    for(int lane=0;lane<2;++lane) {

        double x = 6+2.2*lane;

        stairs(x,-6,CONCOURSE,5,10,32,1.9);

        for(int s=-1;s<=1;s+=2) {

            rod(
                x+s*.96,5.78,-6,
                x+s*.96,10.78,-16,
                .13,SILVER
            );
        }
    }

    arch(0,15.25,-32,32,12.25,4.3,ROOF);

    for(int z=-30;z<=30;z+=6) {

        for(int j=0;j<20;++j) {

            double a = PI*j/20;
            double b = PI*(j+1)/20;

            rod(
                12*std::cos(a),
                15.2+4.05*std::sin(a),z,
                12*std::cos(b),
                15.2+4.05*std::sin(b),z,
                .095,WHITE
            );
        }

        for(int side=-1;side<=1;side+=2) {

            paint(RED);

            glBegin(GL_QUAD_STRIP);

            for(int j=0;j<=12;++j) {

                double a=(8+3.7*j)*DEG;

                double x=side*12.30*std::cos(a);

                double y=15.30+4.33*std::sin(a);

                glNormal3d(
                    side*std::cos(a),
                    std::sin(a),0
                );

                glVertex3d(x,y,z+j*.085);

                glVertex3d(x,y,z+j*.085+.75);
            }

            glEnd();
        }

        rod(-11,15.25,z,
            11,15.25,z,.105,WHITE);

        for(int j=-4;j<4;++j) {

            double x = 2.55*j;

            double h = 3.75*std::sqrt(
                std::max(0.0,1-x*x/144)
            );

            rod(x,15.25,z,
                x+1,15.25+h,z,.065,WHITE);
        }
    }

    for(int s=-1;s<=1;s+=2) {

        box(s*8,15.05,0,.16,.09,60,WHITE);

        for(int z=-22;z<=22;z+=11) {

            box(s*9.9,10.58,z,
                .94,.16,3.1,SILVER);

            box(s*9.9,10.29,z,
                .42,.55,1.9,STONE);
        }
    }

    box(8,13.32,4,5.9,.83,.24,DARK);

    for(int i=-1;i<=1;i+=2) {

        rod(8+i*2,13.7,4,
            8+i*2,15.2,4,.05,SILVER);
    }

    rod(7.5,13.72,-10,
        7.5,15.25,-10,.055,SILVER);

    oval(7.5,13.08,-10,
         .70,.70,.12,DARK);

    oval(7.5,13.08,-9.90,
         .62,.62,.045,WHITE);

    for(int i=0;i<12;++i) {

        double a = i*PI/6;

        rod(
            7.5+.49*std::sin(a),
            13.08+.49*std::cos(a),-9.84,

            7.5+.57*std::sin(a),
            13.08+.57*std::cos(a),-9.84,

            .014,DARK
        );
    }

    box(7.6,7.09,-23.5,8,2.22,.20,WHITE);

    box(7.6,7.91,-23.38,8,.45,.05,GREEN);

    label(4.0,7.80,-23.32,
          "MRT LINE 6 | ROUTE MAP",WHITE);

    box(7.6,7.00,-23.36,7.20,.07,.04,GREEN);

    for(int i=0;i<16;++i) {

        oval(4.0+i*.48,7.0,-23.32,
             .095,.095,.035,
             i==GOAL?YELLOW:GREEN);
    }
}

// ========================================
// CITY AND METRO TRACK
// ========================================

void trackAndCity() {

    box(0,-.42,630,340,.78,2300,GRASS);

    box(0,-.01,630,38,.08,2280,DARK);

    for(int z=-150;z<=1440;z+=12) {

        box(-12,.05,z,.16,.02,4,WHITE);

        box(12,.05,z,.16,.02,4,WHITE);
    }

    for(int z=-160;z<=1450;z+=20) {

        box(0,3.6,z,2.5,7.2,2.7,STONE);

        for(int s=-1;s<=1;s+=2) {

            rod(0,5.4,z,
                s*4,8.3,z,.60,STONE);
        }
    }

    box(0,8.44,645,10.5,.75,1610,STONE);

    for(int s=-1;s<=1;s+=2) {

        for(int r=-1;r<=1;r+=2) {

            box(s*TRAIN_X+r*.73,
                8.99,645,.10,.18,1610,SILVER);
        }
    }

    for(int z=-150;z<=1440;z+=4) {

        for(int s=-1;s<=1;s+=2) {

            box(s*TRAIN_X,8.88,z,
                2.03,.12,.30,DARK);
        }
    }

    for(int i=0;i<66;++i) {

        double z = -140+i*24;

        for(int s=-1;s<=1;s+=2) {

            double x = s*(39+(i*11)%17);
            double h = 8+(i*13)%17;

            box(x,h/2,z,11,h,13,
                i%3?STONE:BRICK);

            for(int f=1;3*f<h;++f) {

                box(x-s*5.54,3*f,z,
                    .10,1.03,10,GLASS);
            }

            double tx = s*(24+i%5);

            rod(tx,0,z+5,
                tx,3.7,z+5,.23,BRICK);

            oval(tx,4.4,z+5,
                 2.05,2.35,2.00,ROOF);
        }
    }
}

// ========================================
// METRO TRAIN MODEL
// ========================================

void slidingDoor(double x,double y,
                 double z,double open,bool gate) {

    for(int s=-1;s<=1;s+=2) {

        double dz = z+s*(.37+open*.74);

        box(x,y,dz,.095,
            gate?1.40:2.08,.71,
            gate?GLASS:SILVER);

        if(!gate) {

            box(x+.055,y+.36,dz,
                .025,.68,.43,GLASS);

            box(x+.064,y,dz-s*.28,
                .025,2.00,.07,RED);
        }
    }
}

void car(int index,double opening) {

    glPushMatrix();

    glTranslated(TRAIN_X,PLATFORM,carZ(index));

    box(0,-.12,0,2.96,.24,9.80,SILVER);

    box(0,2.48,0,2.96,.22,9.80,WHITE);

    box(0,-.55,0,2.0,.46,9.3,DARK);

    for(int s=-1;s<=1;s+=2) {

        double x = s*1.43;

        for(int e=-1;e<=1;e+=2) {

            oval(s*1.04,-.62,e*3.2,
                 .25,.39,.39,DARK);

            box(x,.38,e*2.84,
                .12,.76,4.11,SILVER);

            box(x,1.96,e*2.84,
                .12,.60,4.11,SILVER);

            for(int p=0;p<3;++p) {

                box(x,1.22,e*(1.0+p*1.65),
                    .12,.90,.14,SILVER);
            }

            box(s*1.07,.46,e*2.80,
                .60,.14,3.30,SEAT);

            box(s*1.32,.82,e*2.80,
                .13,.65,3.30,SEAT);
        }

        box(x,2.26,0,.14,.13,9.78,GREEN);

        slidingDoor(
            x,1.10,0,s==1?opening:0,false
        );

        rod(s*.92,2.15,-4.5,
            s*.92,2.15,4.5,.035,SILVER);

        for(int j=-3;j<=3;++j) {

            rod(s*.92,2.15,j,
                s*.92,1.99,j,.018,DARK);

            glPushMatrix();

            glTranslated(s*.92,1.92,j);

            paint(WHITE);

            glutSolidTorus(.018,.085,6,12);

            glPopMatrix();
        }
    }

    for(int j=-1;j<=1;j+=2) {

        rod(0,0,j*3.6,
            0,2.38,j*3.6,.040,SILVER);
    }

    box(0,2.345,0,.19,.035,8.6,WHITE);

    box(0,2.68,0,1.65,.30,2.9,SILVER);

    if(index==0 || index==5) {

        int f = index==0?1:-1;

        double z = f*4.91;

        box(0,.64,z,2.86,1.28,.19,WHITE);

        box(0,2.22,z,2.86,.48,.20,GREEN);

        for(int side=-1;side<=1;side+=2) {

            box(side*1.29,1.63,z,
                .27,1.06,.22,GREEN);
        }

        if(mode!=DRIVER || index!=0 ||
           thirdPerson || droneFlight) {

            box(0,1.68,z+f*.13,
                2.30,.76,.055,GLASS);
        }

        box(0,2.17,z+f*.19,
            1.18,.22,.09,DARK);

        box(0,.13,z+f*.12,
            2.72,.30,.26,RED);

        for(int s=-1;s<=1;s+=2) {

            oval(s*.97,.62,z+f*.12,
                 .12,.12,.07,YELLOW);
        }
    }

    glPopMatrix();
}

void platformDoors(double opening) {

    for(int i=0;i<6;++i) {

        double z = carZ(i);

        for(int side=-1;side<=1;side+=2) {

            double x = side*4.80;

            slidingDoor(
                x,PLATFORM+.70,z,
                side==1?opening:0,true
            );

            for(int s=-1;s<=1;s+=2) {

                box(x,PLATFORM+.70,z+s*2.93,
                    .10,1.40,4.12,GLASS);

                box(x,PLATFORM+.74,z+s*.85,
                    .15,1.48,.13,SILVER);
            }
        }
    }
}

// ========================================
// BANANA RANGER CHARACTER
// ========================================

void character(double x,double y,double z,
               double heading,double gait,
               double swing,bool seated=false) {

    glPushMatrix();

    glTranslated(x,y,z);

    glRotated(heading,0,1,0);

    double sc = seated?.88:1.0;

    glScaled(sc,sc,sc);

    glTranslated(
        0,std::abs(std::sin(gait))*swing*.045,0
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

        rod(side*.17,1.77,.25,
            side*.07,1.79,.26,.025,DARK);

        // Blue goggles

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

    // Animated legs and arms

    for(int side=-1;side<=1;side+=2) {

        double a = std::sin(gait)*32*swing*side;

        // Leg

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

        oval(0,-.36,.07,.13,.10,.22,DARK);

        box(0,-.42,.065,.25,.06,.37,WHITE);

        box(0,-.32,.18,.18,.035,.10,YELLOW);

        glPopMatrix();

        // Arm

        glPushMatrix();

        glTranslated(side*.34,1.31,0);

        glRotated(seated?-56:-a*.72,1,0,0);

        glRotated(side*9,0,0,1);

        oval(0,-.08,0,.12,.13,.12,VEST);

        rod(0,-.12,0,
            0,-.33,0,.087,BANANA);

        glTranslated(0,-.33,0);

        glRotated(
            -12-std::max(0.0,a*.45),1,0,0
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
// PLAYER MOVEMENT
// ========================================

void playerPosition(double &x,
                    double &y,double &z) {

    x = px;
    y = jumpY;
    z = pz+localStationBase();

    if(area==HALL)
        y += CONCOURSE;

    if(area==DECK || area==FINISHED)
        y += PLATFORM;

    if(area==ESCALATOR) {

        x = 6;

        y = CONCOURSE+5*liftProgress;

        z = localStationBase()-6-10*liftProgress;
    }

    if(area==COACH) {

        x = TRAIN_X+.12;

        y = PLATFORM;

        z = trainZ()+carZ(boardedCar)+coachLocalZ;
    }
}

void drawPlayer() {

    if(mode==DRIVER) {

        if(thirdPerson || droneFlight || drone) {

            character(
                TRAIN_X,
                PLATFORM+.26,
                trainZ()+carZ(0)+3.7,
                0,0,0,true
            );
        }

        return;
    }

    if(!thirdPerson && !drone &&
       !droneFlight && area!=FINISHED) {

        return;
    }

    double x,y,z;

    playerPosition(x,y,z);

    character(x,y,z,yaw,moveAnim,walkBlend);
}

void walk(double forward,double sideways) {

    if(drone || droneFlight ||
       mode==DRIVER || paused ||
       ticketMenu || showMap) {

        return;
    }

    double a = yaw*DEG;

    double dx = forward*std::sin(a)
              - sideways*std::cos(a);

    double dz = forward*std::cos(a)
              + sideways*std::sin(a);

    if(area==STREET) {

        px = clampD(px+dx,3,18);

        pz = clampD(pz+dz,31,45);
    }

    else if(area==HALL) {

        px = clampD(px+dx,-10.4,10.5);

        pz = clampD(
            pz+dz,paid?-22.0:13.0,26
        );
    }

    else if(area==DECK) {

        px = clampD(px+dx,5.45,10.65);

        pz = clampD(pz+dz,-29.5,29.5);
    }

    else if(area==COACH) {

        coachLocalZ = clampD(
            coachLocalZ+dz,-3.9,3.9
        );
    }
}

// ========================================
// MISSION OBJECTIVES
// ========================================

const char *objective() {

    if(droneFlight) {

        return "DRONE CHALLENGE: Clear all floating training targets.";
    }

    if(mode==DRIVER) {

        if(driverDone) {

            return "DRIVER MISSION COMPLETE! F1 passenger | F2 replay";
        }

        if(phase==TRAVEL) {

            return "Drive to the next station. Brake before the stopping marker.";
        }

        return "E: Depart | W: Throttle | S: Brake | X: Emergency brake";
    }

    if(area==FINISHED) {

        return "Mission complete! Press R to play again.";
    }

    if(area==STREET) {

        return "Find the covered entrance. Press E at the stairs.";
    }

    if(area==ESCALATOR) {

        return "Ride the escalator to the platform.";
    }

    if(area==COACH) {

        return "Press E at Agargaon when the doors are open.";
    }

    if(area==DECK && riderStation==GOAL) {

        return "Follow EXIT. Press E at the exit gate.";
    }

    if(area==DECK) {

        return "Approach a train door. Press E when fully open.";
    }

    if(!ticket) {

        return "Find the ticket machine. Press E.";
    }

    if(!paid) {

        return "Take your ticket to the gate and press E.";
    }

    return "Follow the yellow path to the escalator.";
}

void objectivePoint(double &x,
                    double &y,double &z) {

    x = 10;
    y = .25;
    z = 33;

    if(area==HALL) {

        y = 5.2;

        if(!ticket) {

            x = 4.55;
            z = 21.1;
        }

        else if(!paid) {

            x = 6;
            z = 13.3;
        }

        else {

            x = 7;
            z = -5.4;
        }
    }

    else if(area==DECK) {

        y = 10.2;

        if(riderStation==GOAL) {

            x = 8;
            z = 24;
        }

        else {

            x = 5.6;
            z = -15;
        }
    }
}

// ========================================
// PLAYER INTERACTION
// ========================================

void interact() {

    if(paused || drone || droneFlight ||
       mode==DRIVER || showMap || ticketMenu) {

        return;
    }

    if(area==STREET && at(10,33,3.8)) {

        area = HALL;

        jumpY = jumpV = 0;

        px = 9;
        pz = 24;
        yaw = 180;

        say("Ticket hall. Find the silver vending machines.");
    }

    else if(area==HALL && !ticket &&
            at(4.55,21.1,3.1)) {

        ticketMenu = true;

        destinationChoice = 0;
    }

    else if(area==HALL && ticket &&
            !paid && at(6,13.3,3.0)) {

        paid = true;

        pz = 10;

        say("Ticket accepted. Follow the yellow path.");
    }

    else if(area==HALL && paid &&
            at(7,-5.4,2.8)) {

        area = ESCALATOR;

        jumpY = jumpV = 0;

        liftProgress = 0;
        yaw = 180;
    }

    else if(area==DECK && riderStation==GOAL &&
            at(8,24,2.8)) {

        area = FINISHED;

        say("Journey complete.");
    }

    else if(area==DECK && riderStation==START) {

        int nearest = 0;

        for(int i=1;i<6;++i) {

            if(std::fabs(pz-carZ(i)) <
               std::fabs(pz-carZ(nearest))) {

                nearest = i;
            }
        }

        if(px>6.9 ||
           std::fabs(pz-carZ(nearest))>1.65) {

            say("Stand beside a platform door.");
        }

        else if(stopIndex!=START || phase!=DWELL) {

            say("Wait for the train doors to open.");
        }

        else {

            boardedCar = nearest;

            area = COACH;

            jumpY = jumpV = 0;

            coachLocalZ = 0;

            yaw = 0;

            say("On board. Destination: Agargaon.");
        }
    }

    else if(area==COACH) {

        if(stopIndex==GOAL && phase==DWELL) {

            area = DECK;

            riderStation = GOAL;

            px = 5.9;

            pz = carZ(boardedCar);

            yaw = 0;

            say("Agargaon. Follow EXIT to finish.");
        }

        else if(stopIndex!=GOAL) {

            say("Your ticket is for Agargaon. Stay on board.");
        }

        else {

            say("Wait for the doors to open.");
        }
    }

    else {

        say(objective());
    }
}

void chooseTicket() {

    if(destinationChoice!=2) {

        say("The destination is Agargaon. Choose again.");

        return;
    }

    ticket = true;

    ticketMenu = false;

    say("Ticket issued: Uttara Center to Agargaon.");
}

// ========================================
// AUTOMATIC TRAIN SERVICE
// ========================================

void updateService(double dt) {

    phaseTime += dt;

    if(phase==OPENING && phaseTime>=1.2) {

        phase = DWELL;

        phaseTime = 0;
    }

    else if(phase==DWELL && phaseTime>=8) {

        if(stopIndex==GOAL &&
           (area==COACH || riderStation==GOAL)) {

            return;
        }

        phase = CLOSING;

        phaseTime = 0;
    }

    else if(phase==CLOSING && phaseTime>=1.2) {

        phase = TRAVEL;

        phaseTime = 0;
    }

    else if(phase==TRAVEL && phaseTime>=10) {

        if(area==COACH) {

            stopIndex = std::min(GOAL,stopIndex+1);
        }

        else {

            stopIndex = riderStation==GOAL?GOAL:START;
        }

        phase = OPENING;

        phaseTime = 0;
    }
}

// ========================================
// MANUAL TRAIN DRIVER MODE
// ========================================

void startDriver() {

    resetGame();

    mode = DRIVER;

    area = COACH;

    ticket = paid = true;

    phase = DWELL;

    thirdPerson = false;

    say("Driver ready. E to depart, W to accelerate.");
}

void driverInteract() {

    if(driverDone) return;

    if(phase==DWELL) {

        phase = CLOSING;

        phaseTime = 0;

        throttle = 0;

        say("Doors closing. Prepare to depart.");
    }

    else if(phase==TRAVEL) {

        say("Stop at the next station before opening doors.");
    }
}

void updateDriver(double dt) {

    if(driverDone) return;

    phaseTime += dt;

    if(phase==CLOSING && phaseTime>=1.2) {

        phase = TRAVEL;

        phaseTime = 0;

        driveDist = 0;
    }

    if(phase==OPENING && phaseTime>=1.2) {

        phase = DWELL;

        phaseTime = 0;

        if(stopIndex==GOAL) {

            driverDone = true;

            say("Agargaon reached. Driver mission complete!");
        }
    }

    if(phase!=TRAVEL) {

        speed = 0;

        return;
    }

    if(!droneFlight && !showMap && !drone) {

        if(held['w'] || arrowHeld[2]) {

            throttle = clampD(
                throttle+dt*.8,0,1
            );
        }

        if(held['s'] || arrowHeld[3]) {

            throttle = clampD(
                throttle-dt*2,0,1
            );
        }

        driverBrake = held['x']?1.0:
            ((held['s']||arrowHeld[3])?.65:0);
    }

    else {

        throttle = 0;

        driverBrake = .65;
    }

    if(driverBrake>0) {

        throttle = 0;
    }

    speed = clampD(
        speed+(throttle*3.4-driverBrake*6.2-.18)*dt,
        0,22.2
    );

    double remaining = SPACING-driveDist;

    if(remaining<=speed*dt+.005 && speed>0) {

        int points =
            speed<2.0?100:
            speed<6.0?60:25;

        driverScore += points;

        driveDist = 0;

        speed = 0;

        throttle = 0;

        driverBrake = 0;

        stopIndex = std::min(GOAL,stopIndex+1);

        riderStation = stopIndex;

        phase = OPENING;

        phaseTime = 0;

        say(
            points==100?
            "Excellent smooth stop! +100":
            "Station reached. Safety stop assisted."
        );
    }

    else {

        driveDist = std::min(
            SPACING,driveDist+speed*dt
        );
    }
}

// ========================================
// DRONE TARGETS
// ========================================

void spawnTargets() {

    targets.clear();

    droneHits = 0;

    int n = std::min(8+droneRound-1,14);

    for(int i=0;i<n;++i) {

        double a = i*2*PI/n+.35;

        Target t = {
            22*std::sin(a),
            24.5+((i*7)%5)*2.0,
            droneBase+28*std::cos(a),
            true
        };

        targets.push_back(t);
    }
}

void toggleDrone() {

    if(droneFlight) {

        droneFlight = false;

        beamTime = 0;

        say("Drone docked. Returned to previous mode.");

        return;
    }

    droneFlight = true;

    drone = false;

    droneBase =
        (mode==DRIVER?
         stopIndex-START:
         riderStation-START)*SPACING;

    dxFly = 0;
    dyFly = 27;
    dzFly = droneBase-43;

    droneYaw = 0;
    dronePitch = 0;

    beamTime = 0;
    shotTimer = 0;

    droneRound = 1;

    spawnTargets();

    say("Drone training: Aim at glowing targets and press SPACE.");
}

void drawTarget(const Target &t,int i) {

    if(!t.live) return;

    glPushMatrix();

    glTranslated(
        t.x,
        t.y+.45*std::sin(animation*2+i),
        t.z
    );

    glRotated(animation*48+i*26,0,1,0);

    oval(0,0,0,.74,.55,.74,DARK);

    for(int j=-1;j<=1;j+=2) {

        for(int k=-1;k<=1;k+=2) {

            rod(0,0,0,
                j*1.1,.12,k*1.1,.085,SILVER);

            oval(j*1.1,.16,k*1.1,
                 .49,.10,.49,DARK);

            glPushMatrix();

            glTranslated(j*1.1,.22,k*1.1);

            glRotated(
                animation*1100+j*30,0,1,0
            );

            box(0,0,0,.87,.035,.10,SILVER);

            glPopMatrix();
        }
    }

    glPushAttrib(GL_ENABLE_BIT);

    glDisable(GL_LIGHTING);

    oval(0,0,0,.40,.40,.40,RED);

    glPopAttrib();

    glPopMatrix();
}

// ========================================
// PLAYER DRONE MODEL
// ========================================

void drawDroneModel(double x,double y,double z) {

    glPushMatrix();

    glTranslated(x,y,z);

    glRotated(droneYaw,0,1,0);

    oval(0,0,0,.52,.27,.65,YELLOW);

    box(0,.02,.50,.62,.30,.10,DARK);

    box(0,.04,.56,.43,.12,.035,CYAN);

    for(int a=-1;a<=1;a+=2) {

        for(int b=-1;b<=1;b+=2) {

            rod(0,0,0,
                a*.84,.04,b*.72,.07,SILVER);

            oval(a*.84,.06,b*.72,
                 .36,.08,.36,DARK);

            glPushMatrix();

            glTranslated(a*.84,.13,b*.72);

            glRotated(animation*1200,0,1,0);

            box(0,0,0,.66,.025,.10,CYAN);

            glPopMatrix();
        }
    }

    glPopMatrix();
}

// ========================================
// FICTIONAL ENERGY SHOOTING GAME
// ========================================

void firePulse() {

    if(!droneFlight || shotTimer>0 ||
       paused || showMap) {

        return;
    }

    shotTimer = .22;

    beamTime = .11;

    double a = droneYaw*DEG;
    double b = dronePitch*DEG;

    double vx = std::sin(a)*std::cos(b);

    double vy = std::sin(b);

    double vz = std::cos(a)*std::cos(b);

    double best = 95;

    int hit = -1;

    for(size_t i=0;i<targets.size();++i) {

        if(!targets[i].live) continue;

        Target &t = targets[i];

        double x = t.x-dxFly;

        double y =
            t.y+.45*std::sin(animation*2+i)
            -(dyFly+.17);

        double z = t.z-dzFly;

        double d = x*vx+y*vy+z*vz;

        double miss = x*x+y*y+z*z-d*d;

        if(d>0 && d<best && miss<4.0) {

            best = d;

            hit = int(i);
        }
    }

    beamX = dxFly+best*vx;

    beamY = dyFly+.17+best*vy;

    beamZ = dzFly+best*vz;

    if(hit>=0) {

        targets[hit].live = false;

        ++droneHits;

        droneScore += 100;

        say("Target cleared! +100 points");
    }

    if(droneHits==int(targets.size())) {

        say("Course cleared! N: Next round | F3: Return");
    }
}

void updateDrone(double dt) {

    if(showMap || paused) return;

    droneYaw +=
        ((arrowHeld[0]?1:0)-
         (arrowHeld[1]?1:0))*85*dt;

    dronePitch = clampD(
        dronePitch+
        ((arrowHeld[2]?1:0)-
         (arrowHeld[3]?1:0))*65*dt,
        -65,65
    );

    double a = droneYaw*DEG;

    double f =
        (held['w']?1:0)-(held['s']?1:0);

    double side =
        (held['d']?1:0)-(held['a']?1:0);

    double v = held['z']?23:12;

    dxFly = clampD(
        dxFly+
        (f*std::sin(a)-side*std::cos(a))*v*dt,
        -65,65
    );

    dzFly = clampD(
        dzFly+
        (f*std::cos(a)+side*std::sin(a))*v*dt,
        droneBase-75,droneBase+75
    );

    dyFly = clampD(
        dyFly+
        ((held['q']?1:0)-(held['e']?1:0))*8*dt,
        21,65
    );

    shotTimer = std::max(0.0,shotTimer-dt);

    beamTime = std::max(0.0,beamTime-dt);

    if(held[' ']) {

        firePulse();
    }
}

// ========================================
// CAMERA SYSTEM
// ========================================

void camera() {

    double base = localStationBase();

    if(droneFlight) {

        double a = droneYaw*DEG;

        double b = dronePitch*DEG;

        gluLookAt(
            dxFly,dyFly+.17,dzFly,

            dxFly+std::sin(a)*std::cos(b),

            dyFly+.17+std::sin(b),

            dzFly+std::cos(a)*std::cos(b),

            0,1,0
        );

        return;
    }

    if(drone || area==FINISHED) {

        double focus =
            (mode==DRIVER || area==COACH)?
            trainZ():base;

        double a = orbit*DEG;

        gluLookAt(
            65*std::sin(a),
            41,
            focus+70*std::cos(a),

            0,9,focus,

            0,1,0
        );

        return;
    }

    if(mode==DRIVER) {

        double front =
            trainZ()+carZ(0)+4.91;

        if(thirdPerson) {

            gluLookAt(
                13,17,front-12,

                TRAIN_X,11.2,front+17,

                0,1,0
            );
        }

        else {

            gluLookAt(
                TRAIN_X,PLATFORM+1.72,front-.70,

                TRAIN_X,PLATFORM+1.60,front+80,

                0,1,0
            );
        }

        return;
    }

    double x,y,z;

    playerPosition(x,y,z);

    double a = yaw*DEG;

    double fx = std::sin(a);

    double fz = std::cos(a);

    if(thirdPerson && area!=COACH) {

        double dist = area==STREET?5.5:2.5;

        double cx = x-fx*dist;

        double cz = z-fz*dist;

        if(area==HALL || area==DECK) {

            cx = clampD(
                cx,area==DECK?5.46:-10.5,10.55
            );

            cz = clampD(cz,base-25,base+26);
        }

        if(std::hypot(cx-x,cz-z)<.5) {

            cx = x-fx*.6;

            cz = z-fz*.6;
        }

        gluLookAt(
            cx,y+2.75,cz,

            x+fx*1.2,y+1.20,z+fz*1.2,

            0,1,0
        );
    }

    else if(thirdPerson && area==COACH) {

        gluLookAt(
            x,y+2.15,z-fz*1.15,

            x+fx*.50,y+1.40,z+fz*.50,

            0,1,0
        );
    }

    else {

        gluLookAt(
            x,y+1.70,z,

            x+fx,y+1.665,z+fz,

            0,1,0
        );
    }
}

// ========================================
// STATION INFORMATION
// ========================================

std::string serviceMessage() {

    char buf[150];

    if(mode==DRIVER && phase==TRAVEL) {

        std::sprintf(
            buf,
            "Next: %s | %.0f km/h | %.0f m",

            stations[std::min(GOAL,stopIndex+1)],

            speed*3.6,

            SPACING-driveDist
        );
    }

    else if(mode==DRIVER && phase==DWELL) {

        std::sprintf(
            buf,
            "%s | Doors open | E to depart",
            stations[stopIndex]
        );
    }

    else if(phase==TRAVEL) {

        int next = std::min(GOAL,stopIndex+1);

        std::sprintf(
            buf,
            "Next: %s | %d s",

            stations[next],

            int(std::ceil(
                std::max(0.0,10-phaseTime)
            ))
        );
    }

    else if(phase==OPENING) {

        std::sprintf(
            buf,
            "%s | Doors opening",
            stations[stopIndex]
        );
    }

    else if(phase==CLOSING) {

        std::sprintf(
            buf,
            "%s | Stand clear",
            stations[stopIndex]
        );
    }

    else if(stopIndex==GOAL && area==COACH) {

        std::sprintf(
            buf,
            "Agargaon | Doors open - press E to exit"
        );
    }

    else {

        std::sprintf(
            buf,
            "%s | Doors close in %d s",

            stations[stopIndex],

            int(std::ceil(
                std::max(0.0,8-phaseTime)
            ))
        );
    }

    return buf;
}

void drawStop(int index) {

    glPushMatrix();

    glTranslated(0,0,(index-START)*SPACING);

    glCallList(architecture);

    bool present =
        index==stopIndex && phase!=TRAVEL;

    platformDoors(present?doorOpen():0);

    label(
        5.4,13.20,4.14,
        present?serviceMessage().c_str():
        "MOTIJHEEL | MRT 6",
        YELLOW
    );

    label(
        7.7,5.78,34.15,
        stations[index],WHITE
    );

    double a = animation*PI/30;

    rod(
        7.5,13.08,-9.81,

        7.5+.46*std::sin(a),

        13.08+.46*std::cos(a),

        -9.81,.019,DARK
    );

    rod(
        7.5,13.08,-9.79,

        7.5+.27*std::sin(a/12+1),

        13.08+.27*std::cos(a/12+1),

        -9.79,.028,DARK
    );

    if(index==GOAL) {

        box(8,10.61,24,.72,1.22,.68,SILVER);

        box(8,12.62,24,3.8,.54,.15,GREEN);

        label(
            6.4,12.52,24.11,
            "EXIT | TAP OUT",WHITE
        );
    }

    glPopMatrix();
}

// ========================================
// MISSION MARKER
// ========================================

void marker() {

    if(mode==DRIVER || droneFlight ||
       !guided || area==COACH ||
       area==ESCALATOR || area==FINISHED) {

        return;
    }

    double x,y,z;

    objectivePoint(x,y,z);

    z += localStationBase();

    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);

    glDisable(GL_LIGHTING);

    glPushMatrix();

    glTranslated(
        x,y+.55+.12*std::sin(animation*3),z
    );

    glRotated(90,1,0,0);

    paint(YELLOW);

    glutSolidCone(.19,.36,12,1);

    glPopMatrix();

    glPopAttrib();
}

// ========================================
// HEADS UP DISPLAY
// ========================================

void text2(int x,int y,
           const std::string &s,Color c) {

    paint(c);

    glRasterPos2i(x,y);

    for(size_t i=0;i<s.size();++i) {

        glutBitmapCharacter(
            GLUT_BITMAP_8_BY_13,s[i]
        );
    }
}

void hud() {

    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);

    glDisable(GL_DEPTH_TEST);

    glDisable(GL_LIGHTING);

    glDisable(GL_FOG);

    glMatrixMode(GL_PROJECTION);

    glPushMatrix();

    glLoadIdentity();

    gluOrtho2D(0,width,0,height);

    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();

    glLoadIdentity();

    // Header

    paint(DARK);

    glRecti(0,height-68,width,height);

    text2(
        14,height-19,
        "DHAKA METRO / BANANA RANGER 3D",WHITE
    );

    text2(14,height-40,objective(),YELLOW);

    if(droneFlight) {

        text2(
            14,height-58,
            "Aerial training | Q up | E down | Arrows aim",
            WHITE
        );
    }

    else if(mode==DRIVER || area==COACH) {

        text2(
            14,height-58,
            serviceMessage(),WHITE
        );
    }

    else {

        text2(
            14,height-58,
            guided?
            "Guided mode | Follow the yellow marker":
            "Challenge mode | Use station signs",
            WHITE
        );
    }

    // Bottom controls

    paint(DARK);

    glRecti(0,0,width,42);

    if(droneFlight) {

        text2(
            12,24,
            "WASD fly | Q/E altitude | Arrows aim | SPACE fire | N next | F3 return",
            WHITE
        );
    }

    else if(mode==DRIVER) {

        text2(
            12,24,
            "W throttle | S brake | X emergency | E depart | C camera | F3 drone",
            WHITE
        );
    }

    else {

        text2(
            12,24,
            "WASD walk | Arrows turn | E interact | Z run | SPACE jump | C camera | F2 driver | F3 drone",
            WHITE
        );
    }

    char status[180];

    std::sprintf(
        status,

        "Ticket: %s | Gate: %s | Time: %d:%02d%s",

        ticket?"Agargaon":"none",

        paid?"validated":"pending",

        int(elapsed)/60,

        int(elapsed)%60,

        paused?" PAUSED":""
    );

    if(droneFlight) {

        std::sprintf(
            status,

            "Round %d | Targets %d/%d | Score %d | Altitude %.1f",

            droneRound,

            droneHits,

            int(targets.size()),

            droneScore,

            dyFly
        );
    }

    else if(mode==DRIVER) {

        std::sprintf(
            status,

            "Speed %.1f km/h | Power %.0f%% | Distance %.0f m | Score %d",

            speed*3.6,

            100*throttle,

            phase==TRAVEL?SPACING-driveDist:0,

            driverScore
        );
    }

    text2(12,7,status,YELLOW);

    // Drone aiming crosshair

    if(droneFlight) {

        int x = width/2;
        int y = height/2;

        paint(CYAN);

        glBegin(GL_LINES);

        glVertex2i(x-18,y);
        glVertex2i(x-5,y);

        glVertex2i(x+5,y);
        glVertex2i(x+18,y);

        glVertex2i(x,y-18);
        glVertex2i(x,y-5);

        glVertex2i(x,y+5);
        glVertex2i(x,y+18);

        glEnd();

        if(droneHits==int(targets.size())) {

            text2(
                x-104,y+32,
                "COURSE CLEARED! PRESS N",
                YELLOW
            );
        }
    }

    // Train speedometer

    if(mode==DRIVER &&
       !droneFlight &&
       !thirdPerson && !drone) {

        int x = width/2-150;

        paint(DARK);

        glRecti(x,42,x+300,120);

        text2(
            x+12,100,
            "DRIVER CONSOLE",CYAN
        );

        char b[100];

        std::sprintf(
            b,
            "%.0f km/h | Power %d%%",
            speed*3.6,int(throttle*100)
        );

        text2(x+12,79,b,WHITE);

        paint(GLASS);

        glRecti(x+12,53,x+288,64);

        paint(GREEN);

        glRecti(
            x+12,53,
            x+12+int(276*speed/22.2),64
        );
    }

    // Notification message

    if(tipTime>0) {

        paint(DARK);

        glRecti(
            8,48,std::min(width-8,690),74
        );

        text2(17,57,tip,WHITE);
    }

    // Ticket purchase menu

    if(ticketMenu) {

        int x = width/2-175;

        int y = height/2+77;

        paint(DARK);

        glRecti(x,y-159,x+350,y);

        text2(
            x+15,y-23,
            "TICKET VENDING MACHINE",
            WHITE
        );

        text2(
            x+15,y-43,
            "Select your destination",
            SILVER
        );

        const char *options[] = {
            "Pallabi",
            "Mirpur 10",
            "Agargaon"
        };

        for(int i=0;i<3;++i) {

            std::string row =
                destinationChoice==i?"> ":"  ";

            text2(
                x+22,y-67-i*21,

                row+options[i],

                destinationChoice==i?
                YELLOW:WHITE
            );
        }

        text2(
            x+15,y-145,
            "Up/Down choose | Enter buy | Esc back",
            WHITE
        );
    }

    // Route map

    if(showMap) {

        int top = height-78;

        paint(DARK);

        glRecti(12,top-320,292,top);

        text2(
            24,top-21,
            "MRT LINE 6 | ROUTE MAP",WHITE
        );

        paint(GREEN);

        glRecti(28,top-296,32,top-42);

        for(int i=0;i<16;++i) {

            int y = top-42-i*17;

            Color c =
                i==GOAL?YELLOW:
                (i==stopIndex?SEAT:WHITE);

            paint(c);

            glRecti(26,y-4,34,y+4);

            text2(46,y-4,stations[i],c);
        }
    }

    // Mission completion screen

    if((area==FINISHED || driverDone) &&
       !droneFlight) {

        int x = width/2-180;

        int y = height/2;

        paint(GREEN);

        glRecti(x,y-27,x+360,y+48);

        text2(
            x+20,y+22,
            "MISSION COMPLETE | AGARGAON",
            WHITE
        );

        text2(
            x+20,y-5,
            mode==DRIVER?
            "Driver route complete. F2 to replay.":
            "Ticket validated. Press R to restart.",
            WHITE
        );
    }

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);

    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glPopAttrib();
}

// ========================================
// MAIN RENDERING
// ========================================

void display() {

    glClear(
        GL_COLOR_BUFFER_BIT|
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);

    glLoadIdentity();

    camera();

    GLfloat light[] = {
        -.46f,.86f,.37f,0
    };

    glLightfv(
        GL_LIGHT0,GL_POSITION,light
    );

    glCallList(surroundings);

    double focus =
        droneFlight?droneBase:

        (mode==DRIVER || area==COACH)?
        trainZ():localStationBase();

    for(int i=START;i<=GOAL;++i) {

        if(std::fabs(
            (i-START)*SPACING-focus
        )<230) {

            drawStop(i);
        }
    }

    // Draw metro train

    glPushMatrix();

    glTranslated(0,0,trainZ());

    for(int i=0;i<6;++i) {

        car(i,doorOpen());
    }

    glPopMatrix();

    // Draw controllable character

    drawPlayer();

    // Draw aerial drone course

    if(droneFlight) {

        for(size_t i=0;i<targets.size();++i) {

            drawTarget(targets[i],int(i));
        }

        double a = droneYaw*DEG;

        drawDroneModel(
            dxFly+std::sin(a),

            dyFly-.65,

            dzFly+std::cos(a)
        );

        if(beamTime>0) {

            glPushAttrib(GL_ENABLE_BIT|GL_LINE_BIT);

            glDisable(GL_LIGHTING);

            paint(CYAN);

            glLineWidth(3);

            glBegin(GL_LINES);

            glVertex3d(
                dxFly,dyFly-.32,dzFly
            );

            glVertex3d(
                beamX,beamY,beamZ
            );

            glEnd();

            glPopAttrib();
        }
    }

    marker();

    hud();

    glutSwapBuffers();
}

void reshape(int w,int h) {

    width = std::max(1,w);

    height = std::max(1,h);

    glViewport(0,0,width,height);

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    gluPerspective(
        64.0,
        double(width)/height,
        .10,600
    );

    glMatrixMode(GL_MODELVIEW);
}

// ========================================
// KEYBOARD CONTROLS
// ========================================

unsigned char lowerKey(unsigned char k) {

    return k>='A' && k<='Z'?
        k-'A'+'a':k;
}

void keyboard(unsigned char k,int,int) {

    k = lowerKey(k);

    bool fresh = !held[k];

    held[k] = true;

    if(!fresh) return;

    if(ticketMenu) {

        if(k==13) chooseTicket();

        if(k==27) ticketMenu = false;

        return;
    }

    if(k==27) {

        if(droneFlight) {

            toggleDrone();
        }

        else {

            std::exit(0);
        }

        return;
    }

    if(k=='p') {

        paused = !paused;

        return;
    }

    if(k=='m') {

        showMap = !showMap;

        return;
    }

    if(k=='r') {

        if(mode==DRIVER) {

            startDriver();
        }

        else {

            resetGame();
        }

        return;
    }

    if(paused || showMap) return;

    if(droneFlight) {

        if(k==' ') {

            firePulse();
        }

        if(k=='n' &&
           droneHits==int(targets.size())) {

            ++droneRound;

            spawnTargets();

            say("Next training round!");
        }

        return;
    }

    switch(k) {

        case 'h':

            guided = !guided;

            break;

        case 'c':

            thirdPerson = !thirdPerson;

            drone = false;

            break;

        case 'v':

            drone = !drone;

            break;

        case 'e':

            if(mode==DRIVER) {

                driverInteract();
            }

            else {

                interact();
            }

            break;

        case ' ':

            if(mode==PASSENGER &&
               (area==STREET ||
                area==HALL ||
                area==DECK) &&
               jumpY<=.001 && !drone) {

                jumpV = 4.2;
            }

            break;
    }

    glutPostRedisplay();
}

void keyUp(unsigned char k,int,int) {

    held[lowerKey(k)] = false;
}

int arrowIndex(int k) {

    if(k==GLUT_KEY_LEFT) return 0;

    if(k==GLUT_KEY_RIGHT) return 1;

    if(k==GLUT_KEY_UP) return 2;

    if(k==GLUT_KEY_DOWN) return 3;

    return -1;
}

void arrows(int k,int,int) {

    // F1 = Passenger mode

    if(k==GLUT_KEY_F1) {

        resetGame();

        return;
    }

    // F2 = Train driver mode

    if(k==GLUT_KEY_F2) {

        startDriver();

        return;
    }

    // F3 = Drone mode

    if(k==GLUT_KEY_F3) {

        if(!ticketMenu && !paused) {

            toggleDrone();
        }

        return;
    }

    int i = arrowIndex(k);

    if(i<0) return;

    if(ticketMenu) {

        if(i==2) {

            destinationChoice =
                (destinationChoice+2)%3;
        }

        if(i==3) {

            destinationChoice =
                (destinationChoice+1)%3;
        }

        return;
    }

    arrowHeld[i] = true;
}

void arrowUp(int k,int,int) {

    int i = arrowIndex(k);

    if(i>=0) {

        arrowHeld[i] = false;
    }
}

// ========================================
// GAME LOOP AND ANIMATIONS
// ========================================

void tick(int) {

    int now = glutGet(GLUT_ELAPSED_TIME);

    double dt = clampD(
        (now-lastTime)/1000.0,0,.10
    );

    lastTime = now;

    if(!paused && !showMap) {

        animation += dt;

        if(area!=FINISHED && !driverDone) {

            elapsed += dt;
        }

        tipTime = std::max(0.0,tipTime-dt);

        if(droneFlight) {

            updateDrone(dt);
        }

        else if(mode==DRIVER) {

            if(drone) {

                orbit +=
                    ((arrowHeld[0]?1:0)-
                     (arrowHeld[1]?1:0))*55*dt;
            }

            updateDriver(dt);
        }

        else if(area!=FINISHED) {

            updateService(dt);

            if(area==ESCALATOR) {

                liftProgress = std::min(
                    1.0,liftProgress+dt/4.5
                );

                if(liftProgress>=1) {

                    area = DECK;

                    px = 6.1;

                    pz = -16;

                    yaw = 90;

                    say("Platform. Approach a door and press E.");
                }
            }

            if(!ticketMenu) {

                if(drone) {

                    orbit +=
                        ((arrowHeld[0]?1:0)-
                         (arrowHeld[1]?1:0))*55*dt;
                }

                else {

                    yaw +=
                        ((arrowHeld[0]?1:0)-
                         (arrowHeld[1]?1:0))*110*dt;

                    double f =
                        (held['w']||arrowHeld[2]?1:0)
                        -(held['s']||arrowHeld[3]?1:0);

                    double a =
                        (held['d']?1:0)-
                        (held['a']?1:0);

                    double mag = std::hypot(f,a);

                    double v = held['z']?6.5:3.7;

                    if(mag>0 && area!=ESCALATOR) {

                        walk(
                            f/mag*v*dt,

                            a/mag*v*dt
                        );

                        moveAnim +=
                            dt*(held['z']?13:8);
                    }

                    walkBlend = clampD(
                        walkBlend+
                        (mag>0?1:-1)*dt*6,
                        0,1
                    );
                }
            }

            // Jump physics

            if(jumpY>0 || jumpV>0) {

                jumpY += jumpV*dt;

                jumpV -= 9.8*dt;

                if(jumpY<=0) {

                    jumpY = 0;

                    jumpV = 0;
                }
            }
        }

        else if(drone || area==FINISHED) {

            orbit +=
                ((arrowHeld[0]?1:0)-
                 (arrowHeld[1]?1:0))*55*dt;
        }
    }

    glutPostRedisplay();

    glutTimerFunc(16,tick,0);
}

// ========================================
// MAIN FUNCTION
// ========================================

int main(int argc,char **argv) {

    glutInit(&argc,argv);

    glutInitDisplayMode(
        GLUT_DOUBLE|
        GLUT_RGB|
        GLUT_DEPTH
    );

    glutInitWindowSize(width,height);

    glutInitWindowPosition(80,50);

    glutCreateWindow(
        "Dhaka Metro - Banana Ranger 3D"
    );

    quad = gluNewQuadric();

    if(!quad) return 1;

    gluQuadricNormals(quad,GLU_SMOOTH);

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);

    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(
        GL_FRONT_AND_BACK,
        GL_AMBIENT_AND_DIFFUSE
    );

    glLightModeli(
        GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE
    );

    // Environmental lighting

    GLfloat ambient[] = {
        .49f,.50f,.51f,1
    };

    GLfloat sun[] = {
        .80f,.78f,.70f,1
    };

    glLightModelfv(
        GL_LIGHT_MODEL_AMBIENT,ambient
    );

    glLightfv(
        GL_LIGHT0,GL_DIFFUSE,sun
    );

    // Sky and fog

    GLfloat sky[] = {
        .73f,.84f,.90f,1
    };

    glClearColor(
        sky[0],sky[1],sky[2],1
    );

    glEnable(GL_FOG);

    glFogi(GL_FOG_MODE,GL_LINEAR);

    glFogfv(GL_FOG_COLOR,sky);

    glFogf(GL_FOG_START,105);

    glFogf(GL_FOG_END,330);

    // Cache station architecture

    architecture = glGenLists(1);

    surroundings = glGenLists(1);

    if(!architecture || !surroundings) {

        return 1;
    }

    glNewList(architecture,GL_COMPILE);

    stationShell();

    glEndList();

    // Cache city environment

    glNewList(surroundings,GL_COMPILE);

    trackAndCity();

    glEndList();

    // Initialize the game

    resetGame();

    // Register callbacks

    glutDisplayFunc(display);

    glutReshapeFunc(reshape);

    glutKeyboardFunc(keyboard);

    glutKeyboardUpFunc(keyUp);

    glutSpecialFunc(arrows);

    glutSpecialUpFunc(arrowUp);

    glutIgnoreKeyRepeat(1);

    lastTime = glutGet(GLUT_ELAPSED_TIME);

    glutTimerFunc(16,tick,0);

    glutMainLoop();

    return 0;
}
