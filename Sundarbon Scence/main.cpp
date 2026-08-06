#include <GL/glut.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include <cmath>
#include <cstdlib>
#include <ctime>


// ---------------- Window ----------------
int width_S = 1100;
int height_S = 650;

// ---------------- Toggles ----------------
bool isNight_Sundarban = false;
bool isRain_Sundarban = false;

const int RAIN_DROPS = 250;
float rainX[RAIN_DROPS], rainY[RAIN_DROPS];

const int FIREFLY_COUNT = 40;
float fireflyX[FIREFLY_COUNT], fireflyY[FIREFLY_COUNT], fireflyPhase[FIREFLY_COUNT];


// ---------------- Boats (staggered depth + size for perspective) ----------------
struct BoatState { float x, y, speed, scale; };
BoatState boats[4] = {
    { 550, -height_S/2.0f + 35, 1.6f, 0.85f },
    { 780, -height_S/2.0f + 55, 1.2f, 1.00f },
    { 300, -height_S/2.0f + 70, 1.4f, 1.10f },
    { 950, -height_S/2.0f + 90, 0.9f, 1.25f }
};


// ---------------- Clouds ----------------
float cloudX1_S = 350, cloudX2 = 650, cloudX3 = 950;


// ---------------- Tiger / Deer (chase pair) ----------------
float deerX = -900;
float deerSpeed = 5.2f;      // deer runs fast
float chaseGap = 150.0f;     // tiger stays this far behind the deer
float tigerSpeed = 5.0f;     // slightly slower so it never quite catches up


// ---------------- Fish (swim inside the river) ----------------
const int FISH_COUNT = 10;
float fishX[FISH_COUNT], fishY[FISH_COUNT], fishSpeed[FISH_COUNT];


// ---------------- Snake (swims inside the river) ----------------
float snakeX;
float snakeY;
const int numSegments_S = 15;
const float segmentLength_S = 7.0f;
const float bodyRadius_S = 4.0f;
float waveAmplitude_S = 7.0f;
float waveFrequency = 0.4f;
float timeValue_S = 0.0f;

// ---------------- Birds (V formation) ----------------
const int BIRD_COUNT = 9;
float birdX[BIRD_COUNT];
float birdY[BIRD_COUNT];

// =====================================================
//  Helper primitives
// =====================================================

void drawSundarbanCircle(float cx, float cy, float r, int num_segments) {
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= num_segments; i++) {
        float theta = 2.0f * 3.1416f * i / num_segments;
        glVertex2f(cx + r * cosf(theta), cy + r * sinf(theta));
    }
    glEnd();
}

// Soft shadow ellipse under trees/animals for grounding
void drawSundarbanShadow(float cx, float cy, float rx, float ry) {
    glColor4f(0.0f, 0.0f, 0.0f, 0.15f);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i <= 40; i++) {
        float theta = 2.0f * 3.1416f * i / 40;
        glVertex2f(cx + rx * cosf(theta), cy + ry * sinf(theta));
    }
    glEnd();
}


// =====================================================
//  Snake — slimmer, more natural taper
// =====================================================

void drawSundarbanSnake(float baseX, float baseY, float time) {
    glPushMatrix();
    glTranslatef(baseX, baseY, 0.0f);

    for (int i = 0; i < numSegments_S; i++) {
        float x = i * segmentLength_S;
        float y = waveAmplitude_S * sin(waveFrequency * i + time);
        float taper = bodyRadius_S * (0.6f + 0.4f * (float)i / numSegments_S); // thicker near head
        glColor3f(0.05f + 0.02f*i, 0.45f + 0.01f*i, 0.05f);
        drawSundarbanCircle(x, y, taper, 30);
    }

    glColor3f(0.05f, 0.55f, 0.05f);
    float headY_S = waveAmplitude_S * sin(time);
    drawSundarbanCircle(numSegments_S * segmentLength_S, headY_S, bodyRadius_S * 1.8f, 40);

    glColor3f(1.0f, 1.0f, 1.0f);
    drawSundarbanCircle(numSegments_S * segmentLength_S + 6, headY_S + 4, 1.6f, 16);
    drawSundarbanCircle(numSegments_S * segmentLength_S + 6, headY_S - 4, 1.6f, 16);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawSundarbanCircle(numSegments_S * segmentLength_S + 6, headY_S + 4, 0.8f, 16);
    drawSundarbanCircle(numSegments_S * segmentLength_S + 6, headY_S - 4, 0.8f, 16);

    glColor3f(0.85f, 0.1f, 0.1f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
        glVertex2f(numSegments_S * segmentLength_S + 16, headY_S);
        glVertex2f(numSegments_S * segmentLength_S + 24, headY_S + 4);
        glVertex2f(numSegments_S * segmentLength_S + 16, headY_S);
        glVertex2f(numSegments_S * segmentLength_S + 24, headY_S - 4);
    glEnd();

    glPopMatrix();
}


// =====================================================
//  Tree variants — proportions corrected (trunk : canopy
//  ratios closer to real mangrove/forest trees)
// =====================================================



// Conical mangrove-type tree
void drawSundarbanTree1(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.32f, 0.20f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(-4, 0); glVertex2f(4, 0);
        glVertex2f(3, 35); glVertex2f(-3, 35);
    glEnd();

    glColor3f(0.06f, 0.42f, 0.10f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-22, 30); glVertex2f(0, 60); glVertex2f(22, 30);
    glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(-17, 45); glVertex2f(0, 72); glVertex2f(17, 45);
    glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(-11, 60); glVertex2f(0, 84); glVertex2f(11, 60);
    glEnd();

    glPopMatrix();
}

// Round bushy canopy tree
void drawSundarbanTree2(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.35f, 0.22f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(-3, 0); glVertex2f(3, 0);
        glVertex2f(3, 22); glVertex2f(-3, 22);
    glEnd();

    glColor3f(0.10f, 0.45f, 0.15f);
    for (int i = -1; i <= 1; i++) {
        glBegin(GL_POLYGON);
        for (int j = 0; j < 60; j++) {
            float angle = 2.0f * M_PI * j / 60;
            glVertex2f(cos(angle) * 13 + i * 9, sin(angle) * 13 + 30);
        }
        glEnd();
    }
    glPopMatrix();
}

// Thin swaying sapling
void drawSundarbanTree3(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.30f, 0.20f, 0.12f);
    glBegin(GL_QUADS);
        glVertex2f(-2, 0); glVertex2f(2, 0);
        glVertex2f(2, 48); glVertex2f(-2, 48);
    glEnd();

    glColor3f(0.08f, 0.5f, 0.12f);
    glLineWidth(2.0f);
    for (int i = 0; i < 6; i++) {
        glBegin(GL_LINES);
            glVertex2f(0, 48);
            glVertex2f(cos(i * M_PI / 3.0f) * 20, 48 + sin(i * M_PI / 3.0f) * 20);
        glEnd();
    }
    glPopMatrix();
}

