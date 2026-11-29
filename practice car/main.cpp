#include <GL/freeglut.h>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <ctime>

struct Object
{
    float x, z;
    int type;
};

std::vector<Object> objects;

float px = 0;
float speed = 0;
float health = 100;
float fuel = 100;
float nitro = 100;
float score = 0;
float road = 0;
float highScore = 0;

int mode = 0;
int cam = 0;
int W = 1000;
int H = 650;

bool night = false;
bool boost = false;

bool keys[256] = {};
bool arrows[256] = {};

float rnd()
{
    return float(rand()) / RAND_MAX;
}

void reset()
{
    px = speed = score = road = 0;

    health = 100;
    fuel = 100;
    nitro = 100;

    objects.clear();

    for(int i = 0; i < 15; i++)
    {
        objects.push_back({
            float((rand() % 3 - 1) * 3),
            -25.f - i * 15,
            rand() % 3
        });
    }

    mode = 1;
}

void cube(float x, float y, float z,
          float a, float b, float c,
          float r, float g, float bl)
{
    glColor3f(r, g, bl);

    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(a, b, c);
    glutSolidCube(1);
    glPopMatrix();
}

void car(float x, float z, bool player)
{
    float r = player ? 0.05f : 0.85f;
    float g = player ? 0.65f : 0.15f;
    float b = player ? 0.95f : 0.12f;

    // Main body
    cube(x, 0.55, z,
         1.65, 0.65, 3.1, r, g, b);

    // Lower bumper
    cube(x, 0.30, z,
         1.75, 0.20, 3.15,
         0.08, 0.08, 0.08);

    // Car cabin
    cube(x, 1.02, z + 0.15,
         1.25, 0.55, 1.5,
         0.12, 0.22, 0.32);

    // Roof
    cube(x, 1.32, z + 0.15,
         1.15, 0.10, 1.25, r, g, b);

    // Front hood
    cube(x, 0.82, z - 0.95,
         1.45, 0.12, 1.0, r, g, b);

    // Rear spoiler
    cube(x, 1.05, z + 1.35,
         1.65, 0.10, 0.30,
         0.08, 0.08, 0.08);

    for(int i = -1; i <= 1; i += 2)
    {
        cube(x + i * 0.55, 0.87, z + 1.35,
             0.10, 0.35, 0.12,
             0.08, 0.08, 0.08);

        // Wheels
        for(int j = -1; j <= 1; j += 2)
        {
            glPushMatrix();

            glTranslatef(
                x + i * 0.82,
                0.35,
                z + j * 0.96
            );

            glRotatef(90, 0, 1, 0);

            glColor3f(0.05, 0.05, 0.05);
            glutSolidTorus(0.12, 0.24, 12, 20);

            glColor3f(0.65, 0.65, 0.68);
            glutSolidTorus(0.06, 0.13, 10, 16);

            glPopMatrix();
        }

        // Rear lights
        cube(x + i * 0.55,
             0.55, z + 1.56,
             0.35, 0.16, 0.05,
             1, 0.05, 0.03);

        // Front headlights
        cube(x + i * 0.55,
             0.58, z - 1.56,
             0.35, 0.16, 0.05,
             1, 1, 0.85);
    }

    // Rear number plate
    cube(x, 0.45, z + 1.59,
         0.45, 0.18, 0.03,
         0.9, 0.9, 0.9);
}

void text(float x, float y, const char* s)
{
    glRasterPos2f(x, y);

    while(*s)
    {
        glutBitmapCharacter(
            GLUT_BITMAP_HELVETICA_18,
            *s++
        );
    }
}

void rectangle(float x, float y,
               float w, float h,
               float r, float g, float b)
{
    glColor3f(r, g, b);

    glBegin(GL_QUADS);

    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);

    glEnd();
}

void bar(float x, float y,
         float w, float h,
         float value,
         float r, float g, float b)
{
    value = std::max(0.f, std::min(100.f, value));

    rectangle(x, y, w, h, 0.15, 0.15, 0.18);

    rectangle(x, y, w * value / 100.f,
              h, r, g, b);
}



void tree(float x, float z, float k)
{
    cube(x, 0.9, z,
         0.30, 1.8, 0.30,
         0.40 * k, 0.24 * k, 0.12 * k);

    for(int i = 0; i < 3; i++)
    {
        glPushMatrix();

        glTranslatef(x, 1.3 + i * 0.85, z);
        glRotatef(-90, 1, 0, 0);

        glColor3f(
            0.08 * k,
            0.40 * k,
            0.15 * k
        );

        glutSolidCone(
            1.5 - i * 0.30,
            2.0,
            12,
            4
        );

        glPopMatrix();
    }
}

