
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
#ifdef near
#undef near
#endif

#ifdef far
#undef far
#endif


// =========================================
// SUNDARBAN ENHANCED
// Computer Graphics Project
// C++ / OpenGL / GLUT
// =========================================

const float PI = 3.14159265359f;
const float W = 1100;
const float H = 650;

struct C {
    float r, g, b;
};

struct V {
    float x, y;
};

float t = 0;
float day = 1;
float deerX = -700;
float snakeX = -660;

bool night = false;
bool rain = false;
bool paused = false;
bool autoDay = false;
bool showHUD = true;

int lastTime = 0;

// =========================================
// BASIC GRAPHICS FUNCTIONS
// =========================================

float mixf(float a, float b, float k) {
    return a + (b - a) * k;
}

C mix(C a, C b, float k) {
    return {
        mixf(a.r, b.r, k),
        mixf(a.g, b.g, k),
        mixf(a.b, b.b, k)
    };
}

C lit(C c) {
    return mix(
        {
            c.r * .28f,
            c.g * .40f,
            c.b * .65f + .025f
        },
        c,
        day
    );
}

void col(C c, float a = 1) {
    glColor4f(c.r, c.g, c.b, a);
}

void poly(
    C c,
    std::initializer_list<V> p,
    float a = 1
) {
    col(c, a);

    glBegin(GL_POLYGON);

    for (auto v : p) {
        glVertex2f(v.x, v.y);
    }

    glEnd();
}

void rect(
    float x, float y,
    float w, float h,
    C c, float a = 1
) {
    poly(c, {
        {x, y},
        {x + w, y},
        {x + w, y + h},
        {x, y + h}
    }, a);
}

void ellipse(
    float x, float y,
    float rx, float ry,
    C c, float a = 1
) {
    col(c, a);

    glBegin(GL_TRIANGLE_FAN);

    glVertex2f(x, y);

    for (int i = 0; i <= 48; i++) {

        float q = 2 * PI * i / 48;

        glVertex2f(
            x + rx * cosf(q),
            y + ry * sinf(q)
        );
    }

    glEnd();
}

void gradEllipse(
    float x, float y,
    float rx, float ry,
    C mid, C edge,
    float a = 1,
    float ea = 1
) {
    glBegin(GL_TRIANGLE_FAN);

    col(mid, a);

    glVertex2f(x, y);

    col(edge, ea);

    for (int i = 0; i <= 64; i++) {

        float q = 2 * PI * i / 64;

        glVertex2f(
            x + rx * cosf(q),
            y + ry * sinf(q)
        );
    }

    glEnd();
}

void line(
    float x, float y,
    float xx, float yy,
    float w,
    C c,
    float a = 1
) {
    col(c, a);

    glLineWidth(w);

    glBegin(GL_LINES);

    glVertex2f(x, y);
    glVertex2f(xx, yy);

    glEnd();
}

void limb(
    float x, float y,
    float xx, float yy,
    float w, C c
) {
    float dx = xx - x;
    float dy = yy - y;

    float L = sqrtf(dx * dx + dy * dy);

    if (L < .01f)
        return;

    float nx = -dy * w / L;
    float ny = dx * w / L;

    poly(c, {
        {x + nx, y + ny},
        {x - nx, y - ny},
        {xx - nx, yy - ny},
        {xx + nx, yy + ny}
    });

    ellipse(x, y, w, w, c);
    ellipse(xx, yy, w, w, c);
}

float hash(int x) {

    unsigned n =
        (unsigned)x * 747796405u
        + 2891336453u;

    n = ((n >> ((n >> 28) + 4)) ^ n)
        * 277803737u;

    return float((n >> 22) ^ n)
        / 4294967295.0f;
}

void gradient(
    float y1,
    float y2,
    C bottom,
    C top
) {
    glBegin(GL_QUADS);

    col(bottom);

    glVertex2f(-550, y1);
    glVertex2f(550, y1);

    col(top);

    glVertex2f(550, y2);
    glVertex2f(-550, y2);

    glEnd();
}

float wrap(float x, float lo, float hi) {

    float d = hi - lo;

    float r = fmodf(x - lo, d);

    return lo + (r < 0 ? r + d : r);
}

float shore(float x) {

    return -151
        + 9 * sinf(x * .012f)
        + 4 * sinf(x * .032f);
}

void text(
    float x,
    float y,
    const char* s,
    void* font = GLUT_BITMAP_HELVETICA_12
) {
    glRasterPos2f(x, y);

    for (; *s; s++) {

        glutBitmapCharacter(font, *s);
    }
}

// =========================================
// SKY, SUN, MOON AND STARS
// =========================================