// Clustered shrub
void drawSundarbanTree5(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.32f, 0.18f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(-2, 0); glVertex2f(2, 0);
        glVertex2f(2, 14); glVertex2f(-2, 14);
    glEnd();

    glColor3f(0.10f, 0.42f, 0.10f);
    for (int i = 0; i < 3; ++i) {
        float offset = (i - 1) * 8;
        glBegin(GL_POLYGON);
        for (int j = 0; j < 60; ++j) {
            float theta = 2.0f * M_PI * j / 60;
            glVertex2f(offset + cos(theta) * 8, 20 + sin(theta) * 8);
        }
        glEnd();
    }
    glPopMatrix();
}

// Full round canopy (mango-style, but smaller & realistic)
void drawSundarbanTree8(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.28f, 0.17f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(-3, 0); glVertex2f(3, 0);
        glVertex2f(3, 24); glVertex2f(-3, 24);
    glEnd();

    glColor3f(0.06f, 0.38f, 0.08f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0, 55);
        for (int i = 0; i <= 60; i++) {
            float angle = 2.0f * M_PI * i / 60;
            glVertex2f(22 * cosf(angle), 30 + 22 * sinf(angle));
        }
    glEnd();
    glPopMatrix();
}

// Round-leaf tree, corrected proportions
void drawSundarbanRoundLeafTree(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    glColor3f(0.32f, 0.20f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(-8, 0); glVertex2f(8, 0);
        glVertex2f(5, 45); glVertex2f(-5, 45);
    glEnd();

    glColor3f(0.08f, 0.45f, 0.10f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0, 68);
        for (int i = 0; i <= 60; i++) {
            float angle = 2.0f * 3.1416f * i / 60;
            glVertex2f(24 * cosf(angle), 24 * sinf(angle) + 68);
        }
    glEnd();
    glPopMatrix();
}

// Layered pine-like silhouette tree (used for distant tree-line)
void drawSundarbanSimpleTree(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    glColor3f(0.26f, 0.17f, 0.12f);
    glBegin(GL_QUADS);
        glVertex2f(-5, 0); glVertex2f(5, 0);
        glVertex2f(4, 24); glVertex2f(-4, 24);
    glEnd();

    glColor3f(0.05f, 0.32f, 0.08f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-20, 20); glVertex2f(20, 20); glVertex2f(0, 55);
    glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(-15, 40); glVertex2f(15, 40); glVertex2f(0, 68);
    glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(-10, 55); glVertex2f(10, 55); glVertex2f(0, 78);
    glEnd();
    glPopMatrix();
}



// =====================================================
//  Deer — corrected body proportions (longer neck/legs)
// =====================================================


void drawSundarbanLeg(float x, float y) {
    glBegin(GL_POLYGON);
    glVertex2f(x, y);
    glVertex2f(x + 3, y);
    glVertex2f(x + 3, y - 18);
    glVertex2f(x, y - 18);
    glEnd();
}

void drawSundarbanAntlers(float x, float y) {
    glLineWidth(1.6f);
    glBegin(GL_LINES);
    glVertex2f(x, y); glVertex2f(x - 6, y + 14);
    glVertex2f(x, y); glVertex2f(x + 6, y + 14);
    glVertex2f(x - 3, y + 9); glVertex2f(x - 9, y + 16);
    glVertex2f(x + 3, y + 9); glVertex2f(x + 9, y + 16);
    glEnd();
}

void drawSundarbanDeer(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    drawSundarbanShadow(20, -2, 26, 5);

    // Body (elongated, natural barrel shape)
    glColor3f(0.72f, 0.52f, 0.30f);
    glBegin(GL_POLYGON);
        glVertex2f(0, 18);
        glVertex2f(38, 18);
        glVertex2f(40, 8);
        glVertex2f(34, 0);
        glVertex2f(4, 0);
        glVertex2f(-2, 8);
    glEnd();

    // Legs
    glColor3f(0.60f, 0.42f, 0.24f);
    drawSundarbanLeg(4, 0);
    drawSundarbanLeg(12, 0);
    drawSundarbanLeg(24, 0);
    drawSundarbanLeg(32, 0);

    // Neck
    glColor3f(0.72f, 0.52f, 0.30f);
    glBegin(GL_POLYGON);
        glVertex2f(33, 17);
        glVertex2f(40, 17);
        glVertex2f(44, 34);
        glVertex2f(37, 34);
    glEnd();

    // Head
    glBegin(GL_POLYGON);
        glVertex2f(37, 33);
        glVertex2f(50, 33);
        glVertex2f(50, 40);
        glVertex2f(37, 40);
    glEnd();

    // Ear
    glColor3f(0.60f, 0.42f, 0.24f);
    glBegin(GL_TRIANGLES);
        glVertex2f(38, 40);
        glVertex2f(41, 45);
        glVertex2f(42, 40);
    glEnd();

    // Eye
    glColor3f(0.0, 0.0, 0.0);
    glPointSize(2.5f);
    glBegin(GL_POINTS);
        glVertex2f(48, 37);
    glEnd();

    // Tail
    glColor3f(0.4f, 0.28f, 0.16f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0, 15);
        glVertex2f(-6, 17);
        glVertex2f(-4, 10);
    glEnd();

    // Antlers
    glColor3f(0.35f, 0.24f, 0.14f);
    drawSundarbanAntlers(42, 40);

    // White belly + spots for a fawn-like realistic touch
    glColor3f(0.95f, 0.9f, 0.8f);
    glBegin(GL_QUADS);
        glVertex2f(6, 0); glVertex2f(30, 0);
        glVertex2f(30, 4); glVertex2f(6, 4);
    glEnd();

    glPopMatrix();
}



// =====================================================
//  Royal Bengal Tiger — corrected proportions:
//  longer body, proper stripe density, raised head
// =====================================================


void drawSundarbanTiger(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    drawSundarbanShadow(10, -3, 55, 7);

    // Body
    glColor3f(0.92f, 0.55f, 0.10f);
    glBegin(GL_POLYGON);
        glVertex2f(-55, 0); glVertex2f(45, 0);
        glVertex2f(48, 26); glVertex2f(-58, 24);
    glEnd();

    // Belly (lighter underside)
    glColor3f(0.98f, 0.85f, 0.65f);
    glBegin(GL_QUADS);
        glVertex2f(-50, 0); glVertex2f(40, 0);
        glVertex2f(40, 7); glVertex2f(-50, 7);
    glEnd();

    // Stripes (denser, thinner, more natural)
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(2.2f);
    for (int i = -50; i <= 40; i += 11) {
        glBegin(GL_LINE_STRIP);
            glVertex2f(i, 2);
            glVertex2f(i + 5, 14);
            glVertex2f(i + 2, 25);
        glEnd();
    }

    // Head (raised, alert)
    glColor3f(0.92f, 0.55f, 0.10f);
    glBegin(GL_POLYGON);
        glVertex2f(40, 14); glVertex2f(66, 18);
        glVertex2f(68, 34); glVertex2f(38, 30);
    glEnd();

    // Muzzle
    glColor3f(0.98f, 0.9f, 0.8f);
    glBegin(GL_POLYGON);
        glVertex2f(60, 16); glVertex2f(70, 19);
        glVertex2f(69, 26); glVertex2f(59, 23);
    glEnd();

    // Head stripes
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(1.6f);
    glBegin(GL_LINES);
        glVertex2f(44, 22); glVertex2f(48, 32);
        glVertex2f(50, 20); glVertex2f(54, 31);
    glEnd();

    // Eye
    glColor3f(0, 0, 0);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
        glVertex2f(61, 27);
    glEnd();

    // Ears
    glColor3f(0.92f, 0.55f, 0.10f);
    glBegin(GL_TRIANGLES);
        glVertex2f(40, 30); glVertex2f(44, 40); glVertex2f(48, 30);
        glVertex2f(52, 30); glVertex2f(56, 40); glVertex2f(60, 30);
    glEnd();

    // Legs (thicker, natural stance)
    glColor3f(0.92f, 0.55f, 0.10f);
    for (int i = -48; i <= 30; i += 26) {
        glBegin(GL_QUADS);
            glVertex2f(i, -22);
            glVertex2f(i + 10, -22);
            glVertex2f(i + 8, 2);
            glVertex2f(i, 2);
        glEnd();
    }

    // Tail (curved via short segments)
    glColor3f(0.92f, 0.55f, 0.10f);
    glLineWidth(6.0f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(-55, 20);
        glVertex2f(-70, 15);
        glVertex2f(-78, 24);
        glVertex2f(-74, 34);
    glEnd();

    glPopMatrix();
}



// =====================================================
//  Environment layers
// =====================================================



// Sky with vertical gradient (day) or deep navy gradient (night)
void drawSundarbanSky() {
    glBegin(GL_QUADS);
    if (isNight_Sundarban) {
        glColor3f(0.02f, 0.02f, 0.10f);
        glVertex2f(-width_S/2.0f, height_S/2.0f);
        glVertex2f(width_S/2.0f, height_S/2.0f);
        glColor3f(0.08f, 0.08f, 0.22f);
        glVertex2f(width_S/2.0f, -height_S/2.0f + 60);
        glVertex2f(-width_S/2.0f, -height_S/2.0f + 60);
    } else {
        glColor3f(0.40f, 0.70f, 0.95f);
        glVertex2f(-width_S/2.0f, height_S/2.0f);
        glVertex2f(width_S/2.0f, height_S/2.0f);
        glColor3f(0.75f, 0.90f, 0.98f);
        glVertex2f(width_S/2.0f, -height_S/2.0f + 60);
        glVertex2f(-width_S/2.0f, -height_S/2.0f + 60);
    }
    glEnd();
}



// Distant hazy tree-line silhouette for depth (parallax layer)
void drawSundarbanTreeLine() {
    glColor3f(isNight_Sundarban ? 0.05f : 0.20f,
              isNight_Sundarban ? 0.10f : 0.38f,
              isNight_Sundarban ? 0.10f : 0.20f);
    float baseY = -height_S/2.0f + 60;
    glBegin(GL_POLYGON);
        glVertex2f(-width_S/2.0f, baseY);
        for (float x = -width_S/2.0f; x <= width_S/2.0f; x += 30) {
            float bump = 18 + 10 * sinf(x * 0.05f);
            glVertex2f(x, baseY + bump);
        }
        glVertex2f(width_S/2.0f, baseY);
    glEnd();
}














// River — true water-blue gradient (deep blue at bottom, bright
// sky-reflecting blue near the bank) with moving ripple highlights
void drawSundarbanRiver() {
    float top = -height_S/2.0f + 400;     // river/soil border
    float bottom = -height_S/2.0f + 20;  // river/sky-edge border

    glBegin(GL_QUADS);
        if (isNight_Sundarban) {
            glColor3f(0.02f, 0.08f, 0.22f);
            glVertex2f(-width_S/2.0f, top);
            glVertex2f(width_S/2.0f, top);
            glColor3f(0.01f, 0.03f, 0.12f);
            glVertex2f(width_S/2.0f, bottom);
            glVertex2f(-width_S/2.0f, bottom);
        } else {
            glColor3f(0.10f, 0.45f, 0.85f);   // bright water blue near bank
            glVertex2f(-width_S/2.0f, top);
            glVertex2f(width_S/2.0f, top);
            glColor3f(0.02f, 0.20f, 0.55f);   // deep blue further out
            glVertex2f(width_S/2.0f, bottom);
            glVertex2f(-width_S/2.0f, bottom);
        }
    glEnd();






    // Ripple highlights (animated with time so the water looks alive)
    glColor4f(1.0f, 1.0f, 1.0f, 0.25f);
    glLineWidth(1.0f);
    for (int i = 0; i < 10; i++) {
        float ry = bottom + (top - bottom) * (i / 10.0f);
        glBegin(GL_LINE_STRIP);
        for (float x = -width_S/2.0f; x <= width_S/2.0f; x += 40) {
            glVertex2f(x, ry + 2.5f * sinf(x * 0.03f + i + timeValue_S));
        }
        glEnd();
    }
}



// Small fish silhouette (body + tail), used inside the river
void drawSundarbanFish(float x, float y, float facing) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(facing, 1.0f, 1.0f);

    glColor3f(0.85f, 0.55f, 0.10f); // golden river fish
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0, 0);
        for (int i = 0; i <= 20; i++) {
            float theta = 2.0f * 3.1416f * i / 20;
            glVertex2f(4.0f * cosf(theta), 2.0f * sinf(theta));
        }
    glEnd();

    glBegin(GL_TRIANGLES);
        glVertex2f(-4, 0);
        glVertex2f(-9, 3);
        glVertex2f(-9, -3);
    glEnd();

    glPopMatrix();
}

