
#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <vector>
#include <ctime>

using namespace std;


// HIGHWAY RACER 3D
// Computer Graphics Project


struct Color {
    float r, g, b;
};

struct Traffic {
    int lane;
    float z;
    Color color;
};

const float lanes[] = {-3.6f, 0.0f, 3.6f};
const float carZ = 2.0f;

int winW = 1100;
int winH = 700;
int lane = 1;
int score = 0;
int best = 0;
int lastTime = 0;

float playerX = 0;
float speed = 23;
float distanceRun = 0;
float spawnClock = 0;
float wheelAngle = 0;

bool paused = false;
bool gameOver = false;
bool night = false;

vector<Traffic> traffic;

// COLOR FUNCTION


void color(Color c) {
    glColor3f(c.r, c.g, c.b);
}


// 3D BOX


void box(float x, float y, float z,
         float w, float h, float d, Color c) {

    glPushMatrix();

    glTranslatef(x, y, z);
    glScalef(w, h, d);

    color(c);
    glutSolidCube(1);

    glPopMatrix();
}

// 3D SPHERE


void sphere(float x, float y, float z,
            float r, Color c) {

    glPushMatrix();

    glTranslatef(x, y, z);
    color(c);

    glutSolidSphere(r, 12, 10);

    glPopMatrix();
}


// CAR WHEEL


void wheel(float x, float z, float angle) {

    glPushMatrix();

    glTranslatef(x, 0.43f, z);
    glRotatef(90, 0, 1, 0);
    glRotatef(angle, 0, 0, 1);

    // Black tyre
    color({0.055f, 0.06f, 0.07f});
    glutSolidTorus(0.15, 0.28, 12, 20);

    // Silver rim
    color({0.62f, 0.67f, 0.72f});
    glutSolidTorus(0.055, 0.14, 8, 16);

    box(0, 0, 0,
        0.30f, 0.07f, 0.12f,
        {0.85f, 0.85f, 0.88f});

    glPopMatrix();
}

// 3D CAR MODEL


void car(float x, float z,
         Color paint, bool player) {

    glPushMatrix();

    glTranslatef(x, 0, z);

    // Main body
    box(0, 0.63f, 0,
        1.75f, 0.55f, 3.5f, paint);

    // Front bonnet
    box(0, 0.95f, -0.98f,
        1.62f, 0.22f, 1.35f, paint);

    // Rear body
    box(0, 0.98f, 1.17f,
        1.62f, 0.20f, 0.92f, paint);

    // Glass cabin
    box(0, 1.27f, 0.10f,
        1.40f, 0.72f, 1.62f,
        {0.12f, 0.24f, 0.34f});

    // Roof
    box(0, 1.67f, 0.10f,
        1.43f, 0.12f, 1.64f, paint);

    // Front bumper
    box(0, 0.51f, -1.77f,
        1.77f, 0.19f, 0.14f,
        {0.18f, 0.19f, 0.22f});

    // Rear bumper
    box(0, 0.51f, 1.77f,
        1.77f, 0.19f, 0.14f,
        {0.18f, 0.19f, 0.22f});

    for(int s = -1; s <= 1; s += 2) {

        // Four wheels
        wheel(s * 0.88f, -1.12f, wheelAngle);
        wheel(s * 0.88f, 1.12f, wheelAngle);

        // Headlights
        box(s * 0.60f, 0.78f, -1.76f,
            0.43f, 0.20f, 0.09f,
            {1.0f, 0.92f, 0.61f});

        // Rear lights
        box(s * 0.60f, 0.78f, 1.76f,
            0.43f, 0.19f, 0.09f,
            {0.95f, 0.06f, 0.05f});

        // Side mirrors
        box(s * 0.74f, 1.30f, -0.70f,
            0.20f, 0.15f, 0.24f, paint);
    }

    // Number plate
    box(0, 0.70f, 1.85f,
        0.46f, 0.18f, 0.05f,
        {0.92f, 0.94f, 0.95f});

    // Racing stripe
    if(player) {
        box(0, 1.74f, 0.10f,
            0.22f, 0.02f, 1.62f,
            {0.95f, 0.95f, 0.95f});
    }

    glPopMatrix();
}