void mountain(float x, float z,
              float radius, float height)
{
    glPushMatrix();

    glTranslatef(x, -0.1, z);
    glRotatef(-90, 1, 0, 0);

    float k = night ? 0.35f : 1.f;

    glColor3f(
        0.38 * k,
        0.42 * k,
        0.45 * k
    );

    glutSolidCone(radius, height, 8, 4);

    glPopMatrix();
}

void streetLight(float x, float z)
{
    cube(x, 2.5, z,
         0.12, 5, 0.12,
         0.40, 0.40, 0.43);

    float direction = x > 0 ? -1.f : 1.f;

    cube(x + direction * 0.65,
         5, z,
         1.4, 0.12, 0.12,
         0.40, 0.40, 0.43);

    cube(x + direction * 1.25,
         4.95, z,
         0.45, 0.15, 0.35,
         night ? 1.f : 0.75f,
         night ? 0.95f : 0.75f,
         night ? 0.55f : 0.75f);
}

void drawEnvironment()
{
    float k = night ? 0.42f : 1.f;

    // Grass
    cube(0, -0.25, -90,
         150, 0.4, 260,
         0.19 * k,
         0.48 * k,
         0.23 * k);

    // Highway
    cube(0, -0.04, -90,
         10, 0.12, 260,
         0.19 * k,
         0.20 * k,
         0.23 * k);

    for(int i = -1; i <= 1; i += 2)
    {
        // Road boundary
        cube(i * 4.9, 0.04, -90,
             0.15, 0.04, 260,
             0.95 * k,
             0.95 * k,
             0.95 * k);

        // Roadside shoulder
        cube(i * 5.5, -0.02, -90,
             1.0, 0.10, 260,
             0.48 * k,
             0.48 * k,
             0.48 * k);

        // Guardrails
        cube(i * 6.2, 0.65, -90,
             0.15, 0.20, 260,
             0.65 * k,
             0.65 * k,
             0.68 * k);

        for(int j = -2; j < 30; j++)
        {
            float z = -j * 9 + fmod(road, 9.f);

            // Lane markings
            cube(i * 1.5, 0.04, z,
                 0.12, 0.04, 4,
                 0.95 * k,
                 0.95 * k,
                 0.95 * k);

            // Guardrail support
            cube(i * 6.2, 0.35, z,
                 0.15, 0.7, 0.15,
                 0.55 * k,
                 0.55 * k,
                 0.55 * k);

            tree(i * 9, z, k);

            if(j % 3 == 0)
            {
                streetLight(i * 7, z);
            }
        }

        // Mountains
        for(int j = 0; j < 8; j++)
        {
            float z = -j * 35 - 20;

            mountain(
                i * (25 + (j % 3) * 8),
                z,
                13 + j % 4,
                15 + (j % 4) * 5
            );
        }
    }
}

void drawObjects()
{
    for(auto &o : objects)
    {
        if(o.type == 0)
        {
            car(o.x, o.z, false);
        }
        else if(o.type == 1)
        {
            // Gold coin
            glPushMatrix();

            glTranslatef(o.x, 0.8, o.z);

            glRotatef(
                float(glutGet(GLUT_ELAPSED_TIME)) * 0.12f,
                0, 1, 0
            );

            glColor3f(1, 0.78, 0.05);
            glutSolidTorus(0.10, 0.28, 12, 24);

            glPopMatrix();
        }
        else
        {
            // Fuel container
            cube(o.x, 0.55, o.z,
                 0.55, 0.85, 0.40,
                 0.10, 0.90, 0.20);

            cube(o.x, 1.02, o.z,
                 0.25, 0.10, 0.25,
                 0.10, 0.10, 0.10);

            cube(o.x, 0.60, o.z + 0.21,
                 0.30, 0.25, 0.03,
                 1, 1, 1);
        }
    }
}