void initFish() {
    float top = -height_S/2.0f + 55;
    float bottom = -height_S/2.0f + 25;
    for (int i = 0; i < FISH_COUNT; i++) {
        fishX[i] = (rand() % width_S) - width_S/2.0f;
        fishY[i] = bottom + (rand() % (int)(top - bottom));
        fishSpeed[i] = 1.0f + (rand() % 15) / 10.0f;
    }
}

void drawSundarbanAllFish() {
    for (int i = 0; i < FISH_COUNT; i++)
        drawSundarbanFish(fishX[i], fishY[i], (i % 2 == 0) ? 1.0f : -1.0f);
}

void updateFish() {
    float top = -height_S/2.0f + 55;
    float bottom = -height_S/2.0f + 25;
    for (int i = 0; i < FISH_COUNT; i++) {
        float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        fishX[i] += dir * fishSpeed[i];
        fishY[i] += 0.3f * sinf(timeValue_S * 2.0f + i);
        if (fishY[i] < bottom) fishY[i] = bottom;
        if (fishY[i] > top) fishY[i] = top;
        if (dir > 0 && fishX[i] > width_S/2.0f + 20) fishX[i] = -width_S/2.0f - 20;
        if (dir < 0 && fishX[i] < -width_S/2.0f - 20) fishX[i] = width_S/2.0f + 20;
    }
}