void sky() {

    C low = mix(
        {.12f, .19f, .31f},
        {.98f, .86f, .64f},
        day
    );

    C high = mix(
        {.018f, .035f, .105f},
        {.25f, .65f, .86f},
        day
    );

    if (rain) {

        low = mix(
            low,
            {.38f, .48f, .51f},
            .48f
        );

        high = mix(
            high,
            {.16f, .23f, .32f},
            .55f
        );
    }

    gradient(10, 325, low, high);

    // Night stars

    if (day < .9f) {

        for (int i = 0; i < 100; i++) {

            float x =
                -540 + 1080 * hash(i + 81);

            float y =
                100 + 215 * hash(i + 380);

            ellipse(
                x, y,
                .6f + hash(i + 4),
                .6f + hash(i + 4),
                {.85f, .91f, 1},
                (1 - day) *
                (.5f + .5f * sinf(t * 1.5f + i))
            );
        }
    }

    // Sun and glow

    if (day > .02f) {

        gradEllipse(
            365, 215,
            110, 110,
            {1, .86f, .49f},
            {1, .83f, .5f},
            day * .65f,
            0
        );

        ellipse(
            365, 215,
            31, 31,
            {1, .91f, .67f},
            day
        );
    }

    // Moon and glow

    if (day < .98f) {

        gradEllipse(
            -365, 227,
            78, 78,
            {.67f, .83f, 1},
            {.6f, .8f, 1},
            .23f * (1 - day),
            0
        );

        ellipse(
            -365, 227,
            25, 25,
            {.86f, .92f, .98f},
            1 - day
        );

        ellipse(
            -355, 233,
            23, 23,
            high,
            1 - day
        );
    }
}

// =========================================
// REALISTIC CLOUDS
// =========================================

void cloud(float x, float y, float s) {

    glPushMatrix();

    glTranslatef(x, y, 0);

    glScalef(s, s, 1);

    C sh = mix(
        {.17f, .22f, .34f},
        {.78f, .85f, .86f},
        day
    );

    C top = mix(
        {.32f, .38f, .49f},
        {1, .97f, .90f},
        day
    );

    if (rain) {

        top = mix(
            top,
            {.44f, .50f, .57f},
            .65f
        );
    }

    ellipse(
        0, -6,
        58, 15,
        sh, .75f
    );

    for (int i = 0; i < 6; i++) {

        float xx = -43 + i * 17;

        gradEllipse(
            xx,
            3 + 12 * sinf(i * PI / 5),
            22,
            14 + 8 * sinf(i * PI / 5),
            top,
            sh,
            .9f,
            .65f
        );
    }

    glPopMatrix();
}

// =========================================
// DISTANT FOREST LAYERS
// =========================================

void forestLayer(
    float base,
    float scale,
    C trunk,
    C foliage,
    int seed
) {

    for (int i = 0; i < 48; i++) {

        float x =
            -570 + i * 24
            + hash(i + seed) * 17;

        float h =
            (46 + hash(i + seed + 19) * 49)
            * scale;

        float r =
            (20 + hash(i + seed + 31) * 12)
            * scale;

        limb(
            x, base,
            x + 3, base + h * .7f,
            2.8f * scale,
            trunk
        );

        for (int j = 0; j < 4; j++) {

            float q =
                (j - 1.5f) * r * .56f;

            ellipse(
                x + q,
                base + h *
                (.67f + .19f * hash(seed + i * 7 + j)),
                r * .77f,
                r * .57f,
                foliage
            );
        }

        ellipse(
            x,
            base + h * .89f,
            r * .64f,
            r * .52f,
            foliage
        );
    }
}

// =========================================
// MANGROVE TREE WITH ROOTS
// =========================================