void drawHUD()
{
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluOrtho2D(0, W, 0, H);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    char buffer[200];

    // HUD background
    rectangle(10, H - 145,
              260, 135,
              0.04, 0.06, 0.09);

    glColor3f(1, 1, 1);

    snprintf(buffer, sizeof(buffer),
             "SPEED: %.0f km/h", speed);

    text(20, H - 35, buffer);

    snprintf(buffer, sizeof(buffer),
             "SCORE: %.0f", score);

    text(20, H - 60, buffer);

    text(20, H - 85, "HEALTH");

    bar(100, H - 87, 150, 12,
        health, 0.15, 0.85, 0.25);

    glColor3f(1, 1, 1);
    text(20, H - 108, "FUEL");

    bar(100, H - 110, 150, 12,
        fuel, 1, 0.65, 0.05);

    glColor3f(1, 1, 1);
    text(20, H - 131, "NITRO");

    bar(100, H - 133, 150, 12,
        nitro, 0.05, 0.65, 1);

    glColor3f(1, 1, 1);

    snprintf(buffer, sizeof(buffer),
             "HIGH SCORE: %.0f", highScore);

    text(std::max(20, W - 220),
         H - 35, buffer);

    rectangle(0, 0, W, 32,
              0.04, 0.06, 0.09);

    glColor3f(1, 1, 1);

    text(15, 11,
         "WASD / Arrows: Drive | SPACE: Nitro | "
         "C: Camera | N: Night | P: Pause | R: Restart");

    if(boost && mode == 1)
    {
        glColor3f(0.1, 0.8, 1);
        text(W / 2 - 75, 65, "NITRO ACTIVE!");
    }
}





void drawMenu()
{
    if(mode == 1)
        return;

    rectangle(
        W * 0.18f,
        H * 0.28f,
        W * 0.64f,
        H * 0.44f,
        0.04, 0.06, 0.10
    );

    glColor3f(0.1, 0.75, 1);

    if(mode == 0)
    {
        text(W * 0.35f,
             H * 0.63f,
             "HIGHWAY RACER 3D");

        glColor3f(1, 1, 1);

        text(W * 0.30f,
             H * 0.54f,
             "C++ OPENGL RACING GAME");

        text(W * 0.33f,
             H * 0.45f,
             "Press ENTER to Start");

        text(W * 0.33f,
             H * 0.37f,
             "Press ESC to Exit");
    }
    else if(mode == 2)
    {
        text(W * 0.43f,
             H * 0.60f,
             "PAUSED");

        glColor3f(1, 1, 1);

        text(W * 0.35f,
             H * 0.48f,
             "Press P to Resume");

        text(W * 0.35f,
             H * 0.38f,
             "Press R to Restart");
    }
    else if(mode == 3)
    {
        glColor3f(1, 0.15, 0.12);

        text(W * 0.40f,
             H * 0.62f,
             "GAME OVER");

        glColor3f(1, 1, 1);

        char buffer[100];

        snprintf(buffer, sizeof(buffer),
                 "Final Score: %.0f", score);

        text(W * 0.37f,
             H * 0.53f,
             buffer);

        snprintf(buffer, sizeof(buffer),
                 "High Score: %.0f", highScore);

        text(W * 0.37f,
             H * 0.46f,
             buffer);

        text(W * 0.30f,
             H * 0.36f,
             "Press ENTER or R to Restart");
    }
}

void display()
{
    glClearColor(
        night ? 0.025f : 0.48f,
        night ? 0.035f : 0.73f,
        night ? 0.09f : 0.94f,
        1
    );

    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(
        65,
        double(W) / std::max(H, 1),
        0.1,
        350
    );

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Chase camera
    if(cam == 0)
    {
        gluLookAt(
            px * 0.7, 5, 9,
            px, 0, -18,
            0, 1, 0
        );
    }

    // First-person camera
    else if(cam == 1)
    {
        gluLookAt(
            px, 1.7, -0.2,
            px, 1.0, -30,
            0, 1, 0
        );
    }

    // Top camera
    else
    {
        gluLookAt(
            px, 18, 8,
            px, 0, -15,
            0, 1, 0
        );
    }

    drawEnvironment();
    drawObjects();

    if(cam != 1)
    {
        car(px, 0, true);
    }

    // Nitro flame
    if(boost && mode == 1 && cam != 1)
    {
        for(int i = -1; i <= 1; i += 2)
        {
            glPushMatrix();

            glTranslatef(
                px + i * 0.45,
                0.30,
                1.60
            );

            glColor3f(0.05, 0.65, 1);

            glutSolidCone(
                0.13,
                0.8 + rnd() * 0.3,
                12,
                4
            );

            glPopMatrix();
        }
    }

    drawHUD();
    drawMenu();

    glutSwapBuffers();
}