// Muddy soil bank, textured with subtle horizontal streaks
void drawSundarbanSoil() {
    glBegin(GL_QUADS);
        glColor3f(0.42f, 0.24f, 0.10f);
        glVertex2f(-width_S/2.0f, -height_S/2.0f + 160);
        glVertex2f(width_S/2.0f, -height_S/2.0f + 100);
        glColor3f(0.55f, 0.32f, 0.14f);
        glVertex2f(width_S/2.0f, -height_S/4.0f + 60);
        glVertex2f(-width_S/2.0f, -height_S/4.0f + 60);
    glEnd();
}




// =====================================================
//  Fractal branch tree (kept, proportion tuned)
// =====================================================
void drawSundarbanBranch(float x1, float y1, float angle, float length, float thickness) {
    float x2 = x1 + length * cos(angle);
    float y2 = y1 + length * sin(angle);

    glColor3f(0.30f, 0.20f, 0.12f);
    glLineWidth(thickness);
    glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
    glEnd();

    if (length > 4) {
        if (length < 16) {
            glColor3f(0.08f, 0.45f, 0.10f);
            glPointSize(3.5f);
            glBegin(GL_POINTS);
                glVertex2f(x2, y2);
            glEnd();
        }
        drawSundarbanBranch(x2, y2, angle - 0.32f, length * 0.7f, thickness * 0.72f);
        drawSundarbanBranch(x2, y2, angle + 0.32f, length * 0.7f, thickness * 0.72f);
    }
}

