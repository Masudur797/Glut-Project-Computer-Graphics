

                                                                                      // HIGHWAY RACER 3D
                                                                                   // Computer Graphics Project
                                                                                // C++ | OpenGL | GLUT


#define NOMINMAX

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>

using namespace std;

const float PI = 3.14159265359f;


// DATA STRUCTURES


struct Color {
    float r, g, b;
};

struct Traffic {
    float s;
    float x;
    float target;
    float velocity;
    float changeTime;
    Color paint;
};

struct Pickup {
    float s;
    int lane;
    int type;
};

struct Obstacle {
    float s;
    int lane;
};

enum GameState {
    MENU,
    GARAGE,
    PLAYING,
    PAUSED,
    GAMEOVER
};

GameState state = MENU;

vector<Traffic> traffic;
vector<Pickup> pickups;
vector<Obstacle> obstacles;


// GLOBAL VARIABLES

int winW = 1200;
int winH = 750;

int menuIndex = 0;
int selectedCar = 0;
int cameraMode = 0;

int playerLane = 1;
int score = 0;
int highScore = 0;
int coins = 0;
int level = 1;

int lastTime = 0;

float distanceRun = 0;
float playerX = 0;
float speed = 22;
float targetSpeed = 22;

float fuel = 100;
float health = 100;
float nitro = 100;

float wheelAngle = 0;
float coinAngle = 0;

float trafficTimer = 0;
float pickupTimer = 0;
float obstacleTimer = 0;
float boostTime = 0;
float hitCooldown = 0;

bool night = false;
bool soundEnabled = true;

const float lanes[3] = {
    -3.6f, 0.0f, 3.6f
};

const Color carColors[] = {
    {0.05f, 0.35f, 0.95f},
    {0.95f, 0.08f, 0.10f},
    {0.98f, 0.72f, 0.05f},
    {0.12f, 0.80f, 0.35f},
    {0.75f, 0.75f, 0.80f}
};

const string carNames[] = {
    "BLUE THUNDER",
    "RED FALCON",
    "GOLDEN VIPER",
    "GREEN PHANTOM",
    "SILVER STORM"
};

// ==============================================
// UTILITY FUNCTIONS
// ==============================================

float clampValue(float v, float lo, float hi) {
    return max(lo, min(hi, v));
}

float randomFloat(float lo, float hi) {
    return lo + (hi - lo) *
        (float(rand()) / float(RAND_MAX));
}

void color(Color c) {
    glColor3f(c.r, c.g, c.b);
}

// ==============================================
// HIGH SCORE FILE SYSTEM
// ==============================================

void loadHighScore() {
    ifstream file("highscore.txt");

    if(file) {
        file >> highScore;
        highScore = max(0, highScore);
    }
}

void saveHighScore() {
    highScore = max(score, highScore);

    ofstream file("highscore.txt");

    if(file) {
        file << highScore;
    }
}

// ==============================================
// SOUND EFFECT GENERATOR
// No external audio files required
// ==============================================

#ifdef _WIN32

vector<unsigned char> sounds[5];

void write16(vector<unsigned char>& v, int n) {
    v.push_back(n & 255);
    v.push_back((n >> 8) & 255);
}

void write32(vector<unsigned char>& v, int n) {
    for(int i = 0; i < 4; i++) {
        v.push_back((n >> (8 * i)) & 255);
    }
}

void writeTag(vector<unsigned char>& v,
              const char* s) {

    for(int i = 0; i < 4; i++) {
        v.push_back(s[i]);
    }
}

void makeSound(vector<unsigned char>& v,
               float startHz,
               float endHz,
               float duration) {

    const int rate = 22050;
    int count = int(rate * duration);
    int bytes = count * 2;

    v.clear();

    writeTag(v, "RIFF");
    write32(v, 36 + bytes);
    writeTag(v, "WAVE");

    writeTag(v, "fmt ");
    write32(v, 16);
    write16(v, 1);
    write16(v, 1);
    write32(v, rate);
    write32(v, rate * 2);
    write16(v, 2);
    write16(v, 16);

    writeTag(v, "data");
    write32(v, bytes);

    float phase = 0;

    for(int i = 0; i < count; i++) {

        float t = float(i) / count;

        float hz = startHz +
                   (endHz - startHz) * t;

        phase += 2 * PI * hz / rate;

        float envelope =
            min(1.0f, t * 40) * (1 - t);

        int sample =
            int(10000 * sin(phase) * envelope);

        write16(v, sample & 65535);
    }
}

#endif

void initSounds() {

#ifdef _WIN32

    makeSound(sounds[0], 650, 1250, 0.16f);
    makeSound(sounds[1], 220, 45, 0.35f);
    makeSound(sounds[2], 180, 650, 0.32f);
    makeSound(sounds[3], 440, 440, 0.25f);
    makeSound(sounds[4], 450, 900, 0.22f);

#endif
}

void playSound(int type) {

    if(!soundEnabled || type < 0 || type > 4)
        return;

#ifdef _WIN32

    if(!sounds[type].empty()) {

        PlaySoundA(
            reinterpret_cast<LPCSTR>(
                &sounds[type][0]
            ),
            NULL,
            SND_MEMORY |
            SND_ASYNC |
            SND_NODEFAULT
        );
    }

#endif
}

// ==============================================
// CURVED HIGHWAY MATHEMATICS
// ==============================================

float roadCenter(float s) {

    return 9.0f * sin(s * 0.018f)
         + 4.0f * sin(s * 0.007f);
}

float roadSlope(float s) {

    return 9.0f * 0.018f *
               cos(s * 0.018f)

         + 4.0f * 0.007f *
               cos(s * 0.007f);
}

float roadX(float s, float offset = 0) {

    return roadCenter(s)
         - roadCenter(distanceRun)
         + offset;
}

float roadZ(float s) {
    return distanceRun - s;
}

float roadYaw(float s) {

    return -atan(roadSlope(s)) *
           180.0f / PI;
}

bool isBridge(float s) {

    float p = fmod(s + 4200.0f, 420.0f);

    return p >= 100 && p < 170;
}

bool isTunnel(float s) {

    float p = fmod(s + 4200.0f, 420.0f);

    return p >= 260 && p < 325;
}

// ==============================================
// BASIC 3D SHAPES
// ==============================================

void box(float x, float y, float z,
         float w, float h, float d, Color c) {

    glPushMatrix();

    glTranslatef(x, y, z);
    glScalef(w, h, d);

    color(c);

    glutSolidCube(1);

    glPopMatrix();
}

void sphere(float x, float y, float z,
            float radius, Color c) {

    glPushMatrix();

    glTranslatef(x, y, z);

    color(c);

    glutSolidSphere(radius, 14, 10);

    glPopMatrix();
}

void cone(float x, float y, float z,
          float radius, float height, Color c) {

    glPushMatrix();

    glTranslatef(x, y, z);
    glRotatef(-90, 1, 0, 0);

    color(c);

    glutSolidCone(radius, height, 16, 8);

    glPopMatrix();
}

// ==============================================
// CUSTOM POLYGON FACE
// ==============================================

void face3D(const float a[3],
            const float b[3],
            const float c[3],
            const float d[3]) {

    float ux = b[0] - a[0];
    float uy = b[1] - a[1];
    float uz = b[2] - a[2];

    float vx = c[0] - a[0];
    float vy = c[1] - a[1];
    float vz = c[2] - a[2];

    glNormal3f(
        uy * vz - uz * vy,
        uz * vx - ux * vz,
        ux * vy - uy * vx
    );

    glVertex3fv(a);
    glVertex3fv(b);
    glVertex3fv(c);
    glVertex3fv(d);
}

// ==============================================
// TAPERED SPORTS CAR BODY
// ==============================================

void bodyShape(float bottomY, float topY,
               float bottomW, float topW,
               float frontZ, float rearZ,
               float topFront, float topRear,
               Color c) {

    float p[8][3] = {

        {-bottomW, bottomY, frontZ},
        { bottomW, bottomY, frontZ},
        { bottomW, bottomY, rearZ},
        {-bottomW, bottomY, rearZ},

        {-topW, topY, topFront},
        { topW, topY, topFront},
        { topW, topY, topRear},
        {-topW, topY, topRear}
    };

    color(c);

    glBegin(GL_QUADS);

    face3D(p[0], p[1], p[2], p[3]);
    face3D(p[4], p[7], p[6], p[5]);

    face3D(p[0], p[4], p[5], p[1]);
    face3D(p[3], p[2], p[6], p[7]);

    face3D(p[0], p[3], p[7], p[4]);
    face3D(p[1], p[5], p[6], p[2]);

    glEnd();
}

// ==============================================
// CAR SHADOW
// ==============================================