// TREE MODEL


void tree(float x, float z) {

    // Tree trunk
    box(x, 0.7f, z,
        0.32f, 1.4f, 0.32f,
        {0.32f, 0.19f, 0.09f});

    // Green leaves
    sphere(x, 2.0f, z, 0.92f,
           {0.12f, 0.44f, 0.19f});

    sphere(x, 2.7f, z, 0.65f,
           {0.18f, 0.55f, 0.24f});
}


// BUILDING MODEL

void building(float x, float z, int seed) {

    float h = 3.4f + (seed % 5) * 1.1f;

    Color c = night ?
        Color{0.16f, 0.19f, 0.29f} :
        Color{0.48f, 0.55f, 0.65f};

    box(x, h / 2, z, 3.3f, h, 4, c);

    Color window = night ?
        Color{1.0f, 0.74f, 0.26f} :
        Color{0.18f, 0.37f, 0.50f};

    for(float y = 0.9f; y < h - 0.25f; y += 1.0f) {

        for(int k = -1; k <= 1; k++) {

            box(x + k * 0.89f, y, z + 2.015f,
                0.47f, 0.48f, 0.03f, window);

            box(x + (x > 0 ? -1.665f : 1.665f),
                y, z + k * 1.05f,
                0.03f, 0.48f, 0.53f, window);
        }
    }
}

// STREET LIGHT


void streetlight(float x, float z) {

    box(x, 2.0f, z,
        0.13f, 4, 0.13f,
        {0.37f, 0.40f, 0.43f});

    float side = x > 0 ? -1.0f : 1.0f;

    box(x + side * 0.52f, 4, z,
        1.10f, 0.12f, 0.14f,
        {0.37f, 0.40f, 0.43f});

    box(x + side * 1.05f, 3.91f, z,
        0.40f, 0.14f, 0.28f,
        night ?
        Color{1.0f, 0.84f, 0.36f} :
        Color{0.75f, 0.77f, 0.79f});
}


// HIGHWAY AND ENVIRONMENT


void world() {

    // Ground
    box(0, -0.20f, -72,
        110, 0.32f, 180,
        night ?
        Color{0.07f, 0.16f, 0.13f} :
        Color{0.30f, 0.59f, 0.30f});

    // Highway
    box(0, -0.035f, -72,
        11.6f, 0.10f, 180,
        {0.20f, 0.22f, 0.25f});

    // Road boundaries
    for(int s = -1; s <= 1; s += 2) {

        box(s * 5.8f, 0.04f, -72,
            0.13f, 0.025f, 180,
            {0.93f, 0.91f, 0.80f});

        box(s * 6.2f, 0.06f, -72,
            0.60f, 0.16f, 180,
            {0.63f, 0.65f, 0.65f});
    }

    // Moving lane markings
    float offset = fmod(distanceRun, 7.0f);

    for(int i = 0; i < 23; i++) {

        float z = 12 - i * 7.0f + offset;

        box(-1.8f, 0.03f, z,
            0.12f, 0.02f, 3.6f,
            {0.94f, 0.94f, 0.91f});

        box(1.8f, 0.03f, z,
            0.12f, 0.02f, 3.6f,
            {0.94f, 0.94f, 0.91f});
    }

    // Moving roadside environment
    float period = 18;
    float shift = fmod(distanceRun, period);

    for(int i = 0; i < 10; i++) {

        float z = 9 - i * period + shift;

        int seed =
            (i - static_cast<int>(
            distanceRun / period) % 5 + 5) % 5;

        tree(-8.2f, z);
        tree(8.2f, z - 8);

        streetlight(-6.8f, z - 6);
        streetlight(6.8f, z - 6);

        building(-13, z - 4, seed);
        building(13, z - 11, seed + 2);
    }
}




// Draw text on screen
void text(float x, float y, const string &s,
          void* font = GLUT_BITMAP_HELVETICA_18) {

    glRasterPos2f(x, y);

    for(unsigned char c : s) {
        glutBitmapCharacter(font, c);
    }
}