void drawSundarbanTree(float xOffset, float baseScale, float groundY) {
    glPushMatrix();
    glTranslatef(xOffset, groundY, 0.0f);
    drawSundarbanBranch(0, 0, 1.57f, 85 * baseScale, 8);
    glPopMatrix();
}



// =====================================================
//  Mango / mangrove / bamboo / palm — proportion-tuned
// =====================================================
void drawSundarbanMangoTree(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    glColor3f(0.30f, 0.20f, 0.12f);
    glLineWidth(6);
    glBegin(GL_LINES);
        glVertex2f(0, 0);
        glVertex2f(0, 95);
    glEnd();

    glColor3f(0.05f, 0.35f, 0.08f);
    for (int i = 0; i < 5; i++) {
        float angle = i * 2 * 3.1416f / 5;
        glBegin(GL_TRIANGLE_FAN);
            glVertex2f(0, 95);
            for (int j = 0; j <= 20; j++) {
                float theta = j * 3.1416f / 20;
                float xLeaf = cos(theta) * 26 * (1 - j/20.0f) * 0.85f + cos(angle) * 30;
                float yLeaf = sin(theta) * 26 * (1 - j/20.0f) * 0.85f + sin(angle) * 30 + 95;
                glVertex2f(xLeaf, yLeaf);
            }
        glEnd();
    }
    glPopMatrix();
}

void drawSundarbanMangrove(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.30f, 0.20f, 0.12f);
    glLineWidth(5);
    glBegin(GL_LINES);
        glVertex2f(0, 0);
        glVertex2f(0, 42);
    glEnd();

    glLineWidth(2.2f);
    for (int i = -3; i <= 3; i++) {
        if (i == 0) continue;
        glBegin(GL_LINES);
            glVertex2f(0, 6);
            glVertex2f(i * 6, -8);
        glEnd();
    }

    glColor3f(0.06f, 0.4f, 0.08f);
    for (int i = 0; i < 3; i++) {
        glBegin(GL_TRIANGLES);
            glVertex2f(0, 42 - i * 9);
            glVertex2f(-10, 28 - i * 9);
            glVertex2f(10, 28 - i * 9);
        glEnd();
    }
    glPopMatrix();
}

void drawSundarbanBamboo(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(s, s, 1.0f);

    glColor3f(0.15f, 0.5f, 0.15f);
    for (int i = -1; i <= 1; i++) {
        glLineWidth(4);
        glBegin(GL_LINES);
            glVertex2f(i * 5, 0);
            glVertex2f(i * 5, 55);
        glEnd();
        glLineWidth(2);
        for (int j = 0; j < 5; j++) {
            glBegin(GL_LINES);
                glVertex2f(i * 5 - 3, j * 10 + 4);
                glVertex2f(i * 5 + 3, j * 10 + 4);
            glEnd();
        }
    }

    glColor3f(0.10f, 0.55f, 0.10f);
    for (int i = 0; i < 3; i++) {
        glBegin(GL_POLYGON);
            glVertex2f(7, 40 + i * 4);
            glVertex2f(28, 48 + i * 7);
            glVertex2f(7, 55 + i * 4);
        glEnd();
        glBegin(GL_POLYGON);
            glVertex2f(-7, 40 + i * 4);
            glVertex2f(-28, 48 + i * 7);
            glVertex2f(-7, 55 + i * 4);
        glEnd();
    }
    glPopMatrix();
}