void mangrove(
    float x,
    float y,
    float s,
    int seed
) {

    glPushMatrix();

    glTranslatef(x, y, 0);

    glScalef(s, s, 1);

    float bend =
        5 * sinf(t * .65f + seed);

    C bark = lit({
        .27f, .22f, .13f
    });

    C barkL = lit({
        .47f, .35f, .19f
    });

    // Tree shadow

    ellipse(
        0, -2,
        38, 8,
        lit({.12f, .20f, .10f}),
        .32f
    );

    // Mangrove roots

    for (int j = -3; j <= 3; j++) {

        float r = j * 11;

        limb(
            0, 17,
            r, -4,
            2.3f, bark
        );

        limb(
            r, -4,
            r + 4, -8,
            1.0f, barkL
        );
    }

    // Trunk

    poly(bark, {
        {-8, 0},
        {8, 0},
        {5 + bend, 73},
        {-3 + bend, 76}
    });

    limb(
        -4, 2,
        -1 + bend, 67,
        1.8f, barkL
    );

    // Branches

    for (int j = -2; j <= 2; j++) {

        float xx = j * 21 + bend;

        limb(
            bend, 44,
            xx,
            78 + hash(seed + j) * 14,
            3.2f,
            bark
        );
    }

    C dark = lit({
        .055f, .23f, .15f
    });

    C green = lit({
        .12f, .39f, .20f
    });

    C light = lit({
        .33f, .56f, .22f
    });

    // Main canopy

    for (int j = 0; j < 10; j++) {

        float xx =
            (hash(seed * 31 + j) - .5f)
            * 108 + bend;

        float yy =
            72 + hash(seed * 17 + j) * 40;

        float r =
            19 + hash(seed + j * 9) * 12;

        gradEllipse(
            xx, yy,
            r, r * .63f,
            green, dark
        );
    }

    // Leaf highlights

    for (int j = 0; j < 13; j++) {

        float xx =
            (hash(seed * 11 + j) - .5f)
            * 91 + bend;

        float yy =
            88 + hash(seed * 7 + j) * 27;

        float r =
            7 + hash(seed * 4 + j) * 9;

        gradEllipse(
            xx, yy,
            r, r * .6f,
            light, green,
            .82f, .55f
        );
    }

    glPopMatrix();
}

// =========================================
// PALM TREE
// =========================================

void palm(
    float x,
    float y,
    float s,
    int seed
) {

    glPushMatrix();

    glTranslatef(x, y, 0);

    glScalef(s, s, 1);

    C bark = lit({
        .42f, .30f, .17f
    });

    // Curved trunk

    for (int i = 0; i < 12; i++) {

        limb(
            i * i * .085f,
            i * 10,

            (i + 1) * (i + 1) * .085f,
            (i + 1) * 10,

            4.4f - i * .17f,
            bark
        );
    }

    float bx = 12.24f;
    float by = 120;

    // Animated leaves

    for (int j = 0; j < 8; j++) {

        float a =
            j * PI / 4
            + .18f * sinf(t + seed);

        float dx = cosf(a);
        float dy = sinf(a);

        float len =
            42 + hash(seed + j) * 16;

        float ex = bx + dx * len;

        float ey =
            by + dy * len * .52f - 9;

        poly(
            lit({.12f, .38f, .16f}),
            {
                {bx, by},

                {
                    bx + dx * len * .5f - dy * 8,
                    by + dy * len * .28f + dx * 9
                },

                {ex, ey},

                {
                    bx + dx * len * .5f + dy * 7,
                    by + dy * len * .28f - dx * 5
                }
            }
        );

        line(
            bx, by, ex, ey, 1,
            lit({.39f, .55f, .19f})
        );
    }

    ellipse(
        bx, by - 5,
        7, 6,
        lit({.27f, .20f, .10f})
    );

    glPopMatrix();
}

// =========================================
// FOREST BANK AND GRASS
// =========================================

void bank() {

    C far = mix(
        {.09f, .18f, .22f},
        {.37f, .57f, .48f},
        day
    );

    C middle = mix(
        {.055f, .13f, .17f},
        {.18f, .40f, .29f},
        day
    );

    rect(
        -550, -135,
        1100, 170,
        far
    );

    forestLayer(
        20, 1.15f,
        far, far, 133
    );

    forestLayer(
        -20, .99f,
        middle, middle, 233
    );

    C soil = lit({
        .44f, .31f, .19f
    });

    C grass = lit({
        .23f, .37f, .16f
    });

    glBegin(GL_QUAD_STRIP);

    for (int i = 0; i <= 110; i++) {

        float x = -550 + i * 10;

        col(grass);

        glVertex2f(
            x,
            -35 + 5 * sinf(x * .02f)
        );

        col(soil);

        glVertex2f(x, shore(x));
    }

    glEnd();

    // Main mangrove forest

    for (int i = 0; i < 22; i++) {

        float x =
            -550 + i * 51
            + hash(i + 55) * 12;

        float y =
            -52 + hash(i + 94) * 18;

        mangrove(
            x, y,
            .76f + hash(i + 13) * .23f,
            40 + i
        );
    }

    // Palm trees

    palm(-470, -90, 1.02f, 4);
    palm(430, -92, 1.15f, 5);
    palm(495, -105, .83f, 6);

    // Grass details

    for (int i = 0; i < 240; i++) {

        float x =
            -550 + 1100 * hash(i + 311);

        float y =
            -125 + 48 * hash(i + 911);

        float h =
            3 + hash(i + 77) * 9;

        C c = lit({
            .29f + hash(i) * .11f,
            .38f,
            .16f
        });

        line(
            x, y,
            x - 3, y + h,
            1, c, .65f
        );

        line(
            x, y,
            x + 4, y + h * .8f,
            1, c, .65f
        );
    }

    // Muddy river edge

    for (int i = 0; i < 110; i++) {

        float x = -550 + i * 10;

        ellipse(
            x,
            shore(x) + 3,
            10, 3,
            lit({.29f, .23f, .14f})
        );
    }
}