// TRANSPARENT UI PANEL


void panel(float x, float y, float w, float h) {

    glColor4f(0.03f, 0.05f, 0.09f, 0.80f);

    glBegin(GL_QUADS);

    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);

    glEnd();
}


// HEAD-UP DISPLAY


void hud() {

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(0, winW, 0, winH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,
                GL_ONE_MINUS_SRC_ALPHA);

    // Score panel
    panel(12, winH - 107, 245, 95);

    color({1, 1, 1});

    text(25, winH - 35,
         "HIGHWAY RACER");

    text(25, winH - 61,
         "Score: " + to_string(score) +
         "   Best: " + to_string(best));

    text(25, winH - 86,
         "Speed: " +
         to_string(static_cast<int>(
         speed * 3.6f)) + " km/h");

    // Control instructions
    panel(12, 12, winW - 24, 37);

    color({0.94f, 0.96f, 1});

    text(22, 25,
         "Arrows: Steer / Speed | P: Pause | N: Day/Night | R: Restart",
         GLUT_BITMAP_HELVETICA_12);

    // Game over or pause screen
    if(gameOver || paused) {

        float w = min(340.0f, winW - 20.0f);
        float x = (winW - w) / 2;
        float y = winH / 2 - 60;

        panel(x, y, w, 125);

        color(gameOver ?
              Color{1, 0.38f, 0.30f} :
              Color{1, 0.83f, 0.30f});

        text(x + 24, y + 90,
             gameOver ? "GAME OVER" : "PAUSED");

        color({1, 1, 1});

        text(x + 24, y + 60,
             "Score: " + to_string(score));

        text(x + 24, y + 28,
             gameOver ?
             "Press R to race again" :
             "Press P to continue");
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
}

// MAIN DISPLAY FUNCTION


void display() {

    // Day and night sky
    if(night) {

        glClearColor(0.035f, 0.055f, 0.13f, 1);

    } else {

        glClearColor(0.48f, 0.74f, 0.93f, 1);
    }

    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Third-person camera
    gluLookAt(
        0, 6.5, 12,
        0, 0.7, -15,
        0, 1, 0
    );

    // Lighting system
    GLfloat light[] = {
        -0.4f, 1, 0.6f, 0
    };

    GLfloat ambient[] = {
        0.48f, 0.48f, 0.48f, 1
    };

    GLfloat diffuse[] = {
        0.82f, 0.82f, 0.82f, 1
    };

    // Night lighting
    if(night) {

        ambient[0] = 0.36f;
        ambient[1] = 0.39f;
        ambient[2] = 0.51f;

        diffuse[0] = 0.49f;
        diffuse[1] = 0.49f;
        diffuse[2] = 0.65f;
    }

    glLightfv(GL_LIGHT0,
              GL_POSITION, light);

    glLightfv(GL_LIGHT0,
              GL_AMBIENT, ambient);

    glLightfv(GL_LIGHT0,
              GL_DIFFUSE, diffuse);

    glEnable(GL_LIGHTING);

    // Draw environment
    world();

    // Draw enemy cars
    for(const auto &t : traffic) {

        car(lanes[t.lane],
            t.z,
            t.color,
            false);
    }

    // Draw player car
    car(playerX, carZ,
        {0.12f, 0.49f, 0.96f},
        true);

    // Draw score and controls
    hud();

    glutSwapBuffers();
}


// RESTART GAME


void reset() {

    traffic.clear();

    lane = 1;
    playerX = 0;
    speed = 23;
    distanceRun = 0;
    score = 0;

    spawnClock = 0;
    wheelAngle = 0;

    paused = false;
    gameOver = false;

    // Starting enemy cars
    traffic.push_back({
        0, -39,
        {0.90f, 0.15f, 0.17f}
    });

    traffic.push_back({
        2, -60,
        {0.95f, 0.68f, 0.08f}
    });
}


// GAME UPDATE AND ANIMATION


void update(int) {

    int now = glutGet(GLUT_ELAPSED_TIME);

    float dt = min(
        0.05f,
        max(0.0f,
            (now - lastTime) / 1000.0f)
    );

    lastTime = now;

    if(!paused && !gameOver) {

        // Smooth lane changing
        float delta = lanes[lane] - playerX;

        float step = 12.0f * dt;

        playerX += max(
            -step,
            min(step, delta)
        );

        // Road animation
        distanceRun += speed * dt;

        // Wheel rotation
        wheelAngle = fmod(
            wheelAngle + speed * dt * 135,
            360.0f
        );

        spawnClock += dt;

        // Random enemy car generation
        if(spawnClock >
           max(0.85f,
               1.70f - (speed - 15) * 0.018f)) {

            spawnClock = 0;

            int l = rand() % 3;

            const Color palette[] = {

                {0.90f, 0.15f, 0.17f},

                {0.95f, 0.68f, 0.08f},

                {0.21f, 0.76f, 0.48f},

                {0.72f, 0.32f, 0.82f}
            };

            traffic.push_back({

                l,

                -85,

                palette[rand() % 4]

            });
        }

        // Move traffic cars
        for(auto &t : traffic) {

            t.z += (speed * 0.83f + 4.0f) * dt;

            // Collision detection
            if(fabs(playerX - lanes[t.lane]) < 1.68f
               && fabs(carZ - t.z) < 3.35f) {

                gameOver = true;
            }
        }

        // Score calculation
        if(!gameOver) {

            for(const auto &t : traffic) {

                if(t.z > 16) {
                    score += 10;
                }
            }

            // Remove passed cars
            traffic.erase(

                remove_if(
                    traffic.begin(),
                    traffic.end(),

                    [](const Traffic &t) {
                        return t.z > 16;
                    }
                ),

                traffic.end()
            );

            best = max(best, score);
        }
    }

    glutPostRedisplay();

    glutTimerFunc(16, update, 0);
}


// NORMAL KEYBOARD CONTROLS


void keyboard(unsigned char k, int, int) {

    // Escape to exit
    if(k == 27) {
        exit(0);
    }

    // Restart game
    if(k == 'r' || k == 'R') {
        reset();
    }

    // Pause and resume
    if((k == 'p' || k == 'P' || k == ' ')
       && !gameOver) {

        paused = !paused;
    }

    // Day and night toggle
    if(k == 'n' || k == 'N') {
        night = !night;
    }

    glutPostRedisplay();
}


// ARROW KEY CONTROLS


void special(int k, int, int) {

    if(gameOver || paused) {
        return;
    }

    // Move left
    if(k == GLUT_KEY_LEFT) {
        lane = max(0, lane - 1);
    }

    // Move right
    if(k == GLUT_KEY_RIGHT) {
        lane = min(2, lane + 1);
    }

    // Increase speed
    if(k == GLUT_KEY_UP) {
        speed = min(46.0f, speed + 3);
    }

    // Decrease speed
    if(k == GLUT_KEY_DOWN) {
        speed = max(12.0f, speed - 3);
    }
}

// WINDOW RESIZE AND PERSPECTIVE


void reshape(int w, int h) {

    winW = max(1, w);
    winH = max(1, h);

    glViewport(0, 0, winW, winH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(
        55.0,
        static_cast<double>(winW) / winH,
        0.1,
        180
    );

    glMatrixMode(GL_MODELVIEW);
}


// MAIN FUNCTION


int main(int argc, char** argv) {

    srand(static_cast<unsigned>(time(nullptr)));

    glutInit(&argc, argv);

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH
    );

    glutInitWindowSize(winW, winH);

    glutInitWindowPosition(100, 50);

    glutCreateWindow(
        "Highway Racer 3D - Computer Graphics Project"
    );

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(
        GL_FRONT_AND_BACK,
        GL_AMBIENT_AND_DIFFUSE
    );

    glEnable(GL_LIGHT0);

    glShadeModel(GL_SMOOTH);

    reset();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);

    lastTime = glutGet(GLUT_ELAPSED_TIME);

    glutTimerFunc(16, update, 0);

    glutMainLoop();

    return 0;
}