void drawSundarbanPalmTree(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    // Slightly curved trunk (segmented)
    glColor3f(0.34f, 0.23f, 0.13f);
    glLineWidth(5);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0, 0);
        glVertex2f(2, 40);
        glVertex2f(5, 80);
        glVertex2f(8, 115);
    glEnd();

    glColor3f(0.08f, 0.42f, 0.10f);
    glLineWidth(2.5f);
    for (int i = 0; i < 6; i++) {
        float ang = (float)i / 5.0f * 3.1416f; // 0..PI spread on top
        float spread = 34 - fabs(3 - i) * 4;
        glBegin(GL_LINES);
            glVertex2f(8, 115);
            glVertex2f(8 + spread * cosf(ang) , 115 + spread * 0.6f * sinf(ang) + 6);
        glEnd();
    }
    glPopMatrix();
}

void drawSundarbanCoconutTree(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    glColor3f(0.34f, 0.23f, 0.13f);
    glLineWidth(4.5f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(0, 0);
        glVertex2f(-2, 45);
        glVertex2f(1, 90);
        glVertex2f(4, 118);
    glEnd();

    glColor3f(0.10f, 0.48f, 0.12f);
    glLineWidth(2.2f);
    for (int i = 0; i < 6; i++) {
        float offset = i * 6;
        glBegin(GL_LINES);
            glVertex2f(4, 118);
            glVertex2f(-26 + offset, 138 + (i%2)*4);
            glVertex2f(4, 118);
            glVertex2f(26 - offset, 138 + (i%2)*4);
        glEnd();
    }
    glPopMatrix();
}






// =====================================================
//  Boats with reflection
// =====================================================


void drawSundarbanBoat(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);

    // Reflection (flipped, translucent-ish via darker color since no blending assumed)
    glColor3f(0.08f, 0.25f, 0.40f);
    glBegin(GL_POLYGON);
        glVertex2f(-45, -2);
        glVertex2f(38, -2);
        glVertex2f(14, -9);
        glVertex2f(-14, -9);
    glEnd();

    // Hull
    glColor3f(0.28f, 0.16f, 0.08f);
    glBegin(GL_POLYGON);
        glVertex2f(-45, 0);
        glVertex2f(38, 0);
        glVertex2f(14, -8);
        glVertex2f(-14, -8);
    glEnd();

    // Cabin
    glColor3f(0.75f, 0.65f, 0.35f);
    glBegin(GL_QUADS);
        glVertex2f(-16, 0);
        glVertex2f(12, 0);
        glVertex2f(8, 7);
        glVertex2f(-8, 7);
    glEnd();

    // Mast + small sail flag
    glColor3f(0.35f, 0.22f, 0.10f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
        glVertex2f(0, 7);
        glVertex2f(0, 22);
    glEnd();
    glColor3f(0.85f, 0.15f, 0.15f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0, 22);
        glVertex2f(8, 19);
        glVertex2f(0, 16);
    glEnd();

    glPopMatrix();
}




// =====================================================
//  Clouds — softer layered puffs
// =====================================================
void drawSundarbanCloud(float x, float y, float s) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(s, s, 1.0f);
    glColor3f(isNight_Sundarban ? 0.55f : 1.0f,
              isNight_Sundarban ? 0.55f : 1.0f,
              isNight_Sundarban ? 0.65f : 1.0f);

    drawSundarbanCircle(0, 0, 20, 40);
    drawSundarbanCircle(22, 6, 24, 40);
    drawSundarbanCircle(46, 0, 18, 40);
    drawSundarbanCircle(14, -8, 16, 40);
    drawSundarbanCircle(34, -8, 16, 40);
    glPopMatrix();
}



// =====================================================
//  Sun / Moon
// =====================================================
void drawSundarbanSun() {
    if (isNight_Sundarban) return;
    float sunX = width_S/2.0f - 140;
    float sunY = height_S/2.0f - 90;

    // Glow halo
    glColor3f(1.0f, 0.85f, 0.55f);
    drawSundarbanCircle(sunX, sunY, 62, 60);
    glColor3f(1.0f, 0.55f, 0.15f);
    drawSundarbanCircle(sunX, sunY, 42, 60);
    glColor3f(1.0f, 0.75f, 0.2f);
    drawSundarbanCircle(sunX, sunY, 30, 60);
}

void drawSundarbanMoon() {
    if (!isNight_Sundarban) return;
    float moonX = width_S/2.0f - 140;
    float moonY = height_S/2.0f - 90;

    glColor3f(0.85f, 0.85f, 0.7f);
    drawSundarbanCircle(moonX, moonY, 34, 60);
    // Crescent shadow
    glColor3f(0.02f, 0.02f, 0.10f);
    drawSundarbanCircle(moonX + 12, moonY + 6, 30, 60);

    // Stars
    glColor3f(1.0f, 1.0f, 1.0f);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 60; i++) {
        float sx = -width_S/2.0f + (i * 37) % width_S;
        float sy = height_S/4.0f + (i * 53) % (int)(height_S/2.0f);
        glVertex2f(sx, sy);
    }
    glEnd();
}