// =========================================
// RIVER AND WATER REFLECTIONS
// =========================================

void river() {

    C near = lit({
        .10f, .38f, .43f
    });

    C far = lit({
        .35f, .65f, .64f
    });

    gradient(-325, -126, near, far);

    // Reflections of mangrove forest

    for (int i = 0; i < 58; i++) {

        float x = -550 + i * 19;

        float top = shore(x) - 2;

        float h =
            15 + 38 * hash(i + 763);

        for (int j = 0; j < 7; j++) {

            float y = top - j * h / 7;

            float w =
                (8 + hash(i + j * 5) * 13)
                * (1 - j * .06f);

            ellipse(
                x + 5 * sinf(t * .9f + j + i),
                y,
                w, 2.6f,
                lit({.08f, .28f, .24f}),
                .26f * (1 - j / 8.f)
            );
        }
    }

    // Sun and moon reflection

    float sx = mixf(-365, 365, day);

    for (int i = 0; i < 38; i++) {

        float y = -322 + i * 4.8f;

        float w =
            (11 + hash(i + 83) * 46)
            * (1 + (-y - 150) / 125);

        ellipse(
            sx + 13 * sinf(i * .6f + t),
            y,
            w, 1.4f,

            mix(
                {.65f, .80f, 1},
                {1, .80f, .40f},
                day
            ),

            .1f + .15f * hash(i)
        );
    }

    // Moving water waves

    for (int i = 0; i < 190; i++) {

        float x = wrap(

            -550 + 1100 * hash(i + 17)
            + t * (6 + hash(i) * 9),

            -585, 585
        );

        float y =
            -325 + 184 * hash(i + 872);

        float w =
            8 + 39 * hash(i + 98);

        line(
            x, y,
            x + w, y + 1,
            1,
            lit({.73f, .92f, .87f}),
            .10f + .18f * hash(i + 41)
        );
    }
}

// =========================================
// SPOTTED DEER WITH RUNNING ANIMATION
// =========================================

void deer(
    float x,
    float y,
    float s,
    float phase
) {

    glPushMatrix();

    glTranslatef(
        x,
        y + 1.8f * sinf(t * 12 + phase),
        0
    );

    glScalef(s, s, 1);

    C fur = lit({
        .70f, .43f, .23f
    });

    C dark = lit({
        .45f, .28f, .16f
    });

    C cream = lit({
        .96f, .83f, .58f
    });

    // Shadow

    ellipse(
        1, -24,
        36, 5,
        {.07f, .09f, .06f},
        .25f
    );

    // Animated legs

    for (int i = 0; i < 4; i++) {

        float xx =
            i < 2 ?
            -17 + i * 6 :
            15 + (i - 2) * 6;

        float a = sinf(
            t * 12 + phase
            + (i % 2) * PI
            + (i < 2 ? 0 : PI * .65f)
        );

        float kx = xx + a * 8;
        float ky = -10;

        float fx = kx - a * 12;

        limb(
            xx, 9,
            kx, ky,
            2.6f,
            i % 2 ? fur : dark
        );

        limb(
            kx, ky,
            fx,
            -24 + 4 * fmaxf(0, a),
            1.7f,
            dark
        );

        ellipse(
            fx,
            -24 + 4 * fmaxf(0, a),
            3, 1.7f,
            lit({.15f, .12f, .09f})
        );
    }

    // Body

    gradEllipse(
        0, 13,
        27, 13,
        fur, dark
    );

    ellipse(
        0, 6,
        19, 5,
        cream
    );

    // Neck and head

    limb(
        17, 18,
        30, 39,
        6.0f, fur
    );

    ellipse(
        34, 39,
        11, 6,
        fur
    );

    ellipse(
        41, 37,
        5, 3.5f,
        dark
    );

    // Ears

    poly(fur, {
        {27, 42},
        {21, 55},
        {33, 46}
    });

    poly(fur, {
        {34, 43},
        {39, 54},
        {40, 45}
    });

    // Eye

    ellipse(
        37, 41,
        1.5f, 1.7f,
        lit({.08f, .07f, .06f})
    );

    ellipse(
        37.4f, 41.5f,
        .5f, .5f,
        {1, 1, 1}
    );

    // Tail

    poly(cream, {
        {-24, 15},
        {-33, 23},
        {-30, 12}
    });

    // White spots

    for (int i = 0; i < 13; i++) {

        ellipse(
            -18 + hash(i + 93) * 34,
            12 + hash(i + 16) * 10,
            1.9f, 1.4f,
            cream
        );
    }

    // Antlers

    if (phase < .1f) {

        for (int k = -1; k <= 1; k += 2) {

            line(
                29, 45,
                27 + k * 5, 57,
                1.6f, dark
            );

            line(
                27 + k * 5, 57,
                27 + k * 9, 63,
                1.4f, dark
            );

            line(
                27 + k * 5, 55,
                29 + k * 2, 60,
                1.2f, dark
            );
        }
    }

    glPopMatrix();
}