void tick(int)
{
    if(mode == 1)
    {
        float dt = 0.016f;

        boost = keys[' '] && nitro > 0;

        float maxSpeed = boost ? 240.f : 160.f;

        // Acceleration
        if(keys['w'] || arrows[GLUT_KEY_UP])
        {
            speed += 85 * dt;
        }
        else
        {
            speed -= 20 * dt;
        }

        // Brake
        if(keys['s'] || arrows[GLUT_KEY_DOWN])
        {
            speed -= 120 * dt;
        }

        speed = std::max(
            0.f,
            std::min(maxSpeed, speed)
        );

        // Nitro
        if(boost)
        {
            speed = std::min(
                maxSpeed,
                speed + 100 * dt
            );

            nitro = std::max(
                0.f,
                nitro - 25 * dt
            );
        }
        else
        {
            nitro = std::min(
                100.f,
                nitro + 5 * dt
            );
        }

        // Steering
        float steering = 5.f * dt;

        if(speed > 0)
        {
            if(keys['a'] || arrows[GLUT_KEY_LEFT])
            {
                px -= steering;
            }

            if(keys['d'] || arrows[GLUT_KEY_RIGHT])
            {
                px += steering;
            }
        }

        px = std::max(
            -3.9f,
            std::min(3.9f, px)
        );

        // Road movement
        float travel = speed / 3.6f * dt;

        road += travel;
        score += travel;

        // Fuel consumption
        fuel = std::max(
            0.f,
            fuel - travel * 0.035f
        );

        // Traffic and collectibles
        for(auto &o : objects)
        {
            o.z += travel *
                   (o.type == 0 ? 0.65f : 1.f);

            float collisionZ =
                o.type == 0 ? 2.8f : 1.5f;

            float collisionX =
                o.type == 0 ? 1.55f : 1.0f;

            if(std::abs(o.z) < collisionZ &&
               std::abs(o.x - px) < collisionX)
            {
                if(o.type == 0)
                {
                    health = std::max(
                        0.f,
                        health - 25
                    );

                    speed *= 0.5f;
                }
                else if(o.type == 1)
                {
                    score += 100;
                }
                else
                {
                    fuel = std::min(
                        100.f,
                        fuel + 20
                    );
                }

                o.z = 10;
            }

            // Respawn
            if(o.z > 8)
            {
                o.z = -220 - rnd() * 30;

                o.x = float(
                    (rand() % 3 - 1) * 3
                );

                o.type = rand() % 3;
            }
        }

        highScore = std::max(
            highScore,
            score
        );

        // Game over
        if(health <= 0 || fuel <= 0)
        {
            mode = 3;
            speed = 0;
            boost = false;
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}




void down(unsigned char c, int, int)
{
    if(c >= 'A' && c <= 'Z')
    {
        c = c - 'A' + 'a';
    }

    // Exit
    if(c == 27)
    {
        exit(0);
    }

    if(!keys[c])
    {
        // Start or restart
        if(c == 13 || c == 'r')
        {
            reset();
        }

        // Pause and resume
        if(c == 'p' &&
           (mode == 1 || mode == 2))
        {
            mode = mode == 1 ? 2 : 1;
        }

        // Day and night mode
        if(c == 'n')
        {
            night = !night;
        }

        // Camera change
        if(c == 'c')
        {
            cam = (cam + 1) % 3;
        }

        // Fullscreen
        if(c == 'f')
        {
            glutFullScreenToggle();
        }
    }

    keys[c] = true;
}

void up(unsigned char c, int, int)
{
    if(c >= 'A' && c <= 'Z')
    {
        c = c - 'A' + 'a';
    }

    keys[c] = false;
}

void specialDown(int c, int, int)
{
    if(c >= 0 && c < 256)
    {
        arrows[c] = true;
    }
}

void specialUp(int c, int, int)
{
    if(c >= 0 && c < 256)
    {
        arrows[c] = false;
    }
}

void resize(int w, int h)
{
    W = std::max(1, w);
    H = std::max(1, h);

    glViewport(0, 0, W, H);
}

void initialize()
{
    glEnable(GL_DEPTH_TEST);

    glShadeModel(GL_SMOOTH);

    glEnable(GL_NORMALIZE);

    glClearColor(
        0.48f,
        0.73f,
        0.94f,
        1.0f
    );

    srand(
        static_cast<unsigned int>(
            time(nullptr)
        )
    );

    reset();

    mode = 0;
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH
    );

    glutInitWindowSize(W, H);

    glutInitWindowPosition(100, 50);

    glutCreateWindow(
        "Highway Racer 3D - Internship Portfolio"
    );

    initialize();

    glutDisplayFunc(display);

    glutReshapeFunc(resize);

    glutKeyboardFunc(down);

    glutKeyboardUpFunc(up);

    glutSpecialFunc(specialDown);

    glutSpecialUpFunc(specialUp);

    glutIgnoreKeyRepeat(1);

    glutTimerFunc(16, tick, 0);

    glutMainLoop();

    return 0;
}