void carShadow(float x, float z, float yaw) {

    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    glPushMatrix();

    glTranslatef(x, 0.035f, z);
    glRotatef(yaw, 0, 1, 0);

    glColor4f(0, 0, 0, 0.38f);

    glBegin(GL_TRIANGLE_FAN);

    glVertex3f(0, 0, 0);

    for(int i = 0; i <= 40; i++) {

        float a = i * 2 * PI / 40;

        glVertex3f(
            cos(a) * 1.22f,
            0,
            sin(a) * 2.15f
        );
    }

    glEnd();

    glPopMatrix();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// ==============================================
// SPORTS CAR WHEEL
// ==============================================

void wheel(float x, float z, float rotation) {

    glPushMatrix();

    glTranslatef(x, 0.39f, z);

    glRotatef(90, 0, 1, 0);
    glRotatef(rotation, 0, 0, 1);

    // Rubber tyre
    color({0.025f, 0.028f, 0.035f});

    glutSolidTorus(0.13, 0.26, 14, 24);

    // Metallic rim
    color({0.65f, 0.68f, 0.73f});

    glutSolidTorus(0.045, 0.17, 10, 20);

    // Alloy spokes
    for(int i = 0; i < 5; i++) {

        glPushMatrix();

        glRotatef(i * 72, 0, 0, 1);

        box(0.075f, 0, 0,
            0.17f, 0.045f, 0.13f,
            {0.78f, 0.80f, 0.84f});

        glPopMatrix();
    }

    glPopMatrix();
}

// ==============================================
// PREMIUM SPORTS CAR
// ==============================================

void drawCar(float x, float z, float yaw,
             Color paint, bool player) {

    carShadow(x, z, yaw);

    glPushMatrix();

    glTranslatef(x, 0, z);
    glRotatef(yaw, 0, 1, 0);

    // Lower chassis
    box(0, 0.48f, 0,
        1.85f, 0.27f, 3.8f,
        {0.06f, 0.07f, 0.09f});

    // Aerodynamic body
    bodyShape(
        0.55f, 0.99f,
        0.97f, 0.87f,
        -1.95f, 1.95f,
        -1.58f, 1.66f,
        paint
    );

    // Windshield and side windows
    bodyShape(
        0.98f, 1.53f,
        0.76f, 0.59f,
        -0.95f, 1.05f,
        -0.47f, 0.57f,
        {0.09f, 0.19f, 0.27f}
    );

    // Roof
    box(0, 1.56f, 0.05f,
        1.20f, 0.09f, 1.08f, paint);

    // Hood
    box(0, 1.0f, -1.20f,
        1.65f, 0.08f, 0.65f, paint);

    // Front grille
    box(0, 0.69f, -1.96f,
        0.87f, 0.18f, 0.05f,
        {0.03f, 0.03f, 0.04f});

    for(int side = -1; side <= 1; side += 2) {

        wheel(side * 0.98f,
              -1.18f, wheelAngle);

        wheel(side * 0.98f,
               1.18f, wheelAngle);

        // Headlights
        box(side * 0.63f, 0.79f, -1.94f,
            0.42f, 0.16f, 0.08f,
            {1.0f, 0.96f, 0.70f});

        // Tail lights
        box(side * 0.63f, 0.81f, 1.94f,
            0.45f, 0.15f, 0.08f,
            {0.98f, 0.04f, 0.05f});

        // Side mirrors
        box(side * 0.90f, 1.14f, -0.53f,
            0.27f, 0.13f, 0.24f, paint);

        // Side air intakes
        box(side * 0.97f, 0.72f, 0.20f,
            0.04f, 0.16f, 0.65f,
            {0.03f, 0.04f, 0.05f});

        // Spoiler supports
        box(side * 0.58f, 1.16f, 1.52f,
            0.13f, 0.35f, 0.18f,
            {0.06f, 0.06f, 0.08f});

        // Exhaust
        box(side * 0.62f, 0.45f, 1.99f,
            0.22f, 0.14f, 0.18f,
            {0.60f, 0.63f, 0.67f});
    }

    // Rear spoiler
    box(0, 1.35f, 1.52f,
        1.95f, 0.10f, 0.40f, paint);

    // Racing stripe
    if(player) {

        box(0, 1.625f, 0.05f,
            0.20f, 0.025f, 1.08f,
            {0.97f, 0.97f, 0.97f});

        box(0, 1.05f, -1.20f,
            0.20f, 0.025f, 0.65f,
            {0.97f, 0.97f, 0.97f});
    }

    // Nitro exhaust flames
    if(player && boostTime > 0 &&
       state == PLAYING) {

        glDisable(GL_LIGHTING);

        for(int side = -1;
            side <= 1; side += 2) {

            glPushMatrix();

            glTranslatef(
                side * 0.62f,
                0.45f, 2.04f
            );

            color({0.10f, 0.55f, 1.0f});

            glutSolidCone(
                0.14,
                0.85 + 0.12 *
                    sin(wheelAngle * 0.1),
                12, 5
            );

            glPopMatrix();
        }

        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}














// Draw a curved strip of road or ground

void roadStrip(float s0, float s1,
               float left, float right,
               float y, Color c) {

    color(c);

    glBegin(GL_QUADS);

    glNormal3f(0, 1, 0);

    glVertex3f(
        roadX(s0, left), y, roadZ(s0)
    );

    glVertex3f(
        roadX(s0, right), y, roadZ(s0)
    );

    glVertex3f(
        roadX(s1, right), y, roadZ(s1)
    );

    glVertex3f(
        roadX(s1, left), y, roadZ(s1)
    );

    glEnd();
}

// ==============================================
// PINE TREE
// ==============================================

void pineTree(float x, float z, float size) {

    glPushMatrix();

    glTranslatef(x, -0.15f, z);
    glScalef(size, size, size);

    box(0, 0.65f, 0,
        0.28f, 1.3f, 0.28f,
        {0.36f, 0.21f, 0.10f});

    cone(0, 0.85f, 0,
         1.05f, 2.2f,
         {0.07f, 0.36f, 0.17f});

    cone(0, 1.65f, 0,
         0.82f, 1.75f,
         {0.10f, 0.47f, 0.22f});

    cone(0, 2.35f, 0,
         0.56f, 1.25f,
         {0.16f, 0.55f, 0.25f});

    glPopMatrix();
}

// ==============================================
// MOUNTAIN MODEL
// ==============================================

void mountain(float x, float z, float h,
              float width) {

    glPushMatrix();

    glTranslatef(x, -0.4f, z);
    glScalef(width, h, width);
    glRotatef(-90, 1, 0, 0);

    color(
        night ?
        Color{0.13f, 0.19f, 0.26f} :
        Color{0.37f, 0.43f, 0.44f}
    );

    glutSolidCone(1, 1, 9, 4);

    // Snow-covered mountain peak
    glTranslatef(0, 0, 0.69f);

    color(
        night ?
        Color{0.47f, 0.53f, 0.62f} :
        Color{0.92f, 0.95f, 0.98f}
    );

    glutSolidCone(0.32, 0.33, 9, 3);

    glPopMatrix();
}

// ==============================================
// ROAD SIDE STREET LIGHT
// ==============================================

void streetLight(float s, int side) {

    float x = roadX(s, side * 6.8f);
    float z = roadZ(s);

    glPushMatrix();

    glTranslatef(x, 0, z);
    glRotatef(roadYaw(s), 0, 1, 0);

    box(0, 2.25f, 0,
        0.12f, 4.5f, 0.12f,
        {0.37f, 0.40f, 0.44f});

    box(-side * 0.7f, 4.45f, 0,
        1.45f, 0.13f, 0.14f,
        {0.40f, 0.42f, 0.46f});

    if(night) {
        glDisable(GL_LIGHTING);
    }

    box(-side * 1.35f, 4.35f, 0,
        0.50f, 0.18f, 0.34f,
        night ?
        Color{1.0f, 0.85f, 0.35f} :
        Color{0.70f, 0.73f, 0.76f});

    if(night) {
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}

// ==============================================
// BRIDGE RAILINGS
// ==============================================

void bridgeRail(float s0, float s1,
                float offset, float y) {

    float x0 = roadX(s0, offset);
    float x1 = roadX(s1, offset);

    float z0 = roadZ(s0);
    float z1 = roadZ(s1);

    float dx = x1 - x0;
    float dz = z1 - z0;

    float length = sqrt(dx * dx + dz * dz);

    glPushMatrix();

    glTranslatef(
        (x0 + x1) / 2,
        y,
        (z0 + z1) / 2
    );

    glRotatef(
        atan2(dx, dz) * 180.0f / PI,
        0, 1, 0
    );

    box(0, 0, 0,
        0.15f, 0.15f, length + 0.1f,
        {0.66f, 0.69f, 0.72f});

    glPopMatrix();
}

// ==============================================
// BRIDGE SECTION
// ==============================================

void bridgeSection(float s0, float s1) {

    float mid = (s0 + s1) / 2;

    // River water
    roadStrip(
        s0, s1,
        -65, 65, -2.3f,
        night ?
        Color{0.035f, 0.15f, 0.26f} :
        Color{0.08f, 0.49f, 0.76f}
    );

    // Concrete bridge deck
    roadStrip(
        s0, s1,
        -6.6f, 6.6f,
        -0.10f,
        {0.52f, 0.54f, 0.57f}
    );

    for(int side = -1;
        side <= 1; side += 2) {

        float offset = side * 6.1f;

        box(
            roadX(s0, offset),
            0.65f,
            roadZ(s0),
            0.22f, 1.30f, 0.22f,
            {0.67f, 0.70f, 0.73f}
        );

        bridgeRail(s0, s1, offset, 1.18f);
        bridgeRail(s0, s1, offset, 0.48f);
    }

    // Bridge foundation
    if(int(s0) % 15 == 0) {

        box(
            roadX(mid),
            -1.1f,
            roadZ(mid),
            9.0f, 2.0f, 1.4f,
            {0.40f, 0.43f, 0.45f}
        );
    }

    // Small water ripples
    glDisable(GL_LIGHTING);

    color({0.45f, 0.72f, 0.85f});

    glBegin(GL_LINES);

    for(int i = -3; i <= 3; i++) {

        float x = i * 12.0f
                + sin(s0 * 0.35f) * 2;

        if(fabs(x) > 8) {

            glVertex3f(
                roadX(mid, x),
                -2.28f,
                roadZ(mid)
            );

            glVertex3f(
                roadX(mid, x + 2.4f),
                -2.28f,
                roadZ(mid)
            );
        }
    }

    glEnd();

    glEnable(GL_LIGHTING);
}

// ==============================================
// TUNNEL SECTION
// ==============================================

void tunnelSection(float s0, float s1) {

    const float radius = 6.8f;
    const int segments = 18;

    // Curved tunnel ceiling
    for(int i = 0; i < segments; i++) {

        float a = PI * i / segments;
        float b = PI * (i + 1) / segments;

        // Cutaway view for top and side cameras
        if((cameraMode == 2 || cameraMode == 3)
            && state != MENU && state != GARAGE) {

            if(i >= 2 && i <= segments - 3)
                continue;
        }

        float x1 = radius * cos(a);
        float y1 = radius * sin(a);

        float x2 = radius * cos(b);
        float y2 = radius * sin(b);

        color({0.35f, 0.37f, 0.41f});

        glBegin(GL_QUADS);

        glNormal3f(
            -cos((a + b) / 2),
            -sin((a + b) / 2),
            0
        );

        glVertex3f(
            roadX(s0, x1), y1, roadZ(s0)
        );

        glVertex3f(
            roadX(s0, x2), y2, roadZ(s0)
        );

        glVertex3f(
            roadX(s1, x2), y2, roadZ(s1)
        );

        glVertex3f(
            roadX(s1, x1), y1, roadZ(s1)
        );

        glEnd();
    }

    // Tunnel side walls
    for(int side = -1;
        side <= 1; side += 2) {

        float mid = (s0 + s1) / 2;

        glPushMatrix();

        glTranslatef(
            roadX(mid, side * 6.55f),
            0, roadZ(mid)
        );

        glRotatef(roadYaw(mid), 0, 1, 0);

        box(0, 0.45f, 0,
            0.20f, 0.90f, 5.2f,
            {0.55f, 0.55f, 0.57f});

        glPopMatrix();
    }

    // Tunnel lights
    if(int(s0) % 10 == 0) {

        glDisable(GL_LIGHTING);

        for(int side = -1;
            side <= 1; side += 2) {

            box(
                roadX(s0, side * 4.1f),
                4.95f,
                roadZ(s0),
                0.65f, 0.14f, 1.2f,
                {1.0f, 0.90f, 0.55f}
            );
        }

        glEnable(GL_LIGHTING);
    }
}

// ==============================================
// SUN, MOON AND STARS
// ==============================================

void drawSkyObjects() {

    glDisable(GL_LIGHTING);

    if(night) {

        sphere(
            48, 38, -130,
            4.0f,
            {0.91f, 0.94f, 1.0f}
        );

        glPointSize(2.0f);

        color({0.85f, 0.90f, 1.0f});

        glBegin(GL_POINTS);

        for(int i = 0; i < 90; i++) {

            float x = -105.0f +
                float((i * 7919) % 210);

            float y = 18.0f +
                float((i * 37) % 75);

            glVertex3f(x, y, -155);
        }

        glEnd();

        glPointSize(1.0f);

    } else {

        sphere(
            -48, 37, -130,
            5.5f,
            {1.0f, 0.91f, 0.48f}
        );

        // Clouds
        for(int i = 0; i < 5; i++) {

            float x = -60 + i * 30;

            float y = 25 + (i % 3) * 5;

            sphere(x, y, -125, 4.0f,
                   {0.94f, 0.97f, 1.0f});

            sphere(x + 4, y + 1, -125,
                   4.8f,
                   {0.96f, 0.98f, 1.0f});

            sphere(x + 8, y, -125, 3.7f,
                   {0.94f, 0.97f, 1.0f});
        }
    }

    glEnable(GL_LIGHTING);
}

// ==============================================
// MAIN HIGHWAY AND TERRAIN
// ==============================================

void drawWorld() {

    drawSkyObjects();

    float start =
        floor((distanceRun - 30) / 5) * 5;

    for(float s = start;
        s < distanceRun + 160;
        s += 5) {

        float next = s + 5;

        bool bridge = isBridge(s);
        bool tunnel = isTunnel(s);

        // Ground terrain
        if(bridge) {

            bridgeSection(s, next);

        } else {

            Color grass = night ?
                Color{0.06f, 0.15f, 0.10f} :
                Color{0.26f, 0.55f, 0.23f};

            roadStrip(
                s, next,
                -65, 65, -0.15f,
                grass
            );
        }

        // Main asphalt highway
        Color asphalt = {
            0.19f, 0.21f, 0.24f
        };

        roadStrip(
            s, next,
            -5.9f, 5.9f, 0,
            asphalt
        );

        // Road shoulders
        roadStrip(
            s, next,
            -6.3f, -5.9f, 0.01f,
            {0.51f, 0.52f, 0.54f}
        );

        roadStrip(
            s, next,
            5.9f, 6.3f, 0.01f,
            {0.51f, 0.52f, 0.54f}
        );

        // Highway boundary lines
        for(int side = -1;
            side <= 1; side += 2) {

            float offset = side * 5.65f;

            roadStrip(
                s, next,
                offset - 0.065f,
                offset + 0.065f,
                0.015f,
                {0.95f, 0.84f, 0.30f}
            );
        }

        // Dashed lane markings
        if(int(s / 5) % 2 == 0) {

            for(int side = -1;
                side <= 1; side += 2) {

                float offset = side * 1.8f;

                roadStrip(
                    s, s + 3.4f,
                    offset - 0.055f,
                    offset + 0.055f,
                    0.018f,
                    {0.95f, 0.95f, 0.95f}
                );
            }
        }

        // Tunnel ceiling and lamps
        if(tunnel) {

            tunnelSection(s, next);
        }

        // Forest environment
        if(!bridge && !tunnel &&
           int(s) % 15 == 0) {

            for(int side = -1;
                side <= 1; side += 2) {

                pineTree(
                    roadX(s, side * 9.0f),
                    roadZ(s),
                    1.10f
                );

                pineTree(
                    roadX(s + 3, side * 14.0f),
                    roadZ(s + 3),
                    1.45f
                );

                pineTree(
                    roadX(s + 5, side * 19.0f),
                    roadZ(s + 5),
                    0.95f
                );
            }
        }

        // Mountain background
        if(!bridge && !tunnel &&
           int(s) % 30 == 0) {

            float h =
                12.0f + 5.0f *
                fabs(sin(s * 0.17f));

            mountain(
                roadX(s, -36),
                roadZ(s),
                h,
                16
            );

            mountain(
                roadX(s + 8, 39),
                roadZ(s + 8),
                h + 3,
                19
            );
        }

        // Highway lights
        if(!tunnel &&
           int(s) % 20 == 0) {

            streetLight(s, -1);
            streetLight(s, 1);
        }
    }
}

// ==============================================
// GOLD COIN MODEL
// ==============================================

void drawCoin(float x, float z) {

    glPushMatrix();

    glTranslatef(x, 0.85f, z);
    glRotatef(coinAngle, 0, 1, 0);

    // Coin body
    glPushMatrix();

    glScalef(1, 1, 0.22f);

    color({1.0f, 0.71f, 0.06f});

    glutSolidSphere(0.40, 24, 12);

    glPopMatrix();

    // Golden edge
    color({0.96f, 0.50f, 0.02f});

    glutSolidTorus(0.045, 0.36, 12, 24);

    // Central marking
    box(0, 0, 0.10f,
        0.12f, 0.38f, 0.04f,
        {1.0f, 0.93f, 0.35f});

    box(0, 0, -0.10f,
        0.12f, 0.38f, 0.04f,
        {1.0f, 0.93f, 0.35f});

    glPopMatrix();
}

// ==============================================
// FUEL, NITRO AND HEALTH PICKUPS
// ==============================================

void drawPickup(float x, float z, int type) {

    if(type == 0) {

        drawCoin(x, z);
        return;
    }

    glPushMatrix();

    glTranslatef(
        x,
        0.70f + 0.12f *
        sin(coinAngle * PI / 180),
        z
    );

    glRotatef(coinAngle, 0, 1, 0);

    Color c;

    if(type == 1)
        c = {0.96f, 0.12f, 0.10f};

    else if(type == 2)
        c = {0.06f, 0.60f, 1.0f};

    else
        c = {0.12f, 0.80f, 0.32f};

    box(0, 0, 0,
        0.62f, 0.76f, 0.36f, c);

    if(type == 3) {

        // White medical cross
        box(0, 0, 0.19f,
            0.13f, 0.43f, 0.04f,
            {1, 1, 1});

        box(0, 0, 0.19f,
            0.43f, 0.13f, 0.04f,
            {1, 1, 1});

    } else {

        // Canister cap
        box(0.15f, 0.44f, 0,
            0.20f, 0.12f, 0.20f,
            {0.15f, 0.16f, 0.18f});

        // White label
        box(0, 0, 0.19f,
            0.40f, 0.25f, 0.04f,
            {0.90f, 0.93f, 0.97f});
    }

    glPopMatrix();
}

// ==============================================
// ROAD OBSTACLE
// ==============================================

void drawObstacle(float x, float z,
                  float yaw) {

    glPushMatrix();

    glTranslatef(x, 0, z);
    glRotatef(yaw, 0, 1, 0);

    // Barrier base
    box(0, 0.13f, 0,
        2.1f, 0.26f, 0.60f,
        {0.13f, 0.14f, 0.16f});

    // Main barrier
    box(0, 0.65f, 0,
        2.0f, 0.65f, 0.30f,
        {0.95f, 0.34f, 0.04f});

    for(int i = -2; i <= 2; i++) {

        for(int side = -1;
            side <= 1; side += 2) {

            glPushMatrix();

            glTranslatef(
                i * 0.37f,
                0.65f,
                side * 0.16f
            );

            glRotatef(-25, 0, 0, 1);

            box(0, 0, 0,
                0.18f, 0.60f, 0.025f,
                {0.98f, 0.96f, 0.90f});

            glPopMatrix();
        }
    }

    // Warning light
    sphere(0, 1.05f, 0, 0.12f,
           {1.0f, 0.05f, 0.02f});

    glPopMatrix();
}










// Check whether a lane is free

bool laneFree(int lane, float s, float gap,
              int ignoreTraffic = -1) {

    for(int i = 0;
        i < int(traffic.size()); i++) {

        if(i == ignoreTraffic)
            continue;

        const Traffic& t = traffic[i];

        if(fabs(t.s - s) < gap) {

            if(fabs(t.x - lanes[lane]) < 2.6f ||
               fabs(t.target - lanes[lane]) < 2.6f) {

                return false;
            }
        }
    }

    for(const Obstacle& o : obstacles) {

        if(o.lane == lane &&
           fabs(o.s - s) < gap) {

            return false;
        }
    }

    return true;
}

// ==============================================
// GENERATE AI TRAFFIC
// ==============================================

void spawnTraffic() {

    float s = distanceRun +
              randomFloat(75, 100);

    int firstLane = rand() % 3;

    for(int i = 0; i < 3; i++) {

        int l = (firstLane + i) % 3;

        if(!laneFree(l, s, 15))
            continue;

        Traffic t;

        t.s = s;
        t.x = lanes[l];
        t.target = lanes[l];

        t.velocity =
            randomFloat(8, 16) +
            min(4, level) * 0.35f;

        t.changeTime = randomFloat(3, 7);

        t.paint = carColors[rand() % 5];

        traffic.push_back(t);

        break;
    }
}

// ==============================================
// GENERATE PICKUPS
// ==============================================

void spawnPickup() {

    int type;

    int chance = rand() % 100;

    if(chance < 63)
        type = 0;       // Coin

    else if(chance < 80)
        type = 1;       // Fuel

    else if(chance < 93)
        type = 2;       // Nitro

    else
        type = 3;       // Health

    float s = distanceRun + 75;

    int firstLane = rand() % 3;

    for(int i = 0; i < 3; i++) {

        int l = (firstLane + i) % 3;

        if(!laneFree(l, s, 9))
            continue;

        pickups.push_back({s, l, type});

        // Three-coin trail
        if(type == 0) {

            for(int k = 1; k <= 2; k++) {

                if(laneFree(l, s + k * 4, 6)) {

                    pickups.push_back({
                        s + k * 4,
                        l,
                        0
                    });
                }
            }
        }

        break;
    }
}

// ==============================================
// GENERATE ROAD BARRIERS
// ==============================================

void spawnObstacle() {

    float s = distanceRun + 95;

    int firstLane = rand() % 3;

    for(int i = 0; i < 3; i++) {

        int l = (firstLane + i) % 3;

        if(!laneFree(l, s, 18))
            continue;

        // Always leave another lane free
        int available = 0;

        for(int k = 0; k < 3; k++) {

            if(k != l &&
               laneFree(k, s, 12)) {

                available++;
            }
        }

        if(available == 0)
            continue;

        obstacles.push_back({s, l});

        break;
    }
}

// ==============================================
// START OR RESTART GAME
// ==============================================

void resetGame() {

    if(score > 0) {
        saveHighScore();
    }

    traffic.clear();
    pickups.clear();
    obstacles.clear();

    distanceRun = 0;

    playerLane = 1;
    playerX = 0;

    speed = 22;
    targetSpeed = 22;

    score = 0;
    coins = 0;
    level = 1;

    fuel = 100;
    health = 100;
    nitro = 100;

    boostTime = 0;
    hitCooldown = 0;

    trafficTimer = 0;
    pickupTimer = 0;
    obstacleTimer = 0;

    wheelAngle = 0;
    coinAngle = 0;

    traffic.push_back({

        42, lanes[0], lanes[0],
        10, 4,
        {0.92f, 0.13f, 0.15f}
    });

    traffic.push_back({

        65, lanes[2], lanes[2],
        12, 6,
        {0.94f, 0.72f, 0.08f}
    });

    // Starting coin trail
    for(int i = 0; i < 5; i++) {

        pickups.push_back({
            20.0f + i * 5.0f,
            1,
            0
        });
    }

    state = PLAYING;
}

// ==============================================
// GAME OVER
// ==============================================

void finishGame() {

    if(state != GAMEOVER) {

        state = GAMEOVER;

        boostTime = 0;

        saveHighScore();
    }
}

// ==============================================
// DAMAGE SYSTEM
// ==============================================

void takeDamage(float damage) {

    if(hitCooldown > 0)
        return;

    health = max(0.0f, health - damage);

    speed *= 0.60f;

    targetSpeed =
        max(12.0f, targetSpeed - 5);

    boostTime = 0;

    hitCooldown = 1.3f;

    playSound(1);
}

// ==============================================
// NITRO BOOST
// ==============================================

void activateNitro() {

    if(state == PLAYING &&
       nitro >= 25 &&
       boostTime <= 0) {

        nitro -= 25;

        boostTime = 3.0f;

        playSound(2);
    }
}

// ==============================================
// AI TRAFFIC UPDATE
// ==============================================

void updateTraffic(float dt) {

    for(int i = 0;
        i < int(traffic.size()); i++) {

        Traffic& t = traffic[i];

        float velocity = t.velocity;

        // Slow down behind traffic or barriers
        for(int j = 0;
            j < int(traffic.size()); j++) {

            if(i == j)
                continue;

            const Traffic& other = traffic[j];

            float gap = other.s - t.s;

            if(gap > 0 && gap < 12 &&
               fabs(other.x - t.x) < 2.1f) {

                velocity = min(
                    velocity,
                    max(0.0f,
                        (gap - 4.0f) * 1.5f)
                );
            }
        }

        for(const Obstacle& o : obstacles) {

            float gap = o.s - t.s;

            if(gap > 0 && gap < 12 &&
               fabs(t.x - lanes[o.lane]) < 2.2f) {

                velocity = min(
                    velocity,
                    max(0.0f,
                        (gap - 3.0f) * 1.5f)
                );
            }
        }

        // Traffic movement
        t.s += velocity * dt;

        t.changeTime -= dt;

        // AI lane change
        if(t.changeTime <= 0 &&
           fabs(t.target - t.x) < 0.1f) {

            int currentLane = int(
                (t.target + 3.6f) / 3.6f
                + 0.5f
            );

            int nextLane =
                currentLane +
                (rand() % 2 ? 1 : -1);

            if(nextLane >= 0 &&
               nextLane <= 2 &&
               laneFree(nextLane, t.s, 11, i)) {

                bool nearPlayer =
                    fabs(t.s - distanceRun) < 13
                    && fabs(
                        lanes[nextLane] -
                        playerX
                    ) < 2.8f;

                if(!nearPlayer) {
                    t.target = lanes[nextLane];
                }
            }

            t.changeTime =
                randomFloat(3, 7);
        }

        float delta = t.target - t.x;

        t.x += clampValue(
            delta,
            -2.8f * dt,
             2.8f * dt
        );
    }
}

// ==============================================
// COLLISION DETECTION
// ==============================================

void checkCollisions() {

    // Collision with AI cars
    for(size_t i = 0; i < traffic.size();) {

        Traffic& t = traffic[i];

        bool collision =
            fabs(t.s - distanceRun) < 3.65f &&
            fabs(t.x - playerX) < 1.80f;

        if(collision) {

            takeDamage(25);

            traffic.erase(
                traffic.begin() + i
            );

        } else if(
            t.s < distanceRun - 25 ||
            t.s > distanceRun + 180
        ) {

            traffic.erase(
                traffic.begin() + i
            );

        } else {

            i++;
        }
    }

    // Collision with road obstacles
    for(size_t i = 0; i < obstacles.size();) {

        Obstacle& o = obstacles[i];

        bool collision =
            fabs(o.s - distanceRun) < 2.4f &&
            fabs(
                lanes[o.lane] - playerX
            ) < 1.85f;

        if(collision) {

            takeDamage(20);

            obstacles.erase(
                obstacles.begin() + i
            );

        } else if(o.s < distanceRun - 25) {

            obstacles.erase(
                obstacles.begin() + i
            );

        } else {

            i++;
        }
    }

    // Collect coins and power-ups
    for(size_t i = 0; i < pickups.size();) {

        Pickup& p = pickups[i];

        bool collected =
            fabs(p.s - distanceRun) < 2.5f &&
            fabs(
                lanes[p.lane] - playerX
            ) < 1.25f;

        if(collected) {

            if(p.type == 0) {

                coins++;

                playSound(0);

            } else if(p.type == 1) {

                fuel = min(
                    100.0f, fuel + 35
                );

                playSound(4);

            } else if(p.type == 2) {

                nitro = min(
                    100.0f, nitro + 45
                );

                playSound(4);

            } else if(p.type == 3) {

                health = min(
                    100.0f, health + 30
                );

                playSound(4);
            }

            pickups.erase(
                pickups.begin() + i
            );

        } else if(p.s < distanceRun - 20) {

            pickups.erase(
                pickups.begin() + i
            );

        } else {

            i++;
        }
    }
}

// ==============================================
// REAL TIME ANIMATION
// ==============================================

void update(int value) {

    int now = glutGet(GLUT_ELAPSED_TIME);

    float dt = clampValue(
        (now - lastTime) / 1000.0f,
        0.0f, 0.05f
    );

    lastTime = now;

    if(state == MENU || state == GARAGE) {

        coinAngle = fmod(
            coinAngle + dt * 35,
            360.0f
        );
    }

    if(state == PLAYING) {

        // Smooth player steering
        float delta =
            lanes[playerLane] - playerX;

        playerX += clampValue(
            delta,
            -10.0f * dt,
             10.0f * dt
        );

        // Nitro and acceleration
        boostTime = max(
            0.0f, boostTime - dt
        );

        hitCooldown = max(
            0.0f, hitCooldown - dt
        );

        float wantedSpeed = targetSpeed;

        if(boostTime > 0) {

            wantedSpeed += 20;

        } else {

            nitro = min(
                100.0f, nitro + dt * 2.2f
            );
        }

        speed += clampValue(
            wantedSpeed - speed,
            -15.0f * dt,
             12.0f * dt
        );

        distanceRun += speed * dt;

        // Fuel consumption
        fuel -= dt * (
            0.55f + speed * 0.018f
        );

        if(boostTime > 0) {
            fuel -= dt * 0.35f;
        }

        fuel = max(0.0f, fuel);

        // Wheel rotation
        wheelAngle = fmod(
            wheelAngle +
            speed * dt * 180 /
            (PI * 0.39f),
            360.0f
        );

        // Coin animation
        coinAngle = fmod(
            coinAngle + 150 * dt,
            360.0f
        );

        // Level and score calculation
        score = int(distanceRun / 4.0f)
              + coins * 25;

        level = 1 + score / 300;

        highScore = max(highScore, score);

        // Traffic spawn timer
        trafficTimer += dt;

        float trafficInterval = max(
            0.95f,
            3.0f - level * 0.18f
        );

        if(trafficTimer >= trafficInterval) {

            trafficTimer = 0;

            spawnTraffic();
        }

        // Pickup spawn timer
        pickupTimer += dt;

        if(pickupTimer >= 2.4f) {

            pickupTimer = 0;

            spawnPickup();
        }

        // Obstacle spawn timer
        obstacleTimer += dt;

        if(level >= 2 &&
           obstacleTimer >=
           max(3.0f, 8.0f - level * 0.35f)) {

            obstacleTimer = 0;

            spawnObstacle();
        }

        updateTraffic(dt);

        checkCollisions();

        // Update score after collecting coins
        score = int(distanceRun / 4.0f)
              + coins * 25;

        level = 1 + score / 300;

        highScore = max(highScore, score);

        // Autosave high score every 5 seconds
        static float saveTimer = 0;
        static int savedScore = -1;

        saveTimer += dt;

        if(saveTimer >= 5.0f) {

            saveTimer = 0;

            if(highScore != savedScore) {

                saveHighScore();

                savedScore = highScore;
            }
        }

        if(health <= 0 || fuel <= 0) {

            finishGame();
        }
    }

    glutPostRedisplay();

    glutTimerFunc(16, update, 0);
}

// ==============================================
// 2D USER INTERFACE
// ==============================================

const float UIW = 1200;
const float UIH = 750;

void beginUI() {

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(0, UIW, 0, UIH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );
}

void endUI() {

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
}

// ==============================================
// TEXT RENDERING
// ==============================================

void drawText(float x, float y,
              const string& text,
              void* font =
              GLUT_BITMAP_HELVETICA_18) {

    glRasterPos2f(x, y);

    for(unsigned char c : text) {

        glutBitmapCharacter(font, c);
    }
}

void centerText(float x, float y,
                const string& text,
                void* font =
                GLUT_BITMAP_HELVETICA_18) {

    int width = 0;

    for(unsigned char c : text) {

        width += glutBitmapWidth(font, c);
    }

    drawText(
        x - width / 2.0f,
        y, text, font
    );
}

// ==============================================
// UI RECTANGLE
// ==============================================

void rect(float x, float y,
          float w, float h,
          Color c, float alpha = 1) {

    glColor4f(c.r, c.g, c.b, alpha);

    glBegin(GL_QUADS);

    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);

    glEnd();
}

// ==============================================
// UI CIRCLE
// ==============================================

void circle2D(float x, float y,
              float radius, Color c,
              float alpha = 1) {

    glColor4f(c.r, c.g, c.b, alpha);

    glBegin(GL_TRIANGLE_FAN);

    glVertex2f(x, y);

    for(int i = 0; i <= 80; i++) {

        float a = i * 2 * PI / 80;

        glVertex2f(
            x + cos(a) * radius,
            y + sin(a) * radius
        );
    }

    glEnd();
}

// ==============================================
// HEALTH, FUEL AND NITRO BARS
// ==============================================

void statusBar(float x, float y,
               float w, float value,
               const string& label, Color c) {

    color({1, 1, 1});

    drawText(
        x, y + 17,
        label + ": " +
        to_string(int(value)) + "%",
        GLUT_BITMAP_HELVETICA_12
    );

    rect(x, y, w, 11,
         {0.20f, 0.24f, 0.30f});

    rect(
        x, y,
        w * clampValue(value, 0, 100)
          / 100.0f,
        11, c
    );
}

// ==============================================
// DIGITAL SPEEDOMETER
// ==============================================

void speedometer() {

    float cx = 1070;
    float cy = 135;
    float radius = 91;

    circle2D(
        cx, cy, radius + 10,
        {0.025f, 0.04f, 0.07f},
        0.92f
    );

    // Gauge ticks
    for(int i = 0; i <= 24; i++) {

        float a =
            (225.0f - i * 270.0f / 24)
            * PI / 180;

        float r1 =
            i % 4 == 0 ?
            radius - 15 : radius - 7;

        color(
            i > 18 ?
            Color{1, 0.18f, 0.10f} :
            Color{0.84f, 0.88f, 0.94f}
        );

        glLineWidth(
            i % 4 == 0 ? 2.5f : 1.0f
        );

        glBegin(GL_LINES);

        glVertex2f(
            cx + cos(a) * r1,
            cy + sin(a) * r1
        );

        glVertex2f(
            cx + cos(a) * radius,
            cy + sin(a) * radius
        );

        glEnd();
    }

    float kmh = speed * 3.6f;

    float ratio = clampValue(
        kmh / 240.0f, 0, 1
    );

    // Blue speed progress arc
    color({0.12f, 0.65f, 1.0f});

    glLineWidth(4);

    glBegin(GL_LINE_STRIP);

    for(int i = 0; i <= 60; i++) {

        float a = (
            225 - 270 * ratio * i / 60
        ) * PI / 180;

        glVertex2f(
            cx + cos(a) * (radius - 23),
            cy + sin(a) * (radius - 23)
        );
    }

    glEnd();

    // Speedometer needle
    float a = (
        225 - 270 * ratio
    ) * PI / 180;

    color({1.0f, 0.29f, 0.12f});

    glLineWidth(3);

    glBegin(GL_LINES);

    glVertex2f(cx, cy);

    glVertex2f(
        cx + cos(a) * 56,
        cy + sin(a) * 56
    );

    glEnd();

    glLineWidth(1);

    circle2D(
        cx, cy, 6,
        {0.93f, 0.95f, 0.98f}
    );

    color({1, 1, 1});

    centerText(
        cx, cy - 33,
        to_string(int(kmh)),
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    centerText(
        cx, cy - 51,
        "KM/H",
        GLUT_BITMAP_HELVETICA_12
    );
}

// ==============================================
// GAME HUD
// ==============================================

void drawHUD() {

    rect(
        15, 570, 280, 165,
        {0.025f, 0.04f, 0.07f},
        0.87f
    );

    rect(
        15, 729, 280, 6,
        {0.10f, 0.58f, 1.0f}
    );

    color({1, 1, 1});

    drawText(30, 701,
             "HIGHWAY RACER 3D");

    drawText(30, 670,
             "SCORE: " + to_string(score));

    drawText(30, 642,
             "BEST: " + to_string(highScore));

    color({1.0f, 0.80f, 0.15f});

    drawText(30, 614,
             "COINS: " + to_string(coins));

    color({1, 1, 1});

    drawText(30, 587,
             "LEVEL: " + to_string(level));

    // Health, fuel, nitro panel
    rect(
        905, 570, 280, 165,
        {0.025f, 0.04f, 0.07f},
        0.87f
    );

    statusBar(
        922, 685, 245, health,
        "HEALTH",
        {0.15f, 0.85f, 0.36f}
    );

    statusBar(
        922, 635, 245, fuel,
        "FUEL",
        {1.0f, 0.65f, 0.10f}
    );

    statusBar(
        922, 585, 245, nitro,
        "NITRO",
        {0.12f, 0.58f, 1.0f}
    );

    // Track location
    string location = "MOUNTAIN HIGHWAY";

    if(isBridge(distanceRun))
        location = "RIVER BRIDGE";

    if(isTunnel(distanceRun))
        location = "MOUNTAIN TUNNEL";

    rect(
        430, 696, 340, 39,
        {0.025f, 0.04f, 0.07f},
        0.80f
    );

    color({1, 1, 1});

    centerText(600, 710, location);

    string cameraNames[] = {

        "CHASE CAMERA",
        "DRIVER CAMERA",
        "TOP CAMERA",
        "SIDE CAMERA"
    };

    centerText(
        600, 674,
        cameraNames[cameraMode],
        GLUT_BITMAP_HELVETICA_12
    );

    speedometer();

    // Nitro notification
    if(boostTime > 0) {

        rect(
            450, 85, 300, 43,
            {0.04f, 0.28f, 0.75f},
            0.85f
        );

        color({0.83f, 0.97f, 1});

        centerText(
            600, 100,
            "NITRO BOOST ACTIVE!"
        );
    }

    // Low fuel warning
    if(fuel < 20) {

        color({1, 0.28f, 0.12f});

        centerText(
            600, 625,
            "WARNING: LOW FUEL"
        );
    }

    // Collision warning
    if(hitCooldown > 0.85f) {

        color({1, 0.16f, 0.12f});

        centerText(
            600, 585,
            "COLLISION!"
        );
    }

    // Distance indicator
    color({1, 1, 1});

    drawText(
        24, 81,
        "DISTANCE: " +
        to_string(int(distanceRun)) + " m"
    );

    // Bottom control guide
    rect(
        15, 10, 1170, 33,
        {0.025f, 0.04f, 0.07f},
        0.90f
    );

    color({0.92f, 0.95f, 1});

    centerText(
        600, 22,
        "ARROWS: DRIVE   SPACE: NITRO   "
        "C: CAMERA   N: NIGHT   H: HORN   "
        "P: PAUSE   ESC: MENU",
        GLUT_BITMAP_HELVETICA_12
    );
}

// ==============================================
// MAIN MENU
// ==============================================

void drawMenu() {

    rect(
        0, 0, 465, UIH,
        {0.025f, 0.04f, 0.08f},
        0.94f
    );

    rect(
        48, 695, 66, 5,
        {1.0f, 0.35f, 0.08f}
    );

    color({1, 1, 1});

    drawText(
        48, 651, "HIGHWAY RACER",
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    color({1.0f, 0.42f, 0.10f});

    drawText(
        48, 618, "3D ULTIMATE EDITION",
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    color({0.68f, 0.76f, 0.85f});

    drawText(
        48, 582,
        "C++ / OPENGL / GLUT",
        GLUT_BITMAP_HELVETICA_12
    );

    string options[5] = {

        "START RACE",
        "SELECT CAR",

        night ?
        "ENVIRONMENT: NIGHT" :
        "ENVIRONMENT: DAY",

        soundEnabled ?
        "SOUND: ON" :
        "SOUND: OFF",

        "EXIT GAME"
    };

    for(int i = 0; i < 5; i++) {

        float y = 505 - i * 62;

        bool active = menuIndex == i;

        rect(
            48, y, 365, 48,
            active ?
            Color{0.92f, 0.30f, 0.06f} :
            Color{0.12f, 0.17f, 0.25f},
            0.98f
        );

        if(active) {

            rect(
                48, y, 5, 48,
                {1.0f, 0.76f, 0.34f}
            );
        }

        color({1, 1, 1});

        drawText(65, y + 17, options[i]);
    }

    color({1.0f, 0.77f, 0.20f});

    drawText(
        48, 162,
        "HIGH SCORE: " +
        to_string(highScore)
    );

    color({0.75f, 0.81f, 0.89f});

    drawText(
        48, 113,
        "UP / DOWN: SELECT",
        GLUT_BITMAP_HELVETICA_12
    );

    drawText(
        48, 91,
        "ENTER: CONFIRM",
        GLUT_BITMAP_HELVETICA_12
    );

    color({1, 1, 1});

    centerText(
        830, 110,
        carNames[selectedCar],
        GLUT_BITMAP_TIMES_ROMAN_24
    );
}

// ==============================================
// CAR SELECTION MENU
// ==============================================

void drawGarage() {

    rect(
        0, 0, 465, UIH,
        {0.025f, 0.04f, 0.08f},
        0.94f
    );

    color({1, 1, 1});

    drawText(
        48, 655, "SELECT YOUR CAR",
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    for(int i = 0; i < 5; i++) {

        float y = 550 - i * 70;

        rect(
            48, y, 365, 50,
            i == selectedCar ?
            Color{0.23f, 0.30f, 0.41f} :
            Color{0.10f, 0.15f, 0.22f}
        );

        rect(
            58, y + 9,
            40, 32, carColors[i]
        );

        color({1, 1, 1});

        drawText(
            115, y + 18,
            carNames[i]
        );
    }

    color({1.0f, 0.75f, 0.20f});

    drawText(
        48, 170,
        "ENTER: CONFIRM CAR"
    );

    color({0.80f, 0.86f, 0.94f});

    drawText(
        48, 135,
        "LEFT / RIGHT: CHANGE CAR",
        GLUT_BITMAP_HELVETICA_12
    );

    drawText(
        48, 112,
        "ESC: MAIN MENU",
        GLUT_BITMAP_HELVETICA_12
    );

    color({1, 1, 1});

    centerText(
        830, 115,
        carNames[selectedCar],
        GLUT_BITMAP_TIMES_ROMAN_24
    );
}

// ==============================================
// PAUSE AND GAME OVER SCREEN
// ==============================================

void drawOverlay() {

    if(state != PAUSED &&
       state != GAMEOVER) {

        return;
    }

    rect(
        0, 0, UIW, UIH,
        {0, 0, 0}, 0.48f
    );

    rect(
        360, 225, 480, 300,
        {0.035f, 0.055f, 0.09f},
        0.97f
    );

    rect(
        360, 519, 480, 6,
        state == GAMEOVER ?
        Color{0.95f, 0.12f, 0.08f} :
        Color{1.0f, 0.65f, 0.10f}
    );

    color(
        state == GAMEOVER ?
        Color{1.0f, 0.25f, 0.18f} :
        Color{1.0f, 0.76f, 0.22f}
    );

    centerText(
        600, 475,
        state == GAMEOVER ?
        "GAME OVER" : "GAME PAUSED",
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    color({1, 1, 1});

    centerText(
        600, 427,
        "SCORE: " + to_string(score)
    );

    centerText(
        600, 394,
        "HIGH SCORE: " +
        to_string(highScore)
    );

    centerText(
        600, 361,
        "LEVEL: " + to_string(level)
    );

    if(state == GAMEOVER) {

        centerText(
            600, 325,
            fuel <= 0 ?
            "OUT OF FUEL" :
            "CAR DESTROYED"
        );

        centerText(
            600, 280,
            "PRESS R TO RESTART"
        );

    } else {

        centerText(
            600, 305,
            "PRESS P TO RESUME"
        );
    }

    centerText(
        600, 249,
        "ESC: RETURN TO MAIN MENU",
        GLUT_BITMAP_HELVETICA_12
    );
}








// Multiple camera system

void setupCamera() {

    float ahead = roadX(
        distanceRun + 24,
        playerX * 0.25f
    );

    if(cameraMode == 0) {

        // Third person chase camera
        gluLookAt(

            roadX(distanceRun - 10,
                  playerX * 0.55f),

            5.6f, 10.5f,

            ahead, 0.9f, -24,

            0, 1, 0
        );

    } else if(cameraMode == 1) {

        // Driver / hood camera
        gluLookAt(

            playerX,
            1.78f,
            -0.20f,

            roadX(
                distanceRun + 28,
                playerX
            ),

            1.0f, -28,

            0, 1, 0
        );

    } else if(cameraMode == 2) {

        // Top camera
        gluLookAt(

            playerX * 0.30f,
            23, 6,

            roadX(distanceRun + 8),
            0, -8,

            0, 0, -1
        );

    } else {

        // Side camera
        gluLookAt(

            playerX + 11,
            4.6f, 6,

            playerX,
            0.8f, -6,

            0, 1, 0
        );
    }
}

// ==============================================
// DAY AND NIGHT LIGHTING
// ==============================================

void setupLighting(bool preview) {

    bool insideTunnel =
        !preview && isTunnel(distanceRun);

    GLfloat position[] = {

        -0.45f, 1.0f, 0.6f, 0.0f
    };

    GLfloat ambient[] = {

        0.46f, 0.46f, 0.46f, 1.0f
    };

    GLfloat diffuse[] = {

        0.85f, 0.85f, 0.85f, 1.0f
    };

    GLfloat specular[] = {

        0.65f, 0.65f, 0.65f, 1.0f
    };

    if(night && !preview) {

        ambient[0] = 0.20f;
        ambient[1] = 0.23f;
        ambient[2] = 0.34f;

        diffuse[0] = 0.30f;
        diffuse[1] = 0.34f;
        diffuse[2] = 0.50f;
    }

    if(insideTunnel) {

        ambient[0] = 0.16f;
        ambient[1] = 0.17f;
        ambient[2] = 0.20f;

        diffuse[0] = 0.35f;
        diffuse[1] = 0.34f;
        diffuse[2] = 0.29f;
    }

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glLightfv(
        GL_LIGHT0, GL_POSITION, position
    );

    glLightfv(
        GL_LIGHT0, GL_AMBIENT, ambient
    );

    glLightfv(
        GL_LIGHT0, GL_DIFFUSE, diffuse
    );

    glLightfv(
        GL_LIGHT0, GL_SPECULAR, specular
    );

    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);

    // Working headlights
    if((night || insideTunnel) && !preview) {

        GLfloat white[] = {

            1.0f, 0.94f, 0.75f, 1.0f
        };

        GLfloat noAmbient[] = {

            0, 0, 0, 1
        };

        GLfloat direction[] = {

            roadSlope(distanceRun),
            -0.16f,
            -1.0f
        };

        for(int i = 0; i < 2; i++) {

            GLenum light =
                i == 0 ? GL_LIGHT1 : GL_LIGHT2;

            GLfloat pos[] = {

                playerX +
                (i == 0 ? -0.63f : 0.63f),

                0.80f,
                -1.95f,
                1.0f
            };

            glEnable(light);

            glLightfv(
                light, GL_POSITION, pos
            );

            glLightfv(
                light, GL_DIFFUSE, white
            );

            glLightfv(
                light, GL_AMBIENT, noAmbient
            );

            glLightfv(
                light, GL_SPOT_DIRECTION,
                direction
            );

            glLightf(
                light, GL_SPOT_CUTOFF, 32
            );

            glLightf(
                light, GL_SPOT_EXPONENT, 12
            );

            glLightf(
                light,
                GL_CONSTANT_ATTENUATION,
                0.70f
            );

            glLightf(
                light,
                GL_LINEAR_ATTENUATION,
                0.055f
            );

            glLightf(
                light,
                GL_QUADRATIC_ATTENUATION,
                0.002f
            );
        }
    }
}

// ==============================================
// ATMOSPHERIC FOG
// ==============================================

void setupFog() {

    GLfloat fogColor[4];

    if(night) {

        fogColor[0] = 0.035f;
        fogColor[1] = 0.055f;
        fogColor[2] = 0.13f;

    } else {

        fogColor[0] = 0.52f;
        fogColor[1] = 0.76f;
        fogColor[2] = 0.93f;
    }

    fogColor[3] = 1.0f;

    glEnable(GL_FOG);

    glFogi(GL_FOG_MODE, GL_LINEAR);

    glFogfv(GL_FOG_COLOR, fogColor);

    glFogf(GL_FOG_START, 85.0f);
    glFogf(GL_FOG_END, 175.0f);

    glHint(GL_FOG_HINT, GL_NICEST);
}

// ==============================================
// 3D GARAGE PREVIEW
// ==============================================

void drawCarPreview() {

    glClearColor(
        0.045f, 0.065f, 0.10f, 1.0f
    );

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(

        6.5f, 3.8f, 9.5f,

        -3.0f, 0.8f, 0,

        0, 1, 0
    );

    glDisable(GL_FOG);

    setupLighting(true);

    // Garage floor
    box(
        0, -0.22f, 0,
        35, 0.40f, 35,
        {0.11f, 0.14f, 0.19f}
    );

    // Display platform
    box(
        0, -0.055f, 0,
        5.2f, 0.10f, 6.1f,
        {0.24f, 0.28f, 0.34f}
    );

    // Platform accent lights
    glDisable(GL_LIGHTING);

    for(int side = -1;
        side <= 1; side += 2) {

        box(
            side * 2.6f,
            0.005f, 0,

            0.08f, 0.02f, 6.1f,

            {0.06f, 0.56f, 1.0f}
        );

        box(
            0, 0.005f,
            side * 3.05f,

            5.2f, 0.02f, 0.08f,

            {0.06f, 0.56f, 1.0f}
        );
    }

    glEnable(GL_LIGHTING);

    // Rotating sports car
    drawCar(

        0, 0,

        coinAngle,

        carColors[selectedCar],

        true
    );
}

// ==============================================
// MAIN GAME SCENE
// ==============================================

void drawGameScene() {

    if(night) {

        glClearColor(
            0.035f, 0.055f, 0.13f, 1.0f
        );

    } else {

        glClearColor(
            0.52f, 0.76f, 0.93f, 1.0f
        );
    }

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    setupCamera();

    setupLighting(false);

    setupFog();

    // Curved highway and landscape
    drawWorld();

    // AI traffic cars
    for(const Traffic& t : traffic) {

        float relative = t.s - distanceRun;

        if(relative > -30 &&
           relative < 155) {

            drawCar(

                roadX(t.s, t.x),

                roadZ(t.s),

                roadYaw(t.s),

                t.paint,

                false
            );
        }
    }

    // Road obstacles
    for(const Obstacle& o : obstacles) {

        if(o.s - distanceRun < 155) {

            drawObstacle(

                roadX(o.s, lanes[o.lane]),

                roadZ(o.s),

                roadYaw(o.s)
            );
        }
    }

    // Coins and power-ups
    for(const Pickup& p : pickups) {

        if(p.s - distanceRun < 155) {

            drawPickup(

                roadX(p.s, lanes[p.lane]),

                roadZ(p.s),

                p.type
            );
        }
    }

    // Player car
    drawCar(

        playerX,
        0,

        roadYaw(distanceRun),

        carColors[selectedCar],

        true
    );

    glDisable(GL_FOG);
}

// ==============================================
// MAIN DISPLAY
// ==============================================

void display() {

    if(state == MENU || state == GARAGE) {

        drawCarPreview();

        beginUI();

        if(state == MENU) {

            drawMenu();

        } else {

            drawGarage();
        }

        endUI();

    } else {

        drawGameScene();

        beginUI();

        drawHUD();

        drawOverlay();

        endUI();
    }

    glutSwapBuffers();
}

// ==============================================
// EXIT GAME SAFELY
// ==============================================

void exitGame() {

    saveHighScore();

#ifdef _WIN32

    PlaySoundA(NULL, NULL, 0);

#endif

    exit(0);
}

// ==============================================
// MAIN MENU SELECTION
// ==============================================

void selectMenuOption() {

    switch(menuIndex) {

        case 0:

            resetGame();

            break;

        case 1:

            state = GARAGE;

            break;

        case 2:

            night = !night;

            break;

        case 3:

            soundEnabled = !soundEnabled;

#ifdef _WIN32

            if(!soundEnabled) {

                PlaySoundA(NULL, NULL, 0);
            }

#endif

            break;

        case 4:

            exitGame();

            break;
    }
}

// ==============================================
// KEYBOARD CONTROLS
// ==============================================

void keyboard(unsigned char key,
              int x, int y) {

    // Escape key
    if(key == 27) {

        if(state == MENU) {

            exitGame();

        } else {

            saveHighScore();

            state = MENU;

            menuIndex = 0;
        }

        glutPostRedisplay();

        return;
    }

    // Main menu
    if(state == MENU) {

        if(key == 13 || key == ' ') {

            selectMenuOption();
        }

        glutPostRedisplay();

        return;
    }

    // Garage
    if(state == GARAGE) {

        if(key == 13 || key == ' ') {

            state = MENU;
        }

        glutPostRedisplay();

        return;
    }

    // Restart
    if(key == 'r' || key == 'R') {

        resetGame();

        return;
    }

    // Pause / resume
    if(key == 'p' || key == 'P') {

        if(state == PLAYING) {

            state = PAUSED;

        } else if(state == PAUSED) {

            state = PLAYING;
        }
    }

    // Day and night
    if(key == 'n' || key == 'N') {

        night = !night;
    }

    // Camera switching
    if(key == 'c' || key == 'C') {

        cameraMode =
            (cameraMode + 1) % 4;
    }

    // Sound on and off
    if(key == 'm' || key == 'M') {

        soundEnabled = !soundEnabled;

#ifdef _WIN32

        if(!soundEnabled) {

            PlaySoundA(NULL, NULL, 0);
        }

#endif
    }

    if(state == PLAYING) {

        // Nitro boost
        if(key == ' ') {

            activateNitro();
        }

        // Car horn
        if(key == 'h' || key == 'H') {

            playSound(3);
        }

        // WASD alternative controls
        if(key == 'a' || key == 'A') {

            playerLane =
                max(0, playerLane - 1);
        }

        if(key == 'd' || key == 'D') {

            playerLane =
                min(2, playerLane + 1);
        }

        if(key == 'w' || key == 'W') {

            targetSpeed =
                min(46.0f, targetSpeed + 3);
        }

        if(key == 's' || key == 'S') {

            targetSpeed =
                max(12.0f, targetSpeed - 3);
        }
    }

    glutPostRedisplay();
}

// ==============================================
// SPECIAL KEYS
// ==============================================

void specialKeys(int key, int x, int y) {

    // Main menu navigation
    if(state == MENU) {

        if(key == GLUT_KEY_UP) {

            menuIndex = (menuIndex + 4) % 5;
        }

        if(key == GLUT_KEY_DOWN) {

            menuIndex = (menuIndex + 1) % 5;
        }

        glutPostRedisplay();

        return;
    }

    // Garage car selection
    if(state == GARAGE) {

        if(key == GLUT_KEY_LEFT ||
           key == GLUT_KEY_UP) {

            selectedCar =
                (selectedCar + 4) % 5;
        }

        if(key == GLUT_KEY_RIGHT ||
           key == GLUT_KEY_DOWN) {

            selectedCar =
                (selectedCar + 1) % 5;
        }

        glutPostRedisplay();

        return;
    }

    if(state != PLAYING) {

        return;
    }

    // Racing controls
    if(key == GLUT_KEY_LEFT) {

        playerLane =
            max(0, playerLane - 1);
    }

    if(key == GLUT_KEY_RIGHT) {

        playerLane =
            min(2, playerLane + 1);
    }

    if(key == GLUT_KEY_UP) {

        targetSpeed =
            min(46.0f, targetSpeed + 3);
    }

    if(key == GLUT_KEY_DOWN) {

        targetSpeed =
            max(12.0f, targetSpeed - 3);
    }
}

// ==============================================
// MOUSE CONTROL
// ==============================================

void mouse(int button, int action,
           int mx, int my) {

    if(button != GLUT_LEFT_BUTTON ||
       action != GLUT_DOWN) {

        return;
    }

    float x = mx * UIW / winW;

    float y = UIH -
              my * UIH / winH;

    if(state == MENU) {

        for(int i = 0; i < 5; i++) {

            float bottom = 505 - i * 62;

            if(x >= 48 && x <= 413 &&
               y >= bottom &&
               y <= bottom + 48) {

                menuIndex = i;

                selectMenuOption();

                break;
            }
        }

    } else if(state == GARAGE) {

        for(int i = 0; i < 5; i++) {

            float bottom = 550 - i * 70;

            if(x >= 48 && x <= 413 &&
               y >= bottom &&
               y <= bottom + 50) {

                selectedCar = i;

                break;
            }
        }

        // Click confirmation text
        if(x >= 48 && x <= 413 &&
           y >= 150 && y <= 190) {

            state = MENU;
        }
    }

    glutPostRedisplay();
}

// ==============================================
// WINDOW RESIZE
// ==============================================

void reshape(int w, int h) {

    winW = max(1, w);
    winH = max(1, h);

    glViewport(
        0, 0,
        winW, winH
    );

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    gluPerspective(

        60.0,

        double(winW) / winH,

        0.1,

        220.0
    );

    glMatrixMode(GL_MODELVIEW);
}

// ==============================================
// INITIALIZE OPENGL
// ==============================================

void initGraphics() {

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);

    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(

        GL_FRONT_AND_BACK,

        GL_AMBIENT_AND_DIFFUSE
    );

    GLfloat globalAmbient[] = {

        0.12f, 0.12f, 0.12f, 1.0f
    };

    glLightModelfv(

        GL_LIGHT_MODEL_AMBIENT,

        globalAmbient
    );

    GLfloat materialSpecular[] = {

        0.30f, 0.30f, 0.30f, 1
    };

    glMaterialfv(

        GL_FRONT_AND_BACK,

        GL_SPECULAR,

        materialSpecular
    );

    glMaterialf(

        GL_FRONT_AND_BACK,

        GL_SHININESS,

        24.0f
    );

    glShadeModel(GL_SMOOTH);


    glClearDepth(1.0);

    glHint(

        GL_PERSPECTIVE_CORRECTION_HINT,

        GL_NICEST
    );
}

// ==============================================
// MAIN FUNCTION
// ==============================================

int main(int argc, char** argv) {

    srand(
        static_cast<unsigned>(
            time(NULL)
        )
    );

    loadHighScore();

    initSounds();

    glutInit(&argc, argv);

    glutInitDisplayMode(

        GLUT_DOUBLE |

        GLUT_RGB |

        GLUT_DEPTH |

        GLUT_MULTISAMPLE
    );

    glutInitWindowSize(
        winW, winH
    );

    glutInitWindowPosition(
        50, 30
    );

    glutCreateWindow(

        "HIGHWAY RACER 3D - "
        "ULTIMATE EDITION"
    );

    initGraphics();

    glutDisplayFunc(display);

    glutReshapeFunc(reshape);

    glutKeyboardFunc(keyboard);

    glutSpecialFunc(specialKeys);

    glutMouseFunc(mouse);

    lastTime =
        glutGet(GLUT_ELAPSED_TIME);

    glutTimerFunc(

        16, update, 0
    );

    glutMainLoop();

    saveHighScore();

    return 0;
}