// =========================================
// ROYAL BENGAL TIGER
// =========================================

void tiger(float x, float y, float s) {

    glPushMatrix();

    glTranslatef(
        x,
        y + 2 * sinf(t * 11),
        0
    );

    glScalef(s, s, 1);

    C orange = lit({
        .95f, .48f, .10f
    });

    C dark = lit({
        .13f, .12f, .10f
    });

    C cream = lit({
        .98f, .87f, .68f
    });

    // Shadow

    ellipse(
        0, -26,
        53, 6,
        {.05f, .08f, .04f},
        .30f
    );

    // Animated legs

    for (int i = 0; i < 4; i++) {

        float xx =
            i < 2 ?
            -32 + i * 9 :
            27 + (i - 2) * 8;

        float a = sinf(
            t * 11
            + (i % 2) * PI
            + (i < 2 ? 0 : 1.5f)
        );

        float kx = xx + a * 12;

        limb(
            xx, 9,
            kx, -8,
            5.0f, orange
        );

        limb(
            kx, -8,
            kx - a * 14,
            -25 + 5 * fmaxf(0, a),
            3.7f,
            orange
        );

        ellipse(
            kx - a * 14 + 2,
            -25 + 5 * fmaxf(0, a),
            6, 3.2f,
            cream
        );

        line(
            kx - 3, -7,
            kx + 3, -10,
            2.6f, dark
        );
    }

    // Tiger body

    gradEllipse(
        0, 14,
        43, 17,
        orange,
        lit({.69f, .29f, .07f})
    );

    ellipse(
        0, 5,
        32, 6,
        cream
    );

    // Tiger stripes

    for (int i = 0; i < 7; i++) {

        float xx = -32 + i * 10;

        poly(dark, {

            {xx - 4, 27},
            {xx + 3, 28},
            {xx + 1, 19},
            {xx + 5, 10},
            {xx - 3, 16}
        });
    }

    // Head

    ellipse(
        39, 22,
        17, 16,
        orange
    );

    // Muzzle

    ellipse(
        49, 15,
        11, 7,
        cream
    );

    // Ears

    ellipse(
        36, 34,
        6, 6,
        dark
    );

    ellipse(
        36, 34,
        3.7f, 3.7f,
        cream
    );

    ellipse(
        49, 34,
        5, 5,
        dark
    );

    ellipse(
        49, 34,
        3, 3,
        orange
    );

    // Eye

    ellipse(
        48, 25,
        3, 2.1f,
        cream
    );

    ellipse(
        49, 25,
        1.3f, 1.8f,
        dark
    );

    // Nose

    ellipse(
        57, 18,
        3, 2.5f,
        dark
    );

    // Face details

    line(
        54, 14,
        47, 12,
        1.2f, dark
    );

    line(
        31, 32,
        39, 24,
        2.8f, dark
    );

    line(
        30, 24,
        36, 19,
        2.4f, dark
    );

    // Whiskers

    for (int j = 0; j < 3; j++) {

        line(
            52,
            15 + j * 2,

            64,
            12 + j * 4,

            1, cream
        );
    }

    // Moving tail

    float px = -38;
    float py = 19;

    for (int i = 1; i <= 10; i++) {

        float xx = -38 - i * 4.2f;

        float yy =
            19 + 12 * sinf(i * .4f + t * 2);

        limb(
            px, py,
            xx, yy,
            3.5f - i * .16f,
            i % 3 == 0 ? dark : orange
        );

        px = xx;
        py = yy;
    }

    glPopMatrix();
}

// =========================================
// ANIMATED RIVER FISH
// =========================================

void fish(
    float x,
    float y,
    float s,
    int dir,
    int seed
) {

    glPushMatrix();

    glTranslatef(x, y, 0);

    glScalef(s * dir, s, 1);

    C c = lit({
        .81f, .62f, .24f
    });

    // Body

    ellipse(
        0, 0,
        7, 3.4f,
        c, .82f
    );

    // Moving tail

    poly(c, {

        {-5, 0},

        {
            -12,
            4 + sinf(t * 7 + seed)
        },

        {
            -12,
            -4 + sinf(t * 7 + seed)
        }

    }, .8f);

    // Eye

    ellipse(
        4, 1,
        .85f, .85f,
        lit({.1f, .17f, .16f})
    );

    glPopMatrix();
}