// =====================================================
//  Rain / Fireflies
// =====================================================



void drawSundarbanRain() {
    if (!isRain_Sundarban) return;
    glColor3f(0.65f, 0.75f, 1.0f);
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    for (int i = 0; i < RAIN_DROPS; i++) {
        glVertex2f(rainX[i], rainY[i]);
        glVertex2f(rainX[i] - 2, rainY[i] - 12);
    }
    glEnd();
}

void initFireflies() {
    for (int i = 0; i < FIREFLY_COUNT; i++) {
        fireflyX[i] = (rand() % width_S) - width_S/2.0f;
        fireflyY[i] = -height_S/4.0f + (rand() % 150);
        fireflyPhase[i] = (rand() % 100) / 10.0f;
    }
}

void drawSundarbanFireflies() {
    if (!isNight_Sundarban) return;
    for (int i = 0; i < FIREFLY_COUNT; i++) {
        float glow = 0.5f + 0.5f * sinf(timeValue_S + fireflyPhase[i]);
        glColor3f(0.9f * glow, 1.0f * glow, 0.4f * glow);
        drawSundarbanCircle(fireflyX[i], fireflyY[i], 1.6f, 8);
    }
}




// =====================================================
//  Birds — V formation
// =====================================================
void initBirds() {
    for (int i = 0; i < BIRD_COUNT; i++) {
        int half = BIRD_COUNT / 2;
        int rank = i - half;
        birdX[i] = width_S/2.0f + 60 - fabs(rank) * 22;
        birdY[i] = height_S/4.0f + 130 - fabs(rank) * 12;
    }
}

void drawSundarbanBird(float x, float y) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(1.4f);
    glBegin(GL_LINES);
        glVertex2f(0, 0);
        glVertex2f(-8, 6);
        glVertex2f(0, 0);
        glVertex2f(8, 6);
    glEnd();
    glPopMatrix();
}

void drawSundarbanAllBirds() {
    for (int i = 0; i < BIRD_COUNT; i++) {
        drawSundarbanBird(birdX[i], birdY[i]);
    }
}

void updateBirds() {
    for (int i = 0; i < BIRD_COUNT; i++) {
        birdX[i] -= 2.2f;
        if (birdX[i] < -width_S/2.0f - 50) {
            int half = BIRD_COUNT / 2;
            int rank = i - half;
            birdX[i] = width_S/2.0f + 60 - fabs((float)rank) * 22;
            birdY[i] = height_S/4.0f + 130 - fabs((float)rank) * 12 + (rand() % 20 - 10);
        }
    }
}




// =====================================================
//  Display
// =====================================================
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // --- Back to front depth order ---
    drawSundarbanSky();
    drawSundarbanSun();
    drawSundarbanMoon();

    // Distant hazy tree line (parallax, behind river)
    drawSundarbanTreeLine();

    drawSundarbanRiver();

    // Everything that swims lives strictly inside the river band
    drawSundarbanAllFish();
    drawSundarbanSnake(snakeX, snakeY, timeValue_S);
    for (int i = 0; i < 4; i++)
        drawSundarbanBoat(boats[i].x, boats[i].y, boats[i].scale);

    drawSundarbanSoil();




    // Ground level = a fixed line inside the soil band; every tree,
    // the tiger, and the deer are all anchored to this same line so
    // nothing looks like it's floating.
    float groundY = -height_S/4.0f + 25;

    // Mid-ground scattered trees along the bank (evenly spaced, varied scale for depth)
    for (int i = -5; i <= 5; i++) {
        float xpos = i * 150.0f + 40 * sinf((float)i);
        float scaleVar = 0.85f + 0.05f * ((i + 5) % 3);
        drawSundarbanTree(xpos, scaleVar, groundY);
    }

    // Coconut trees framing the riverbank, evenly spaced, rooted on groundY
    drawSundarbanCoconutTree(-260, groundY, 1.0f);
    drawSundarbanCoconutTree(-180, groundY, 0.9f);
    drawSundarbanCoconutTree(180, groundY, 0.95f);
    drawSundarbanCoconutTree(260, groundY, 1.05f);

    // Clouds
    drawSundarbanCloud(cloudX1_S, height_S/2.0f - 90, 1.0f);
    drawSundarbanCloud(cloudX2, height_S/2.0f - 70, 1.3f);
    drawSundarbanCloud(cloudX3, height_S/2.0f - 110, 0.8f);





    // Foreground forest belt — evenly spaced, varied species & scale,
    // all rooted on the same groundY so nothing floats above the soil
    for (int i = -6; i <= 6; i++) {
        float xpos = i * 95.0f;
        int kind = ((i + 6) % 4);
        float sc = 0.9f + 0.08f * ((i + 6) % 3);
        if (kind == 0) drawSundarbanTree1(xpos, groundY, sc);
        else if (kind == 1) drawSundarbanTree2(xpos, groundY, sc);
        else if (kind == 2) drawSundarbanTree3(xpos, groundY, sc);
        else drawSundarbanSimpleTree(xpos, groundY, sc);
    }



    // Accent trees: mango, round-leaf, mangrove, bamboo — spaced out, not stacked
    drawSundarbanMangoTree(-430, groundY, 1.0f);
    drawSundarbanMangoTree(410, groundY, 1.0f);
    drawSundarbanRoundLeafTree(-330, groundY, 0.9f);
    drawSundarbanRoundLeafTree(330, groundY, 0.9f);
    drawSundarbanMangrove(-500, groundY, 1.0f);
    drawSundarbanMangrove(500, groundY, 1.0f);
    drawSundarbanBamboo(-560, groundY, 1.0f);
    drawSundarbanBamboo(560, groundY, 1.0f);
    drawSundarbanTree5(60, groundY, 1.0f);
    drawSundarbanTree8(-60, groundY, 1.0f);

    // Palm clusters at the far edges only (no more stacking duplicates)
    drawSundarbanPalmTree(-620, groundY, 1.0f);
    drawSundarbanPalmTree(-600, groundY - 15, 0.85f);
    drawSundarbanPalmTree(620, groundY, 1.0f);
    drawSundarbanPalmTree(600, groundY - 15, 0.85f);

    // Deer herd — running fast, staggered slightly so it reads as a herd in flight
    drawSundarbanDeer(deerX, groundY, 1.0f);
    drawSundarbanDeer(deerX + 55, groundY + 3, 0.9f);
    drawSundarbanDeer(deerX + 105, groundY - 2, 1.05f);

    // Tiger chasing right behind the deer — same ground line, offset by chaseGap
    drawSundarbanTiger(deerX - chaseGap, groundY, 1.0f);

    drawSundarbanAllBirds();
    drawSundarbanFireflies();
    drawSundarbanRain();

    glFlush();
}





