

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

// =============== END OF PART 1 ===============