// =========================================
// SWIMMING SNAKE
// =========================================

void snake(float x, float y) {

    C c = lit({
        .31f, .48f, .19f
    });

    float px = x;
    float py = y;

    // Animated body segments

    for (int i = 1; i <= 38; i++) {

        float xx = x + i * 2.7f;

        float yy =
            y + 4.5f *
            sinf(i * .26f + t * 4);

        limb(
            px, py,
            xx, yy,
            1.1f + i * .065f,
            c
        );

        px = xx;
        py = yy;
    }

    // Snake head

    ellipse(
        px + 3, py,
        6, 4.2f,
        c
    );

    // Eye

    ellipse(
        px + 5,
        py + 1.8f,
        1, 1,
        lit({.12f, .12f, .06f})
    );

    // Tongue

    line(
        px + 8, py,
        px + 13, py,
        1,
        lit({.65f, .18f, .15f})
    );
}

// =========================================
// TRADITIONAL BANGLADESHI BOATS
// =========================================

void boat(
    float x,
    float y,
    float s,
    int id
) {

    glPushMatrix();

    glTranslatef(
        x,
        y + 1.3f * sinf(t * 2 + id),
        0
    );

    glScalef(s, s, 1);

    C wood = lit({
        .30f, .16f, .09f
    });

    C trim = lit({
        .70f, .39f, .17f
    });

    // Boat reflection

    for (int i = 0; i < 7; i++) {

        ellipse(
            0,
            -13 - i * 2,
            35 - i * 3,
            1.3f,
            wood,
            .22f
        );
    }

    // Water wake

    for (int i = 0; i < 3; i++) {

        line(
            -60 - i * 11,
            -5 - i * 3,

            -36 - i * 8,
            -5 - i * 3,

            1,
            lit({.73f, .91f, .87f}),
            .45f
        );
    }

    // Wooden hull

    poly(wood, {
        {-48, 8},
        {43, 8},
        {30, -7},
        {-30, -7}
    });

    poly(trim, {
        {-46, 8},
        {42, 8},
        {38, 4},
        {-43, 4}
    });

    line(
        -31, -3,
        30, -3,
        1.5f,
        trim
    );

    // Two different boat types

    if (id % 2 == 0) {

        // Covered passenger boat

        poly(
            lit({.71f, .56f, .28f}),
            {
                {-23, 9},
                {18, 9},
                {18, 23},
                {-23, 23}
            }
        );

        ellipse(
            -2, 23,
            23, 8,
            lit({.53f, .38f, .19f})
        );

        for (int i = 0; i < 7; i++) {

            line(
                -20 + i * 6, 25,
                -20 + i * 6, 11,
                1,
                lit({.40f, .29f, .14f})
            );
        }

        rect(
            -12, 10,
            9, 12,
            wood
        );

    } else {

        // Sailing boat

        line(
            0, 8,
            0, 51,
            2.2f,
            wood
        );

        poly(
            lit({.95f, .85f, .60f}),
            {
                {2, 49},
                {2, 13},
                {31, 13},
                {19, 37}
            }
        );

        poly(
            lit({.73f, .67f, .45f}),
            {
                {2, 49},
                {2, 13},
                {13, 13}
            }
        );
    }

    // Boatman head

    ellipse(
        30, 17,
        3.3f, 3.8f,
        lit({.72f, .47f, .29f})
    );

    // Boatman body

    limb(
        30, 14,
        28, 6,
        3.6f,
        lit({.23f, .39f, .44f})
    );

    // Paddle

    line(
        27, 12,
        39, -7,
        1.6f,
        trim
    );

    // Night lantern

    if (day < .5f) {

        gradEllipse(
            -24, 15,
            13, 13,
            {1, .75f, .28f},
            {1, .65f, .2f},
            .65f,
            0
        );
    }

    glPopMatrix();
}

// =========================================
// FLYING BIRDS WITH WING ANIMATION
// =========================================

void birds() {

    for (int i = 0; i < 9; i++) {

        int rank = i - 4;

        float x =
            wrap(
                570 - t * 38,
                -710, 710
            )
            - fabsf(float(rank)) * 22;

        float y =
            185
            - fabsf(float(rank)) * 12
            + 4 * sinf(t * 2 + i);

        float flap =
            5 + 6 * sinf(t * 8 + i * .6f);

        C c = mix(
            {.55f, .64f, .69f},
            {.12f, .22f, .25f},
            day
        );

        // Left wing

        line(
            x - 9, y + flap,
            x, y,
            1.6f, c
        );

        // Right wing

        line(
            x, y,
            x + 9, y + flap,
            1.6f, c
        );
    }
}