// =====================================================
//  Input
// =====================================================
void handleKeypress(unsigned char key, int x, int y) {
    if (key == 'n' || key == 'N') isNight_Sundarban = true;
    if (key == 'd' || key == 'D') isNight_Sundarban = false;
    if (key == 'r' || key == 'R') isRain_Sundarban = !isRain_Sundarban;
    glutPostRedisplay();
}








// =====================================================
//  Update / animation
// =====================================================
void update_S(int value) {
    for (int i = 0; i < 4; i++) {
        boats[i].x -= boats[i].speed;
        if (boats[i].x < -width_S/2.0f - 60)
            boats[i].x = width_S/2.0f + 60 + i * 40;
    }

    cloudX1_S -= 0.6f;
    cloudX2   -= 0.4f;
    cloudX3   -= 0.5f;
    if (cloudX1_S < -width_S/2.0f - 90) cloudX1_S = width_S/2.0f + 60;
    if (cloudX2   < -width_S/2.0f - 90) cloudX2   = width_S/2.0f + 100;
    if (cloudX3   < -width_S/2.0f - 90) cloudX3   = width_S/2.0f + 160;




    // Deer runs fast; tiger is glued to a fixed gap behind it, so it
    // always looks like it's actively chasing rather than two
    // independent animals crossing the screen.
    deerX += deerSpeed;
    if (deerX > width_S/2.0f + 150) {
        deerX = -width_S/2.0f - 200;
    }

    updateBirds();
    updateFish();





    // Snake swims across inside the river band (wraps independently of land)
    snakeX += 2.2f;
    if (snakeX > width_S/2.0f + 150) snakeX = -width_S/2.0f - 150;

    timeValue_S += 0.12f;

    if (isRain_Sundarban) {
        for (int i = 0; i < RAIN_DROPS; i++) {
            rainY[i] -= 6;
            if (rainY[i] < -height_S/2.0f) {
                rainY[i] = height_S/2.0f;
                rainX[i] = (rand() % width_S) - width_S/2.0f;
            }
        }
    }

    glutPostRedisplay();
    glutTimerFunc(25, update_S, 0);
}







// =====================================================
//  Reshape
// =====================================================
void reshape_S(int w, int h) {
    width_S = w;
    height_S = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-w/2, w/2, -h/2, h/2, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}









// =====================================================
//  Init helpers
// =====================================================
void initRain() {
    for (int i = 0; i < RAIN_DROPS; i++) {
        rainX[i] = (rand() % width_S) - width_S/2.0f;
        rainY[i] = (rand() % height_S) - height_S/2.0f;
    }
}










// =====================================================
//  Main
// =====================================================
int main(int argc, char** argv) {
    srand((unsigned)time(0));

    // River spans roughly [-height_S/2+20, -height_S/2+60]; keep the
    // snake's wave comfortably inside that band so it's swimming in
    // water, not resting on the mud bank.
    snakeX = -width_S/2.0f - 200;
    snakeY = -height_S/2.0f + 40;

    // Tiger starts already mid-chase, a fixed gap behind the deer
    deerX = -900;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(width_S, height_S);
    glutCreateWindow("Sundarban Project (Realistic) - AIUB");

    glClearColor(1.0, 1.0, 1.0, 1.0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    initRain();
    initBirds();
    initFireflies();
    initFish();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape_S);
    glutKeyboardFunc(handleKeypress);
    glutTimerFunc(0, update_S, 0);

    glutMainLoop();
    return 0;
}