// =========================================
// RAIN AND FIREFLY EFFECTS
// =========================================

void weather() {

    if (rain) {

        // Rainy atmosphere

        rect(
            -550, -325,
            1100, 650,
            {.17f, .25f, .36f},
            .17f
        );

        // Animated raindrops

        for (int i = 0; i < 360; i++) {

            float x = wrap(
                -550 + 1100 * hash(i + 114)
                - t * 78,
                -570, 570
            );

            float y = wrap(
                -325 + 650 * hash(i + 411)
                - t * (220 + hash(i + 7) * 180),
                -340, 340
            );

            line(
                x, y,
                x - 5, y - 16,
                1,

                {.75f, .86f, .96f},

                .23f + .24f * hash(i)
            );
        }

        // Rainwater circular ripples

        for (int i = 0; i < 23; i++) {

            float x =
                -540 + 1080 * hash(i + 400);

            float y =
                -300 + 120 * hash(i + 224);

            float a =
                fmodf(t * 1.4f + hash(i), 1);

            col(
                {.75f, .90f, .91f},
                .30f * (1 - a)
            );

            glBegin(GL_LINE_LOOP);

            for (int j = 0; j < 30; j++) {

                float q = 2 * PI * j / 30;

                glVertex2f(
                    x + 12 * a * cosf(q),
                    y + 3 * a * sinf(q)
                );
            }

            glEnd();
        }
    }

    // Glowing fireflies

    if (day < .8f) {

        for (int i = 0; i < 40; i++) {

            float x =
                -525 + 1050 * hash(i + 500)
                + 5 * sinf(t + i);

            float y =
                -105 + 85 * hash(i + 911)
                + 7 * sinf(t * .8f + i);

            float a =
                (1 - day) *
                (
                    .45f + .55f *
                    (.5f + .5f * sinf(t * 2 + i))
                );

            // Firefly glow

            gradEllipse(
                x, y,
                7, 7,
                {.98f, 1, .45f},
                {.9f, 1, .35f},
                a * .50f,
                0
            );

            // Firefly core

            ellipse(
                x, y,
                1.4f, 1.4f,
                {1, 1, .60f},
                a
            );
        }
    }
}

// =========================================
// PROFESSIONAL HEADS UP DISPLAY
// =========================================

void hud() {

    if (!showHUD)
        return;

    // Title background

    rect(
        -535, 258,
        295, 51,

        {.035f, .105f, .13f},

        .82f
    );

    // Golden accent line

    rect(
        -535, 258,
        4, 51,
        {.95f, .78f, .40f}
    );

    // Title

    col({
        .96f, .94f, .82f
    });

    text(
        -520, 286,
        "SUNDARBAN",
        GLUT_BITMAP_TIMES_ROMAN_24
    );

    col({
        .68f, .84f, .79f
    });

    text(
        -520, 268,
        "MANGROVE FOREST / BANGLADESH"
    );

    // Bottom control panel

    rect(
        -535, -314,
        1070, 25,

        {.035f, .10f, .13f},

        .83f
    );

    col({
        .86f, .94f, .91f
    });

    text(
        -522, -305,

        "D Day   N Night   R Rain   "
        "A Auto cycle   P Pause   "
        "H Hide HUD   Esc Exit"
    );

    // Current environmental status

    char b[80];

    std::snprintf(
        b, sizeof b,

        "%s | %s%s",

        day > .5f ? "DAY" : "NIGHT",

        rain ? "RAIN" : "CLEAR",

        paused ? " | PAUSED" : ""
    );

    col({
        .98f, .80f, .45f
    });

    text(320, -305, b);
}

// =========================================
// MAIN DISPLAY FUNCTION
// =========================================

void display() {

    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);

    glLoadIdentity();

    // Background

    sky();

    // Moving clouds

    cloud(
        wrap(40 - t * 12, -680, 650),
        253, 1.1f
    );

    cloud(
        wrap(430 - t * 8, -680, 650),
        283, .86f
    );

    cloud(
        wrap(-280 - t * 10, -680, 650),
        210, .7f
    );

    // Flying birds

    birds();

    // River and reflection

    river();

    // Mangrove forest

    bank();

    // Swimming fish

    for (int i = 0; i < 10; i++) {

        int dir = i % 2 ? 1 : -1;

        fish(

            wrap(
                -550 + 1100 * hash(i + 85)
                + dir * t *
                (14 + hash(i + 2) * 9),

                -570, 570
            ),

            -278 + 47 * hash(i + 38)
            + 3 * sinf(t * 1.6f + i),

            .8f + hash(i + 64) * .7f,

            dir,

            i
        );
    }

    // Swimming snake

    snake(snakeX, -279);

    // Four moving boats

    for (int i = 0; i < 4; i++) {

        boat(

            wrap(
                540 - i * 230
                - t * (22 + i * 4),

                -650, 650
            ),

            -196 - i * 29,

            .72f + i * .14f,

            i
        );
    }

    // Tiger chasing deer

    tiger(
        deerX - 160,
        -111,
        1.0f
    );

    // First deer

    deer(
        deerX,
        -110,
        .99f,
        0
    );

    // Second deer

    deer(
        deerX + 64,
        -105,
        .87f,
        1.2f
    );

    // Third deer

    deer(
        deerX + 124,
        -114,
        1.04f,
        2.7f
    );

    // Rain and fireflies

    weather();

    // User interface

    hud();

    // Smooth rendering

    glutSwapBuffers();
}

// =========================================
// ANIMATION AND UPDATE SYSTEM
// =========================================

void update(int) {

    int now =
        glutGet(GLUT_ELAPSED_TIME);

    float dt = std::min(
        .05f,
        std::max(
            0.f,
            (now - lastTime) * .001f
        )
    );

    lastTime = now;

    if (!paused) {

        t += dt;

        // Automatic day-night cycle

        if (autoDay) {

            day =
                .5f + .5f * cosf(t * .085f);

        } else {

            // Smooth lighting transition

            float target =
                night ? 0.f : 1.f;

            day +=
                (target - day)
                * std::min(1.f, dt * 2.4f);
        }

        // Tiger and deer running

        deerX = wrap(
            deerX + dt * 146,
            -740, 760
        );

        // Snake movement

        snakeX = wrap(
            snakeX + dt * 58,
            -680, 570
        );
    }

    glutPostRedisplay();

    glutTimerFunc(16, update, 0);
}

// =========================================
// KEYBOARD CONTROLS
// =========================================

void handleKeypress(
    unsigned char k,
    int,
    int
) {

    // Convert uppercase to lowercase

    if (k >= 'A' && k <= 'Z') {

        k += 32;
    }

    switch (k) {

        // Day mode

        case 'd':

            night = false;

            autoDay = false;

            break;

        // Night mode

        case 'n':

            night = true;

            autoDay = false;

            break;

        // Toggle rain

        case 'r':

            rain = !rain;

            break;

        // Automatic day-night cycle

        case 'a':

            autoDay = !autoDay;

            night = day < .5f;

            break;

        // Pause animation

        case 'p':

            paused = !paused;

            break;

        // Hide or show title and controls

        case 'h':

            showHUD = !showHUD;

            break;

        // Exit

        case 27:

            std::exit(0);
    }

    glutPostRedisplay();
}

// =========================================
// WINDOW RESIZE
// =========================================

void reshape(int w, int h) {

    if (w < 1)
        w = 1;

    if (h < 1)
        h = 1;

    // Preserve scene proportions

    float scale = std::min(
        w / W,
        h / H
    );

    int vw = int(W * scale);

    int vh = int(H * scale);

    glViewport(

        (w - vw) / 2,

        (h - vh) / 2,

        vw,

        vh
    );

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    glOrtho(
        -550, 550,
        -325, 325,
        -1, 1
    );

    glMatrixMode(GL_MODELVIEW);
}

// =========================================
// MAIN FUNCTION
// =========================================

int main(int argc, char** argv) {

    glutInit(&argc, argv);

    // Double buffering for smooth animation

    glutInitDisplayMode(
        GLUT_DOUBLE | GLUT_RGB
    );

    // Window size

    glutInitWindowSize(
        1100, 650
    );

    glutCreateWindow(
        "Sundarban Enhanced | Computer Graphics"
    );

    // Background color

    glClearColor(
        .025f,
        .05f,
        .07f,
        1
    );

    // Transparency and reflection effects

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    // Smooth lines

    glEnable(GL_LINE_SMOOTH);

    glHint(
        GL_LINE_SMOOTH_HINT,
        GL_NICEST
    );

    // Register display function

    glutDisplayFunc(display);

    // Register reshape function

    glutReshapeFunc(reshape);

    // Register keyboard controls

    glutKeyboardFunc(handleKeypress);

    // Start animation timer

    lastTime =
        glutGet(GLUT_ELAPSED_TIME);

    glutTimerFunc(
        16,
        update,
        0
    );

    // Main application loop

    glutMainLoop();

    return 0;
}
