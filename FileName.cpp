#include <stdlib.h>      // must come before glut.h (for exit)
#include <math.h>
#include <GL/glut.h>

// ---------------- Coordinate system ----------------
// Origin = center of the floor cube
// X+ = right,  Y+ = up,  Z+ = into the screen (back)

const float FLOOR_W = 40.0f;                 // size along X
const float FLOOR_H = 1.0f;                  // thickness (Y)
const float FLOOR_D = 30.0f;                 // size along Z
const float FLOOR_TOP = FLOOR_H / 2.0f;      // objects stand at this Y

// Building sizes (1 unit = 0.5 m)
const float WALL_H = 8.0f;                   // wall height
const float WALL_T = 0.5f;                   // wall thickness

float signX = -38, signZ = -23;   // change these to move the sign
float signY = FLOOR_TOP + 6;      // height of the board's bottom edge

// Every wall has at most ONE opening (window or door)
struct Wall {
    bool  alongX;          // true: runs along X,  false: runs along Z
    float pos;             // its Z (if alongX) or its X (if not)
    float from, to;        // where the wall starts and ends
    float o1, o2;          // where the opening starts and ends (equal = solid)
    float sill, top;       // bottom and top of the opening, above the floor
    bool  glass;           // true: window, false: open doorway
};
const Wall walls[] = {
    // ----- gym (X: -30..30, Z: -20..20) -----
    { true,   19.75f, -30.0f,  30.0f,  -26.0f,  26.0f, 1.5f, 6.5f, true  },  // +Z: window outside
    { false, -29.75f, -19.5f,  19.5f,  -16.0f,  16.0f, 1.5f, 6.5f, true  },  // -X: window outside
    { true,  -19.75f, -30.0f,  30.0f,  0.0f,  26.0f, 2.0f, 6.5f, true  },  // -Z: view to corridor
    { false,  29.75f, -19.5f,  19.5f,  -13.0f,  -9.0f, 0.0f, 6.0f, false },  // +X: gym door, no glass
    // ----- corridor (X: -30..30, Z: -26..-20) -----
    { true,  -25.75f, -30.0f,  50.0f,    0.0f,   0.0f, 0.0f, 0.0f, false },  // right side wall
    { false, -29.75f, -25.5f, -20.0f,  -25.0f, -21.0f, 0.0f, 6.0f, false },  // building entrance
    // ----- reception hall (X: 30..50, Z: -26..-6) -----
    { false,  49.75f, -25.5f,  -6.0f,    0.0f,   0.0f, 0.0f, 0.0f, false },  // far end
    { true,   -6.25f,  30.0f,  49.5f,    0.0f,   0.0f, 0.0f, 0.0f, false }   // side
};
const int WALL_COUNT = sizeof(walls) / sizeof(walls[0]);

bool showCeiling = false;    // press C (starts hidden so you can see inside)

// Scene transformation (used now)
float rotY = 0.0f;       // turn left / right
float rotX = 40.0f;      // tilt, so the inside is visible from above
float dist = 90.0f;      // distance from the viewer (in / out)

// Camera (kept for later, press V to try it)
bool  useCamera = true;   // start walking (press V for the view from above)
float Ex = 0.0f, Ey = 4.0f, Ez = 0.0f;   // starts outside the entrance
float th = 0.0f;                             // direction angle (0 = +X)

// Animation (for the moving objects later)
float spinAngle = 0.0f;
float spinSpeed = 1.5f;
double beltPos = 0;
double crankAngle = 0;
double liftAngle = 0;

// punching bag (Omar)
double bagAngle = 0;      // how far it leans, in degrees
double bagStep = 0.4;     // how much it moves each time
bool  isSpinning = true;
const int TIMER_MS = 16;                     // ~60 FPS

bool showAxes = true;
GLUquadricObj* quad = NULL;                  // shared by all objects

void drawRack(float postH, float barH);

// A box with darker edges: color, center, size
void bikeBox(int r, int g, int b, float x, float y, float z,
    float sx, float sy, float sz)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3ub(r, g, b);
    glutSolidCube(1);
    glColor3ub(r / 2, g / 2, b / 2);
    glutWireCube(1);
    glPopMatrix();
}

// A bar from point (y1,z1) to point (y2,z2), at side position x
void bikeBar(int r, int g, int b, float x, float y1, float z1,
    float y2, float z2, float thick)
{
    float dy = y2 - y1, dz = z2 - z1;
    glPushMatrix();
    glTranslatef(x, (y1 + y2) / 2, (z1 + z2) / 2);
    glRotatef(atan2f(dz, dy) * 180.0f / 3.14159f, 1, 0, 0);
    bikeBox(r, g, b, 0, 0, 0, thick, sqrtf(dy * dy + dz * dz), thick);
    glPopMatrix();
}

// =============== training dumbbells (10, 12, 14 ... 40) ===============

// head size grows with the weight
float headRadius(int weight)
{
    return 0.28f + 0.32f * (weight - 10) / 30.0f;
}

// one hexagonal head, drawn from z = 0 to z = len
void hexHead(float r, float len)
{
    glColor3ub(30, 30, 34);
    gluQuadricNormals(quad, GLU_FLAT);
    gluCylinder(quad, r, r, len, 6, 1);
    gluQuadricOrientation(quad, GLU_INSIDE);    // back cap faces -z
    gluDisk(quad, 0, r, 6, 1);
    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glPushMatrix();
    glTranslatef(0, 0, len);                    // front cap faces +z
    gluDisk(quad, 0, r, 6, 1);
    glPopMatrix();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // grey edges so the shape is visible on the black rubber
    glDisable(GL_LIGHTING);
    glColor3ub(95, 95, 105);
    for (int end = 0; end < 2; end++) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 6; i++) {
            float a = i * 3.14159f / 3.0f;
            glVertex3f(r * sinf(a), r * cosf(a), end ? len + 0.003f : -0.003f);
        }
        glEnd();
    }
    glEnable(GL_LIGHTING);
}

// dumbbell centred at (0,0,0), handle along z
void trainingDumbbell(int weight)
{
    float r = headRadius(weight);
    float len = 0.16f + 0.22f * (weight - 10) / 30.0f;   // head thickness
    float grip = 0.35f;                                  // half handle

    // chrome handle
    glColor3ub(190, 190, 200);
    glPushMatrix();
    glTranslatef(0, 0, -grip);
    gluCylinder(quad, 0.07f, 0.07f, 2 * grip, 16, 1);
    glPopMatrix();

    // two heads, turned 30 degrees so a flat side sits on the rail
    glPushMatrix();
    glTranslatef(0, 0, grip);
    glRotatef(30, 0, 0, 1);
    hexHead(r, len);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, 0, -grip - len);
    glRotatef(30, 0, 0, 1);
    hexHead(r, len);
    glPopMatrix();

    // weight number on the front face
    // (x is flipped because the whole scene is mirrored in applyView)
    /*float s = r * 0.0062f;
    glDisable(GL_LIGHTING);
    glColor3ub(235, 235, 235);
    glLineWidth(2.0f);
    glPushMatrix();
    glTranslatef(104.76f * s, -50.0f * s, grip + len + 0.012f);
    glScalef(-s, s, s);
    glutStrokeCharacter(GLUT_STROKE_MONO_ROMAN, '0' + weight / 10);
    glutStrokeCharacter(GLUT_STROKE_MONO_ROMAN, '0' + weight % 10);
    glPopMatrix();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);*/
}

// the whole rack: about 30 long, a pair of every weight
void trainingRack()
{
    const float topRail = 2.0f, lowRail = 0.6f;   // height of the rail surface
    const float railH = 0.14f, railZ = 0.43f;
    const float slot = 1.8f;                      // space for one dumbbell
    const float postX[5] = { -14.55f, -7.2f, 0.0f, 7.2f, 14.55f };

    // legs and feet
    for (int i = 0; i < 5; i++) {
        bikeBox(60, 60, 66, postX[i], 0.06f, 0.0f, 0.30f, 0.12f, 1.5f);
        for (int side = -1; side <= 1; side += 2)
            bikeBox(70, 70, 80, postX[i], (topRail - railH) / 2, side * railZ,
                0.18f, topRail - railH, 0.14f);
    }

    // two rails per tier (the heads rest on them)
    for (int side = -1; side <= 1; side += 2) {
        bikeBox(110, 110, 120, 0, topRail - railH / 2, side * railZ, 29.3f, railH, 0.14f);
        bikeBox(110, 110, 120, 0, lowRail - railH / 2, side * railZ, 29.3f, railH, 0.14f);
    }

    // top tier 10..24, bottom tier 26..40 (heavy ones low)
    for (int k = 0; k < 16; k++) {
        int weight = 10 + 2 * k;
        float rail = (k < 8) ? topRail : lowRail;

        for (int j = 0; j < 2; j++) {
            int place = (k % 8) * 2 + j;     // 0..15, left to right from inside
            glPushMatrix();
            glTranslatef((7.5f - place) * slot, rail + 0.866f * headRadius(weight), 0.0f);
            trainingDumbbell(weight);
            glPopMatrix();
        }
    }
}

void InitGL(void)
{
    glClearColor(0.05f, 0.10f, 0.22f, 1.0f); // navy
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);

    GLfloat ambient[] = { 0.35f, 0.35f, 0.35f, 1.0f };
    GLfloat diffuse[] = { 0.85f, 0.85f, 0.85f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);

    // Soft second light from above, for the outside faces
    GLfloat sunDiffuse[] = { 0.35f, 0.35f, 0.35f, 1.0f };
    glLightfv(GL_LIGHT1, GL_DIFFUSE, sunDiffuse);
    glEnable(GL_LIGHT1);

    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    // ----- list 8: chair -----
    glNewList(8, GL_COMPILE);
    glPushMatrix();
    // seat
    glColor3ub(60, 90, 160);
    glPushMatrix();
    glTranslated(0.0f, 0.85f, 0.0f);
    glScaled(1.0f, 0.15f, 1.0f);
    glutSolidCube(1);
    glColor3ub(30, 45, 80);
    glutWireCube(1);
    glPopMatrix();
    // back
    glColor3ub(60, 90, 160);
    glPushMatrix();
    glTranslated(0.0f, 1.45f, 0.44f);
    glScaled(1.0f, 1.05f, 0.12f);
    glutSolidCube(1);
    glColor3ub(30, 45, 80);
    glutWireCube(1);
    glPopMatrix();
    // four legs
    glColor3ub(50, 50, 55);
    glPushMatrix();
    glTranslated(-0.4f, 0.0f, -0.4f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.8f, 20, 4);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glTranslated(0, 0, 0.8f);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glPopMatrix();
    glColor3ub(50, 50, 55);
    glPushMatrix();
    glTranslated(0.4f, 0.0f, -0.4f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.8f, 20, 4);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glTranslated(0, 0, 0.8f);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glPopMatrix();
    glColor3ub(50, 50, 55);
    glPushMatrix();
    glTranslated(-0.4f, 0.0f, 0.4f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.8f, 20, 4);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glTranslated(0, 0, 0.8f);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glPopMatrix();
    glColor3ub(50, 50, 55);
    glPushMatrix();
    glTranslated(0.4f, 0.0f, 0.4f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 0.8f, 20, 4);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glTranslated(0, 0, 0.8f);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 9: sofa -----
    glNewList(9, GL_COMPILE);
    glPushMatrix();
    // base
    glColor3ub(150, 50, 50);
    glPushMatrix();
    glTranslated(0.0f, 0.35f, 0.0f);
    glScaled(4.4f, 0.7f, 1.7f);
    glutSolidCube(1);
    glColor3ub(75, 25, 25);
    glutWireCube(1);
    glPopMatrix();
    // cushions
    glColor3ub(180, 70, 70);
    glPushMatrix();
    glTranslated(-1.1f, 0.82f, -0.15f);
    glScaled(2.1f, 0.25f, 1.35f);
    glutSolidCube(1);
    glColor3ub(90, 35, 35);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(180, 70, 70);
    glPushMatrix();
    glTranslated(1.1f, 0.82f, -0.15f);
    glScaled(2.1f, 0.25f, 1.35f);
    glutSolidCube(1);
    glColor3ub(90, 35, 35);
    glutWireCube(1);
    glPopMatrix();
    // back
    glColor3ub(160, 55, 55);
    glPushMatrix();
    glTranslated(0.0f, 1.3f, 0.7f);
    glScaled(4.4f, 1.2f, 0.4f);
    glutSolidCube(1);
    glColor3ub(80, 27, 27);
    glutWireCube(1);
    glPopMatrix();
    // arms
    glColor3ub(140, 45, 45);
    glPushMatrix();
    glTranslated(-2.4f, 0.7f, 0.0f);
    glScaled(0.4f, 1.4f, 1.8f);
    glutSolidCube(1);
    glColor3ub(70, 22, 22);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(140, 45, 45);
    glPushMatrix();
    glTranslated(2.4f, 0.7f, 0.0f);
    glScaled(0.4f, 1.4f, 1.8f);
    glutSolidCube(1);
    glColor3ub(70, 22, 22);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 10: coffee table -----
    glNewList(10, GL_COMPILE);
    glPushMatrix();
    // top
    glColor3ub(130, 85, 45);
    glPushMatrix();
    glTranslated(0.0f, 0.85f, 0.0f);
    glScaled(2.2f, 0.12f, 1.2f);
    glutSolidCube(1);
    glColor3ub(65, 42, 22);
    glutWireCube(1);
    glPopMatrix();
    // legs
    glColor3ub(80, 50, 30);
    glPushMatrix();
    glTranslated(-0.95f, 0.4f, -0.45f);
    glScaled(0.14f, 0.8f, 0.14f);
    glutSolidCube(1);
    glColor3ub(40, 25, 15);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(80, 50, 30);
    glPushMatrix();
    glTranslated(0.95f, 0.4f, -0.45f);
    glScaled(0.14f, 0.8f, 0.14f);
    glutSolidCube(1);
    glColor3ub(40, 25, 15);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(80, 50, 30);
    glPushMatrix();
    glTranslated(-0.95f, 0.4f, 0.45f);
    glScaled(0.14f, 0.8f, 0.14f);
    glutSolidCube(1);
    glColor3ub(40, 25, 15);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(80, 50, 30);
    glPushMatrix();
    glTranslated(0.95f, 0.4f, 0.45f);
    glScaled(0.14f, 0.8f, 0.14f);
    glutSolidCube(1);
    glColor3ub(40, 25, 15);
    glutWireCube(1);
    glPopMatrix();
    // magazine
    glColor3ub(230, 230, 240);
    glPushMatrix();
    glTranslated(0.5f, 0.94f, 0.0f);
    glScaled(0.65f, 0.05f, 0.5f);
    glutSolidCube(1);
    glColor3ub(115, 115, 120);
    glutWireCube(1);
    glPopMatrix();

    glPushMatrix();
    glTranslated(-0.5f, 1.1f, 0.0f);
    glColor3ub(200, 200, 205);
    glutSolidTeapot(0.25);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 11: counter and computer -----
    glNewList(11, GL_COMPILE);
    glPushMatrix();
    // body
    glColor3ub(120, 75, 40);
    glPushMatrix();
    glTranslated(0.0f, 1.05f, 0.0f);
    glScaled(6.0f, 2.1f, 1.2f);
    glutSolidCube(1);
    glColor3ub(60, 37, 20);
    glutWireCube(1);
    glPopMatrix();
    // top
    glColor3ub(220, 220, 215);
    glPushMatrix();
    glTranslated(0.0f, 2.18f, 0.0f);
    glScaled(6.4f, 0.16f, 1.6f);
    glutSolidCube(1);
    glColor3ub(110, 110, 107);
    glutWireCube(1);
    glPopMatrix();

    // computer
    // stand base
    glColor3ub(40, 40, 45);
    glPushMatrix();
    glTranslated(0.0f, 2.3f, 0.0f);
    glScaled(0.6f, 0.08f, 0.45f);
    glutSolidCube(1);
    glColor3ub(20, 20, 22);
    glutWireCube(1);
    glPopMatrix();
    // neck
    glColor3ub(40, 40, 45);
    glPushMatrix();
    glTranslated(0.0f, 2.48f, -0.05f);
    glScaled(0.12f, 0.35f, 0.08f);
    glutSolidCube(1);
    glColor3ub(20, 20, 22);
    glutWireCube(1);
    glPopMatrix();
    // monitor
    glColor3ub(30, 30, 35);
    glPushMatrix();
    glTranslated(0.0f, 2.95f, 0.0f);
    glScaled(1.3f, 0.8f, 0.1f);
    glutSolidCube(1);
    glColor3ub(15, 15, 17);
    glutWireCube(1);
    glPopMatrix();
    // screen
    glColor3ub(90, 170, 230);
    glPushMatrix();
    glTranslated(0.0f, 2.95f, 0.06f);
    glScaled(1.18f, 0.68f, 0.02f);
    glutSolidCube(1);
    glColor3ub(45, 85, 115);
    glutWireCube(1);
    glPopMatrix();
    // keyboard
    glColor3ub(60, 60, 65);
    glPushMatrix();
    glTranslated(0.0f, 2.3f, 0.5f);
    glScaled(1.0f, 0.06f, 0.35f);
    glutSolidCube(1);
    glColor3ub(30, 30, 32);
    glutWireCube(1);
    glPopMatrix();
    // mouse
    glColor3ub(60, 60, 65);
    glPushMatrix();
    glTranslated(0.75f, 2.31f, 0.5f);
    glScaled(0.16f, 0.09f, 0.24f);
    glutSolidCube(1);
    glColor3ub(30, 30, 32);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 12: water cooler -----
    glNewList(12, GL_COMPILE);
    glPushMatrix();
    // body
    glColor3ub(230, 230, 235);
    glPushMatrix();
    glTranslated(0.0f, 1.0f, 0.0f);
    glScaled(0.7f, 2.0f, 0.7f);
    glutSolidCube(1);
    glColor3ub(115, 115, 117);
    glutWireCube(1);
    glPopMatrix();
    // water bottle
    glColor3ub(100, 170, 230);
    glPushMatrix();
    glTranslated(0.0f, 2.0f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.3f, 0.3f, 0.75f, 20, 4);
    gluDisk(quad, 0, 0.3f, 20, 1);
    glTranslated(0, 0, 0.75f);
    gluDisk(quad, 0, 0.3f, 20, 1);
    glPopMatrix();
    glColor3ub(120, 190, 240);
    glPushMatrix();
    glTranslated(0.0f, 2.75f, 0.0f);
    glutSolidSphere(0.3f, 20, 20);
    glPopMatrix();
    // cold tap
    glColor3ub(40, 90, 220);
    glPushMatrix();
    glTranslated(-0.15f, 1.5f, -0.39f);
    glScaled(0.12f, 0.14f, 0.1f);
    glutSolidCube(1);
    glColor3ub(20, 45, 110);
    glutWireCube(1);
    glPopMatrix();
    // hot tap
    glColor3ub(220, 50, 50);
    glPushMatrix();
    glTranslated(0.15f, 1.5f, -0.39f);
    glScaled(0.12f, 0.14f, 0.1f);
    glutSolidCube(1);
    glColor3ub(110, 25, 25);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 13: plant -----
    glNewList(13, GL_COMPILE);
    glPushMatrix();
    // pot
    glColor3ub(170, 90, 60);
    glPushMatrix();
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.45f, 0.45f, 1.0f, 20, 4);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glTranslated(0, 0, 1.0f);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glPopMatrix();
    glColor3ub(50, 130, 50);
    glPushMatrix();
    glTranslated(0.0f, 1.5f, 0.0f);
    glutSolidSphere(0.65f, 20, 20);
    glPopMatrix();
    glColor3ub(70, 150, 60);
    glPushMatrix();
    glTranslated(0.0f, 2.25f, 0.0f);
    glutSolidSphere(0.45f, 20, 20);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 14: treadmill -----
    glNewList(14, GL_COMPILE);
    glPushMatrix();
    // deck
    glColor3ub(70, 70, 75);
    glPushMatrix();
    glTranslated(0.0f, 0.25f, 0.0f);
    glScaled(1.8f, 0.4f, 3.6f);
    glutSolidCube(1);
    glColor3ub(35, 35, 37);
    glutWireCube(1);
    glPopMatrix();
    // belt
    glColor3ub(25, 25, 25);
    glPushMatrix();
    glTranslated(0.0f, 0.47f, 0.0f);
    glScaled(1.3f, 0.06f, 3.2f);
    glutSolidCube(1);
    glColor3ub(12, 12, 12);
    glutWireCube(1);
    glPopMatrix();
    // side rails
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(-0.8f, 0.52f, 0.0f);
    glScaled(0.18f, 0.15f, 3.6f);
    glutSolidCube(1);
    glColor3ub(75, 75, 80);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(0.8f, 0.52f, 0.0f);
    glScaled(0.18f, 0.15f, 3.6f);
    glutSolidCube(1);
    glColor3ub(75, 75, 80);
    glutWireCube(1);
    glPopMatrix();
    // uprights
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(-0.8f, 1.6f, -1.6f);
    glScaled(0.14f, 2.2f, 0.14f);
    glutSolidCube(1);
    glColor3ub(75, 75, 80);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(0.8f, 1.6f, -1.6f);
    glScaled(0.14f, 2.2f, 0.14f);
    glutSolidCube(1);
    glColor3ub(75, 75, 80);
    glutWireCube(1);
    glPopMatrix();
    // hand bars
    glColor3ub(30, 30, 35);
    glPushMatrix();
    glTranslated(-0.8f, 2.2f, -1.1f);
    glScaled(0.12f, 0.12f, 1.0f);
    glutSolidCube(1);
    glColor3ub(15, 15, 17);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(30, 30, 35);
    glPushMatrix();
    glTranslated(0.8f, 2.2f, -1.1f);
    glScaled(0.12f, 0.12f, 1.0f);
    glutSolidCube(1);
    glColor3ub(15, 15, 17);
    glutWireCube(1);
    glPopMatrix();

    // console(tilted panel)
    glPushMatrix();
    glTranslated(0.0f, 2.8f, -1.65f);
    glRotated(-30, 1, 0, 0);   // lean the top away from the runner

    // body
    glColor3ub(40, 40, 45);
    glPushMatrix();
    glScaled(1.8f, 0.7f, 0.2f);
    glutSolidCube(1);
    glColor3ub(15, 15, 17);
    glutWireCube(1);
    glPopMatrix();

    // screen frame
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(0.0f, 0.05f, 0.11f);
    glScaled(1.0f, 0.48f, 0.03f);
    glutSolidCube(1);
    glPopMatrix();

    // screen
    glColor3ub(20, 50, 60);
    glPushMatrix();
    glTranslated(0.0f, 0.05f, 0.13f);
    glScaled(0.9f, 0.4f, 0.02f);
    glutSolidCube(1);
    glPopMatrix();

    // screen bars (like a workout graph)
    glColor3ub(90, 220, 170);
    for (int i = 0; i < 6; i++) {
        double h = 0.08 + 0.04 * (i % 3);
        glPushMatrix();
        glTranslated(-0.3 + i * 0.12, -0.12 + h / 2, 0.145);
        glScaled(0.07, h, 0.01);
        glutSolidCube(1);
        glPopMatrix();
    }

    // start button (green)
    glColor3ub(40, 180, 70);
    glPushMatrix();
    glTranslated(-0.7f, 0.08f, 0.12f);
    glScaled(0.18f, 0.14f, 0.05f);
    glutSolidCube(1);
    glPopMatrix();

    // stop button (red)
    glColor3ub(200, 40, 40);
    glPushMatrix();
    glTranslated(0.7f, 0.08f, 0.12f);
    glScaled(0.18f, 0.14f, 0.05f);
    glutSolidCube(1);
    glPopMatrix();

    // small grey buttons
    glColor3ub(170, 170, 175);
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
        glTranslated(i * 0.7, -0.14, 0.12);
        glScaled(0.18, 0.08, 0.04);
        glutSolidCube(1);
        glPopMatrix();
    }

    // bottom ledge
    glColor3ub(75, 75, 80);
    glPushMatrix();
    glTranslated(0.0f, -0.33f, 0.14f);
    glScaled(1.8f, 0.07f, 0.12f);
    glutSolidCube(1);
    glPopMatrix();

    glPopMatrix(); // end console
    glPopMatrix();
    glEndList();

    // ----- list 15: exercise bike frame -----
    glNewList(15, GL_COMPILE);
    glPushMatrix();
    // feet and black end caps
    bikeBox(60, 60, 66, 0, 0.1f, -1.0f, 1.2f, 0.16f, 0.22f);
    bikeBox(60, 60, 66, 0, 0.1f, 1.1f, 1.2f, 0.16f, 0.22f);
    for (int s = -1; s <= 1; s += 2) {
        bikeBox(20, 20, 22, s * 0.66f, 0.1f, -1.0f, 0.14f, 0.2f, 0.28f);
        bikeBox(20, 20, 22, s * 0.66f, 0.1f, 1.1f, 0.14f, 0.2f, 0.28f);
        // front fork and side arms (wheel center: y = 1.0, z = -0.8)
        bikeBar(200, 40, 40, s * 0.17f, 0.15f, -1.0f, 1.0f, -0.8f, 0.1f);
        bikeBar(200, 40, 40, s * 0.17f, 1.0f, -0.8f, 0.55f, 0.25f, 0.1f);
    }
    bikeBox(200, 200, 205, 0, 1.0f, -0.8f, 0.5f, 0.1f, 0.1f); // wheel axle

    // frame
    bikeBar(200, 40, 40, 0, 0.2f, 0.15f, 0.2f, 1.1f, 0.18f);   // base
    bikeBar(200, 40, 40, 0, 0.2f, 0.25f, 0.55f, 0.25f, 0.18f); // bracket support
    bikeBar(200, 40, 40, 0, 0.55f, 0.25f, 2.1f, 0.05f, 0.18f); // front tube
    bikeBar(200, 40, 40, 0, 0.55f, 0.3f, 1.7f, 0.95f, 0.18f);  // seat tube
    bikeBar(200, 40, 40, 0, 0.2f, 1.1f, 1.1f, 0.62f, 0.14f);   // rear support
    bikeBar(200, 40, 40, 0, 1.6f, 0.12f, 1.4f, 0.78f, 0.14f);  // top tube

    // seat
    bikeBar(200, 200, 205, 0, 1.7f, 0.95f, 1.95f, 1.08f, 0.1f);
    bikeBox(30, 30, 30, 0, 2.0f, 1.18f, 0.5f, 0.14f, 0.34f); // wide back
    bikeBox(30, 30, 30, 0, 2.0f, 0.86f, 0.2f, 0.12f, 0.34f); // narrow nose

    // handlebar
    bikeBar(200, 200, 205, 0, 2.1f, 0.05f, 2.6f, -0.45f, 0.1f);
    bikeBox(200, 200, 205, 0, 2.6f, -0.45f, 1.1f, 0.09f, 0.09f);
    for (int s = -1; s <= 1; s += 2) {
        bikeBar(30, 30, 30, s * 0.55f, 2.6f, -0.4f, 2.6f, -0.75f, 0.11f);
        bikeBar(30, 30, 30, s * 0.55f, 2.6f, -0.72f, 2.82f, -0.82f, 0.11f);
    }

    // tilted screen
    glPushMatrix();
    glTranslatef(0, 2.8f, -0.5f);
    glRotatef(-30, 1, 0, 0);
    bikeBox(40, 40, 45, 0, 0, 0, 0.55f, 0.35f, 0.08f);
    bikeBox(80, 200, 230, 0, 0, 0.05f, 0.45f, 0.25f, 0.02f);
    glPopMatrix();

    // water bottle
    bikeBox(40, 120, 220, 0, 1.25f, 0.33f, 0.16f, 0.34f, 0.16f);
    bikeBox(230, 230, 230, 0, 1.46f, 0.33f, 0.08f, 0.08f, 0.08f);

    // chain ring
    glPushMatrix();
    glTranslatef(0.13f, 0.55f, 0.25f);
    glRotatef(90, 0, 1, 0);
    glColor3ub(180, 180, 185);
    glutSolidTorus(0.04, 0.2, 8, 20);
    glPopMatrix();

    // pedal axle (cranks and pedals are in drawBike)
    bikeBox(200, 200, 205, 0, 0.55f, 0.25f, 0.65f, 0.09f, 0.09f);
    glPopMatrix();
    glEndList();

    // ----- list 16: bike wheel (drawn around its own center) -----
    glNewList(16, GL_COMPILE);
    glPushMatrix();
    glPushMatrix();
    glRotatef(90, 0, 1, 0);          // face the side
    glColor3ub(30, 30, 30);
    glutSolidTorus(0.08, 0.72, 12, 32); // tyre
    glColor3ub(210, 210, 215);
    glutSolidTorus(0.04, 0.62, 8, 32);  // silver rim
    glColor3ub(200, 40, 40);
    glutSolidTorus(0.08, 0.26, 10, 24); // red flywheel ring
    glColor3ub(120, 120, 125);
    glutSolidSphere(0.13, 12, 12);      // hub
    glPopMatrix();

    for (int i = 0; i < 180; i += 30) // spokes
    {
        glPushMatrix();
        glRotatef((float)i, 1, 0, 0);
        bikeBox(210, 210, 215, 0, 0, 0, 0.04f, 1.22f, 0.04f);
        glPopMatrix();
    }
    bikeBox(255, 210, 0, 0, 0.5f, 0, 0.12f, 0.12f, 0.12f); // yellow mark shows the spin
    glPopMatrix();
    glEndList();

    // ----- list 17: TV -----
    glNewList(17, GL_COMPILE);
    glPushMatrix();
    // frame
    glColor3ub(25, 25, 30);
    glPushMatrix();
    glTranslated(0.0f, 0.9f, 0.0f);
    glScaled(3.2f, 1.8f, 0.15f);
    glutSolidCube(1);
    glColor3ub(12, 12, 15);
    glutWireCube(1);
    glPopMatrix();
    // sky
    glColor3ub(100, 170, 235);
    glPushMatrix();
    glTranslated(0.0f, 0.9f, -0.09f);
    glScaled(2.9f, 1.5f, 0.03f);
    glutSolidCube(1);
    glColor3ub(50, 85, 117);
    glutWireCube(1);
    glPopMatrix();
    // field
    glColor3ub(80, 160, 80);
    glPushMatrix();
    glTranslated(0.0f, 0.45f, -0.12f);
    glScaled(2.9f, 0.6f, 0.02f);
    glutSolidCube(1);
    glColor3ub(40, 80, 40);
    glutWireCube(1);
    glPopMatrix();
    // sun
    glColor3ub(255, 220, 60);
    glPushMatrix();
    glTranslated(-0.8f, 1.25f, -0.12f);
    glutSolidSphere(0.18f, 20, 20);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    /// List 30  : Plates only 
    glNewList(30, GL_COMPILE);
    // plates
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, -1.85f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.45f, 0.45f, 0.18f, 20, 4);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glTranslated(0, 0, 0.18f);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glPopMatrix();
    glColor3ub(60, 60, 70);
    glPushMatrix();
    glTranslated(0.0f, -1.63f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 0.16f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 0.16f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, 1.67f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.45f, 0.45f, 0.18f, 20, 4);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glTranslated(0, 0, 0.18f);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glPopMatrix();
    glColor3ub(60, 60, 70);
    glPushMatrix();
    glTranslated(0.0f, 1.47f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 0.16f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 0.16f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();

    glEndList();

    // ----- list 31: incline bench press -----
    glNewList(31, GL_COMPILE);
    bikeBox(40, 40, 45, 0, 0.85f, 1.0f, 0.7f, 0.2f, 0.9f);      // seat

    glPushMatrix();                      // inclined back pad
    glTranslatef(0, 0.85f, 0.55f);   // hinge point
    glRotatef(35, 1, 0, 0);          // incline angle
    bikeBox(40, 40, 45, 0, 0, -0.85f, 0.7f, 0.2f, 1.7f);
    glPopMatrix();

    bikeBox(180, 180, 185, 0, 0.625f, -0.2f, 0.2f, 1.25f, 0.2f); // back support
    bikeBox(180, 180, 185, 0, 0.4f, 1.3f, 0.2f, 0.8f, 0.2f); // front leg
    bikeBox(180, 180, 185, 0, 0.05f, 0.55f, 0.2f, 0.1f, 1.7f); // base beam
    drawRack(2.45f, 2.15f);              // taller rack
    glPushMatrix();
    glTranslatef(0, 2.15f - 0.45f, -0.73f);  // higher hooks
    glCallList(18);                          // barbell
    glPopMatrix();
    glEndList();

    // ----- list 18: barbell -----
    glNewList(18, GL_COMPILE);
    glPushMatrix();
    glPushMatrix();
    glTranslated(0.0f, 0.45f, 0.0f);
    glRotated(90, 0, 0, 1); // the standing cylinder now lies along x
    // bar
    glColor3ub(190, 190, 200);
    glPushMatrix();
    glTranslated(0.0f, -2.2f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.06f, 0.06f, 4.4f, 20, 4);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glTranslated(0, 0, 4.4f);
    gluDisk(quad, 0, 0.06f, 20, 1);
    glPopMatrix();
    // plates
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, -1.85f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.45f, 0.45f, 0.18f, 20, 4);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glTranslated(0, 0, 0.18f);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glPopMatrix();
    glColor3ub(60, 60, 70);
    glPushMatrix();
    glTranslated(0.0f, -1.63f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 0.16f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 0.16f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, 1.67f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.45f, 0.45f, 0.18f, 20, 4);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glTranslated(0, 0, 0.18f);
    gluDisk(quad, 0, 0.45f, 20, 1);
    glPopMatrix();
    glColor3ub(60, 60, 70);
    glPushMatrix();
    glTranslated(0.0f, 1.47f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 0.16f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 0.16f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 19: flat  bench press -----
    glNewList(19, GL_COMPILE);
    bikeBox(40, 40, 45, 0, 0.85f, 0.2f, 0.7f, 0.2f, 2.6f);   // pad
    bikeBox(180, 180, 185, 0, 0.4f, -0.8f, 0.2f, 0.8f, 0.2f);   // legs
    bikeBox(180, 180, 185, 0, 0.4f, 1.3f, 0.2f, 0.8f, 0.2f);
    drawRack(2.2f, 1.9f);
    glPushMatrix();
    glTranslatef(0, 1.9f - 0.45f, -0.73f);   // onto the hooks
    glCallList(18);                          // barbell
    glPopMatrix();
    glEndList();

    // ----- list 20: dumbbell -----
    glNewList(20, GL_COMPILE);
    glPushMatrix();
    glPushMatrix();
    glTranslated(0.0f, 0.22f, 0.0f);
    glRotated(90, 1, 0, 0); // the standing cylinder now lies along z
    glColor3ub(190, 190, 200);
    glPushMatrix();
    glTranslated(0.0f, -0.35f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.05f, 0.05f, 0.7f, 20, 4);
    gluDisk(quad, 0, 0.05f, 20, 1);
    glTranslated(0, 0, 0.7f);
    gluDisk(quad, 0, 0.05f, 20, 1);
    glPopMatrix();
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, -0.45f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.22f, 0.22f, 0.2f, 20, 4);
    gluDisk(quad, 0, 0.22f, 20, 1);
    glTranslated(0, 0, 0.2f);
    gluDisk(quad, 0, 0.22f, 20, 1);
    glPopMatrix();
    glColor3ub(35, 35, 40);
    glPushMatrix();
    glTranslated(0.0f, 0.25f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.22f, 0.22f, 0.2f, 20, 4);
    gluDisk(quad, 0, 0.22f, 20, 1);
    glTranslated(0, 0, 0.2f);
    gluDisk(quad, 0, 0.22f, 20, 1);
    glPopMatrix();
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 21: dumbbell rack -----
    glNewList(21, GL_COMPILE);
    glPushMatrix();
    // sides
    glColor3ub(70, 70, 80);
    glPushMatrix();
    glTranslated(-2.7f, 1.0f, 0.0f);
    glScaled(0.15f, 2.0f, 1.0f);
    glutSolidCube(1);
    glColor3ub(35, 35, 40);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(70, 70, 80);
    glPushMatrix();
    glTranslated(2.7f, 1.0f, 0.0f);
    glScaled(0.15f, 2.0f, 1.0f);
    glutSolidCube(1);
    glColor3ub(35, 35, 40);
    glutWireCube(1);
    glPopMatrix();
    // shelves
    glColor3ub(110, 110, 120);
    glPushMatrix();
    glTranslated(0.0f, 0.7f, 0.0f);
    glScaled(5.4f, 0.1f, 0.9f);
    glutSolidCube(1);
    glColor3ub(55, 55, 60);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(110, 110, 120);
    glPushMatrix();
    glTranslated(0.0f, 1.7f, 0.0f);
    glScaled(5.4f, 0.1f, 0.9f);
    glutSolidCube(1);
    glColor3ub(55, 55, 60);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 32: training dumbbell rack (10 to 40) -----
    glNewList(32, GL_COMPILE);
    trainingRack();
    glEndList();

    // ----- list 22: cable machine frame -----
    glNewList(22, GL_COMPILE);
    glPushMatrix();
    // uprights
    glColor3ub(200, 40, 40);
    glPushMatrix();
    glTranslated(-1.4f, 2.7f, 0.0f);
    glScaled(0.25f, 5.4f, 0.25f);
    glutSolidCube(1);
    glColor3ub(100, 20, 20);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(200, 40, 40);
    glPushMatrix();
    glTranslated(1.4f, 2.7f, 0.0f);
    glScaled(0.25f, 5.4f, 0.25f);
    glutSolidCube(1);
    glColor3ub(100, 20, 20);
    glutWireCube(1);
    glPopMatrix();
    // top beam
    glColor3ub(200, 40, 40);
    glPushMatrix();
    glTranslated(0.0f, 5.3f, 0.0f);
    glScaled(3.1f, 0.25f, 0.25f);
    glutSolidCube(1);
    glColor3ub(100, 20, 20);
    glutWireCube(1);
    glPopMatrix();
    // arm to the front
    glColor3ub(200, 40, 40);
    glPushMatrix();
    glTranslated(0.0f, 5.3f, -0.55f);
    glScaled(0.2f, 0.2f, 1.2f);
    glutSolidCube(1);
    glColor3ub(100, 20, 20);
    glutWireCube(1);
    glPopMatrix();
    // base
    glColor3ub(60, 60, 65);
    glPushMatrix();
    glTranslated(0.0f, 0.15f, 0.0f);
    glScaled(3.1f, 0.3f, 1.2f);
    glutSolidCube(1);
    glColor3ub(30, 30, 32);
    glutWireCube(1);
    glPopMatrix();
    // guide rods
    glColor3ub(190, 190, 200);
    glPushMatrix();
    glTranslated(-0.55f, 2.7f, 0.0f);
    glScaled(0.08f, 5.1f, 0.08f);
    glutSolidCube(1);
    glColor3ub(95, 95, 100);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(190, 190, 200);
    glPushMatrix();
    glTranslated(0.55f, 2.7f, 0.0f);
    glScaled(0.08f, 5.1f, 0.08f);
    glutSolidCube(1);
    glColor3ub(95, 95, 100);
    glutWireCube(1);
    glPopMatrix();

    // pulley wheel
    glPushMatrix();
    glTranslated(0.0f, 5.05f, -0.15f);
    glRotated(90, 0, 1, 0);
    glColor3ub(30, 30, 30);
    glutSolidTorus(0.05, 0.15, 8, 16);
    glPopMatrix();

    // pulley wheel
    glPushMatrix();
    glTranslated(0.0f, 5.05f, -1.0f);
    glRotated(90, 0, 1, 0);
    glColor3ub(30, 30, 30);
    glutSolidTorus(0.05, 0.15, 8, 16);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 23: wall mirror -----
    glNewList(23, GL_COMPILE);
    glPushMatrix();
    // frame
    glColor3ub(90, 90, 100);
    glPushMatrix();
    glTranslated(0.0f, 2.25f, 0.0f);
    glScaled(12.0f, 4.5f, 0.1f);
    glutSolidCube(1);
    glColor3ub(45, 45, 50);
    glutWireCube(1);
    glPopMatrix();
    // glass color
    glColor3ub(185, 215, 230);
    glPushMatrix();
    glTranslated(0.0f, 2.25f, -0.06f);
    glScaled(11.6f, 4.1f, 0.02f);
    glutSolidCube(1);
    glColor3ub(92, 107, 115);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    //List 33 , incline bench
    glNewList(33, GL_COMPILE);
    glPushMatrix();
    bikeBox(40, 40, 45, 0, 0.85f, 1.0f, 0.7f, 0.2f, 0.9f);      // seat

    glPushMatrix();                      // inclined back pad
    glTranslatef(0, 0.85f, 0.55f);   // hinge point
    glRotatef(35, 1, 0, 0);          // incline angle
    bikeBox(40, 40, 45, 0, 0, -0.85f, 0.7f, 0.2f, 1.7f);
    glPopMatrix();

    bikeBox(180, 180, 185, 0, 0.625f, -0.2f, 0.2f, 1.25f, 0.2f); // back support
    bikeBox(180, 180, 185, 0, 0.4f, 1.3f, 0.2f, 0.8f, 0.2f); // front leg
    bikeBox(180, 180, 185, 0, 0.05f, 0.55f, 0.2f, 0.1f, 1.7f); // base beam
    glPopMatrix();

    glEndList();

    // List 34: flat bench seat only
    glNewList(34, GL_COMPILE);

    bikeBox(40, 40, 45, 0, 0.85f, 0.2f, 0.7f, 0.2f, 2.6f);   // pad
    bikeBox(180, 180, 185, 0, 0.4f, -0.8f, 0.2f, 0.8f, 0.2f);   // legs
    bikeBox(180, 180, 185, 0, 0.4f, 1.3f, 0.2f, 0.8f, 0.2f);
    glEndList();





    // ================= Omar: stretching corner and punching bag =================
    // ----- list 44: mat -----
    glNewList(44, GL_COMPILE);
    glPushMatrix();
    glColor3ub(90, 60, 150);
    glPushMatrix();
    glTranslated(0.0f, 0.04f, 0.0f);
    glScaled(1.3f, 0.08f, 3.6f);
    glutSolidCube(1);
    glColor3ub(45, 30, 75);
    glutWireCube(1);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 45: exercise ball -----
    glNewList(45, GL_COMPILE);
    glPushMatrix();
    glColor3ub(40, 170, 200);
    glPushMatrix();
    glTranslated(0.0f, 0.65f, 0.0f);
    glutSolidSphere(0.65f, 20, 20);
    glPopMatrix();
    glPushMatrix();
    glTranslated(0.0f, 0.65f, 0.0f);
    glRotated(90, 1, 0, 0); // lay the ring flat
    glColor3ub(20, 90, 110);
    glutSolidTorus(0.03, 0.65, 8, 32);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 46: rolled mats stand -----
    glNewList(46, GL_COMPILE);
    glPushMatrix();
    glColor3ub(70, 70, 80);
    glPushMatrix();
    glTranslated(-0.9f, 1.0f, 0.0f);
    glScaled(0.12f, 2.0f, 0.8f);
    glutSolidCube(1);
    glColor3ub(35, 35, 40);
    glutWireCube(1);
    glPopMatrix();
    glColor3ub(70, 70, 80);
    glPushMatrix();
    glTranslated(0.9f, 1.0f, 0.0f);
    glScaled(0.12f, 2.0f, 0.8f);
    glutSolidCube(1);
    glColor3ub(35, 35, 40);
    glutWireCube(1);
    glPopMatrix();

    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
        glTranslated(0.0f, 0.3f + i * 0.5f, 0.0f);
        glRotated(90, 0, 0, 1); // the standing cylinder now lies along x
        glColor3ub(90 + i * 40, 60, 150);
        glPushMatrix();
        glTranslated(0.0f, -0.84f, 0.0f);
        glRotated(-90, 1, 0, 0);
        gluCylinder(quad, 0.22f, 0.22f, 1.68f, 20, 4);
        gluDisk(quad, 0, 0.22f, 20, 1);
        glTranslated(0, 0, 1.68f);
        gluDisk(quad, 0, 0.22f, 20, 1);
        glPopMatrix();
        glPopMatrix();
    }
    glPopMatrix();
    glEndList();

    // ----- list 47: foam roller -----
    glNewList(47, GL_COMPILE);
    glPushMatrix();
    glPushMatrix();
    glTranslated(0.0f, 0.18f, 0.0f);
    glRotated(90, 0, 0, 1);
    glColor3ub(230, 130, 40);
    glPushMatrix();
    glTranslated(0.0f, -0.6f, 0.0f);
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.18f, 0.18f, 1.2f, 20, 4);
    gluDisk(quad, 0, 0.18f, 20, 1);
    glTranslated(0, 0, 1.2f);
    gluDisk(quad, 0, 0.18f, 20, 1);
    glPopMatrix();
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 51: lamppost -----
    glNewList(51, GL_COMPILE);
    glPushMatrix();
    // base
    glColor3ub(60, 60, 60);
    glPushMatrix();
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 0.4f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 0.4f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();
    // pole
    glColor3ub(70, 70, 75);
    glPushMatrix();
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.13f, 0.13f, 7.0f, 20, 4);
    gluDisk(quad, 0, 0.13f, 20, 1);
    glTranslated(0, 0, 7.0f);
    gluDisk(quad, 0, 0.13f, 20, 1);
    glPopMatrix();
    // lamp
    glColor3ub(255, 240, 150);
    glPushMatrix();
    glTranslated(0.0f, 7.35f, 0.0f);
    glutSolidSphere(0.45f, 20, 20);
    glPopMatrix();
    // cap
    glColor3ub(60, 60, 60);
    glPushMatrix();
    glTranslated(0.0f, 7.65f, 0.0f);
    glRotated(-90, 1, 0, 0);
    glutSolidCone(0.65f, 0.45f, 20, 4);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 52: pine tree -----
    glNewList(52, GL_COMPILE);
    glPushMatrix();
    glColor3ub(120, 80, 40);
    glPushMatrix();
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.35f, 0.35f, 2.2f, 20, 4);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glTranslated(0, 0, 2.2f);
    gluDisk(quad, 0, 0.35f, 20, 1);
    glPopMatrix();
    glColor3ub(30, 110, 50);
    glPushMatrix();
    glTranslated(0.0f, 1.9f, 0.0f);
    glRotated(-90, 1, 0, 0);
    glutSolidCone(2.2f, 2.8f, 20, 4);
    glPopMatrix();
    glColor3ub(40, 125, 60);
    glPushMatrix();
    glTranslated(0.0f, 3.5f, 0.0f);
    glRotated(-90, 1, 0, 0);
    glutSolidCone(1.8f, 2.5f, 20, 4);
    glPopMatrix();
    glColor3ub(50, 140, 70);
    glPushMatrix();
    glTranslated(0.0f, 5.1f, 0.0f);
    glRotated(-90, 1, 0, 0);
    glutSolidCone(1.4f, 2.2f, 20, 4);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 53: round tree -----
    glNewList(53, GL_COMPILE);
    glPushMatrix();
    glColor3ub(120, 80, 40);
    glPushMatrix();
    glRotated(-90, 1, 0, 0);
    gluCylinder(quad, 0.4f, 0.4f, 3.5f, 20, 4);
    gluDisk(quad, 0, 0.4f, 20, 1);
    glTranslated(0, 0, 3.5f);
    gluDisk(quad, 0, 0.4f, 20, 1);
    glPopMatrix();
    glColor3ub(60, 140, 50);
    glPushMatrix();
    glTranslated(0.0f, 4.8f, 0.0f);
    glutSolidSphere(2.0f, 20, 20);
    glPopMatrix();
    glColor3ub(80, 160, 60);
    glPushMatrix();
    glTranslated(-1.0f, 4.2f, -0.9f);
    glutSolidSphere(1.3f, 20, 20);
    glPopMatrix();
    glColor3ub(100, 175, 70);
    glPushMatrix();
    glTranslated(1.0f, 5.4f, -0.7f);
    glutSolidSphere(1.2f, 20, 20);
    glPopMatrix();
    glPopMatrix();
    glEndList();

    // ----- list 50: punching bag -----
    // (0, 0, 0) is the hook on the ceiling, everything hangs DOWN from it
    glNewList(50, GL_COMPILE);
    // chain
    glColor3ub(150, 150, 160);
    glPushMatrix();
    glTranslated(0, -1.25, 0);
    glScaled(0.1, 2.5, 0.1);
    glutSolidCube(1);
    glPopMatrix();
    // bag: a cylinder closed by two disks
    glColor3ub(180, 35, 35);
    glPushMatrix();
    glTranslated(0, -6, 0);          // bottom of the bag
    glRotated(-90, 1, 0, 0);         // stand the cylinder up
    gluCylinder(quad, 0.7, 0.7, 3.5, 20, 4);
    gluDisk(quad, 0, 0.7, 20, 1);
    glTranslated(0, 0, 3.5);
    gluDisk(quad, 0, 0.7, 20, 1);
    glPopMatrix();
    // black belt around the middle
    glColor3ub(30, 30, 30);
    glPushMatrix();
    glTranslated(0, -4.25, 0);
    glRotated(90, 1, 0, 0);
    glutSolidTorus(0.08, 0.7, 8, 24);
    glPopMatrix();
    glEndList();
}




void applyView(void)
{
    if (useCamera)
    {
        // Z is negated because OpenGL's own Z+ points toward the viewer
        gluLookAt(Ex, Ey, -Ez,
            Ex + cos(th), Ey, -(Ez + sin(th)),
            0, 1, 0);
    }
    else
    {
        glTranslatef(0.0f, 0.0f, -dist);
        glRotatef(rotX, 1.0f, 0.0f, 0.0f);
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);
        glTranslatef(-6.0f, 0.0f, -3.0f);    // turn around the middle of the building
    }

    glScalef(1.0f, 1.0f, -1.0f);             // makes Z+ go into the screen
}

// A box described by its two ends on each axis
//give the start and end coodinates , and it will draw a box at the center and scale it as the diffrence between s and e 
// example (10,15,12,15,12,15) it will draw arround (12.5,13.5,13.5) and scale(5,3,3) 
void drawBox(float x1, float x2, float y1, float y2, float z1, float z2)
{
    glPushMatrix();
    glTranslatef((x1 + x2) / 2, (y1 + y2) / 2, (z1 + z2) / 2);
    glScalef(x2 - x1, y2 - y1, z2 - z1);
    glutSolidCube(1.0);
    glPopMatrix();
}

// A piece of a wall: from a to b along it, from y1 to y2 above the floor
void wallPiece(const Wall& w, float a, float b, float y1, float y2, float t)
{
    if (b <= a || y2 <= y1) return;
    y1 += FLOOR_TOP;
    y2 += FLOOR_TOP;
    if (w.alongX) drawBox(a, b, y1, y2, w.pos - t / 2, w.pos + t / 2);
    else          drawBox(w.pos - t / 2, w.pos + t / 2, y1, y2, a, b);
}
// ----- spinning parts: put below the helpers, ABOVE your display function -----
void drawBike(float angle) // angle = your crankAngle
{
    glCallList(15);                 // frame

    glPushMatrix();                 // wheel
    glTranslatef(0, 1.0f, -0.8f);
    glRotatef(3 * angle, 1, 0, 0); // minus = rolls backward
    glCallList(16);
    glPopMatrix();

    float a = angle * 3.14159f / 180;
    for (int s = -1; s <= 1; s += 2) // two cranks, opposite each other
    {
        float y = 0.55f + s * 0.28f * cos(-a);
        float z = 0.25f - s * 0.28f * sin(-a);
        bikeBar(200, 200, 205, s * 0.3f, 0.55f, 0.25f, y, z, 0.07f);
        bikeBox(25, 25, 25, s * 0.45f, y, z, 0.24f, 0.06f, 0.16f); // stays flat
    }
}

// EE
void drawFloor(void)
{
    glColor3f(0.22f, 0.23f, 0.25f);          // gym: dark gray, centered on the origin
    drawBox(-30, 30, -FLOOR_TOP, FLOOR_TOP, -20, 20);
    glColor3f(0.36f, 0.33f, 0.30f);          // corridor
    drawBox(-30, 30, -FLOOR_TOP, FLOOR_TOP, -20, -26);
    glColor3f(0.42f, 0.36f, 0.28f);          // reception hall
    drawBox(30, 50, -FLOOR_TOP, FLOOR_TOP, -6, -26);

    // entrance landing (5 units wide before -X entrance)
    glColor3f(0.36f, 0.33f, 0.30f);
    drawBox(-40, -30, -FLOOR_TOP, FLOOR_TOP, -26, -20);
    // the street and the side walk
    // change these to move or resize the whole street
    float x1 = -60, x2 = -40;          // width
    float z1 = -40, z2 = 40;           // length
    float middle = (x1 + x2) / 2;
    float walk = 3.0f;                 // sidewalk width

    //the street
    glColor3f(0.0f, 0.0f, 0.0f);
    drawBox(x1, x2, -FLOOR_TOP, FLOOR_TOP, z1, z2);

    // white dashed line in the middle
    glColor3f(1.0f, 1.0f, 1.0f);
    for (float z = z1 + 2; z + 4 <= z2; z += 8)
        drawBox(middle - 0.3f, middle + 0.3f, FLOOR_TOP, FLOOR_TOP + 0.05f, z, z + 4);

    // sidewalks on both sides
    glColor3f(0.6f, 0.6f, 0.6f);
    drawBox(x1, x1 + walk, FLOOR_TOP, FLOOR_TOP + 0.5f, z1, z2);   // left
    drawBox(x2 - walk, x2, FLOOR_TOP, FLOOR_TOP + 0.5f, z1, z2);   // right
}

//EE
void drawCeiling(void)
{
    float y1 = FLOOR_TOP + WALL_H, y2 = y1 + 0.4f;
    glColor3f(0.75f, 0.75f, 0.72f);
    drawBox(-30, 30, y1, y2, -20, 20);       // gym
    drawBox(-30, 30, y1, y2, -26, -20);      // corridor
    drawBox(30, 50, y1, y2, -26, -6);        // hall
}

//ss
void drawWalls(void)
{
    for (int i = 0; i < WALL_COUNT; i++)
    {
        const Wall& w = walls[i];

        glColor3f(0.62f, 0.64f, 0.68f);
        if (w.o1 == w.o2)                    // solid wall
        {
            wallPiece(w, w.from, w.to, 0, WALL_H, WALL_T);
            continue;
        }
        wallPiece(w, w.from, w.o1, 0, WALL_H, WALL_T);      // before the opening
        wallPiece(w, w.o2, w.to, 0, WALL_H, WALL_T);        // after it
        wallPiece(w, w.o1, w.o2, 0, w.sill, WALL_T);        // below it
        wallPiece(w, w.o1, w.o2, w.top, WALL_H, WALL_T);    // above it

        // dark frame around the opening
        glColor3f(0.10f, 0.10f, 0.12f);
        float t = WALL_T + 0.1f;
        wallPiece(w, w.o1, w.o2, w.top - 0.2f, w.top, t);
        wallPiece(w, w.o1, w.o1 + 0.2f, w.sill, w.top, t);
        wallPiece(w, w.o2 - 0.2f, w.o2, w.sill, w.top, t);
        if (w.glass)
        {
            wallPiece(w, w.o1, w.o2, w.sill, w.sill + 0.2f, t);
            for (float m = w.o1 + 5.5f; m < w.o2 - 1.0f; m += 5.5f)   // dividers
                wallPiece(w, m - 0.1f, m + 0.1f, w.sill, w.top, t);
        }
    }
}
//nn
// Transparent, so it must be drawn AFTER all solid objects
void drawGlass(void)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.55f, 0.80f, 0.95f, 0.25f);

    for (int i = 0; i < WALL_COUNT; i++)
        if (walls[i].glass)
            wallPiece(walls[i], walls[i].o1, walls[i].o2, walls[i].sill, walls[i].top, 0.05f);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void logoVertex(float px, float py) {
    float s = 0.02f;              // logo size
    glVertex3f(signX - 0.02f, signY + 1.5f - (py - 230) * s, signZ - (px - 197) * s);
}

void logoQuad(float ax, float ay, float bx, float by,
    float cx, float cy, float dx, float dy) {
    glBegin(GL_QUADS);
    logoVertex(ax, ay); logoVertex(bx, by); logoVertex(cx, cy); logoVertex(dx, dy);
    glEnd();
}

void drawGymSign() {
    // two stakes (posts)
    glColor3f(0.25f, 0.25f, 0.27f);
    drawBox(signX + 0.3f, signX + 0.7f, FLOOR_TOP, signY + 3, signZ - 3, signZ - 2.6f);
    drawBox(signX + 0.3f, signX + 0.7f, FLOOR_TOP, signY + 3, signZ + 2.6f, signZ + 3);

    // white board
    glColor3f(1.0f, 1.0f, 1.0f);
    drawBox(signX, signX + 0.3f, signY, signY + 3, signZ - 3, signZ + 3);

    // logo (dark blue)
    glColor3f(0.02f, 0.20f, 0.29f);
    glNormal3f(-1, 0, 0);

    // head
    glBegin(GL_POLYGON);
    for (int i = 0; i < 30; i++) {
        float a = i * 2 * 3.14159f / 30;
        logoVertex(116.0f + 9.3f * cosf(a), 185.0f + 9.3f * sinf(a));
    }
    glEnd();

    // the "T" runner
    logoQuad(67, 199, 179, 199, 125, 215, 61, 214);    // arms
    logoQuad(109, 214, 125, 215, 117, 220, 95, 218);   // neck
    logoQuad(95, 218, 117, 220, 111, 228, 92, 228);
    logoQuad(92, 228, 111, 228, 100, 267, 75, 285);    // leg
    logoQuad(123, 226, 139, 226, 137, 236, 122, 236);  // dash

    // G: pairs of {outer x, outer y, inner x, inner y}
    float g[11][4] = {
        {209,214,197,223}, {198,206,191,219}, {185,204,184,218}, {170,206,177,219},
        {158,215,172,224}, {153,233,170,233}, {156,247,171,240}, {165,255,175,243},
        {178,258,181,244}, {190,256,187,244}, {200,252,187,244}
    };
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i < 11; i++) {
        logoVertex(g[i][0], g[i][1]);
        logoVertex(g[i][2], g[i][3]);
    }
    glEnd();
    logoQuad(189, 230, 204, 230, 200, 252, 187, 244);

    // Y
    logoQuad(211, 205, 228, 205, 241, 238, 224, 238);
    logoQuad(250, 205, 267, 205, 241, 238, 235, 223);
    logoQuad(224, 238, 241, 238, 237, 257, 220, 257);

    // M
    logoQuad(270, 205, 284, 205, 275, 257, 259, 257);
    logoQuad(284, 205, 295, 232, 295, 252, 280, 234);
    logoQuad(280, 234, 295, 252, 288, 252, 288, 252);
    logoQuad(295, 232, 317, 205, 310, 234, 295, 252);
    logoQuad(317, 205, 332, 205, 322, 257, 306, 257);
}

// Helper: red = X+, green = Y+, blue = Z+
void drawAxes(void)
{
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glColor3f(1, 0, 0); glVertex3f(0, FLOOR_TOP + 0.01f, 0); glVertex3f(10, FLOOR_TOP + 0.01f, 0);
    glColor3f(0, 1, 0); glVertex3f(0, FLOOR_TOP, 0);         glVertex3f(0, 10, 0);
    glColor3f(0, 0, 1); glVertex3f(0, FLOOR_TOP + 0.01f, 0); glVertex3f(0, FLOOR_TOP + 0.01f, 10);
    glEnd();
    glEnable(GL_LIGHTING);
}

// one plate facing sideways; side = 1 (right) or -1 (left)
void drawPlate(float x, float y, float z, float radius, float thick, int side)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(side * 90.0f, 0, 1, 0);
    gluCylinder(quad, radius, radius, thick, 20, 4);
    gluDisk(quad, 0, radius, 20, 1);
    glTranslatef(0, 0, thick);
    gluDisk(quad, 0, radius, 20, 1);
    glPopMatrix();
}

// posts, feet, barbell hooks and plate holders
void drawRack(float postH, float barH)
{
    for (int s = -1; s <= 1; s += 2)   // s = -1 left, s = 1 right
    {
        float x = s * 0.9f;

        // post and foot
        bikeBox(200, 40, 40, x, postH / 2, -0.9f, 0.15f, postH, 0.15f);
        bikeBox(200, 40, 40, x, 0.05f, -0.9f, 0.3f, 0.1f, 1.0f);

        // barbell holder: seat + front lip
        bikeBox(60, 60, 65, x, barH - 0.09f, -0.73f, 0.15f, 0.06f, 0.2f);
        bikeBox(60, 60, 65, x, barH - 0.05f, -0.645f, 0.15f, 0.14f, 0.04f);

        // plate pegs
        bikeBox(180, 180, 185, s * 1.21f, 0.55f, -0.9f, 0.47f, 0.08f, 0.08f);
        bikeBox(180, 180, 185, s * 1.21f, 1.45f, -0.9f, 0.47f, 0.08f, 0.08f);

        // stored plates: 2 big (bottom), 2 small (top)
        glColor3ub(35, 35, 40);
        drawPlate(s * 1.00f, 0.55f, -0.9f, 0.45f, 0.18f, s);
        drawPlate(s * 1.20f, 0.55f, -0.9f, 0.45f, 0.18f, s);
        glColor3ub(60, 60, 70);
        drawPlate(s * 1.00f, 1.45f, -0.9f, 0.35f, 0.16f, s);
        drawPlate(s * 1.20f, 1.45f, -0.9f, 0.35f, 0.16f, s);
    }
}

void DrawGLScene(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    applyView();

    // Set after the view, so the light stays fixed above the gym
    GLfloat lightPos[] = { 0.0f, 7.5f, 0.0f, 1.0f };       // lamp inside the gym
    GLfloat sunDir[] = { -0.3f, 1.0f, -0.6f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT1, GL_POSITION, sunDir);

    drawFloor();
    if (showAxes) drawAxes();
    drawWalls();
    if (showCeiling || useCamera) drawCeiling();
    drawGymSign();
    //move the coodinates to the reception area

    glPushMatrix();

    glTranslated(40, 0, -16);
    //middle chair 
    glPushMatrix();

    glTranslated(8, FLOOR_TOP, 0);
    glRotated(90, 0, 1, 0);
    glCallList(8);

    glPopMatrix();
    // reciption desk 

    glPushMatrix();
    glTranslated(6, FLOOR_TOP, 0);
    glRotated(90, 0, 1, 0);
    glCallList(11);
    glPopMatrix();
    // cooler 
    glPushMatrix();
    glTranslated(8.7, FLOOR_TOP, -9);
    glRotated(130, 0, 1, 0);
    glCallList(12);
    glPopMatrix();

    // sofa
    glPushMatrix();
    glTranslated(0, FLOOR_TOP, -8.5);
    glRotated(180, 0, 1, 0);   // back to the wall, facing into the hall
    glCallList(9);
    glPopMatrix();

    // coffee table in front of the sofa
    glPushMatrix();
    glTranslated(0, FLOOR_TOP, -6.0);
    glCallList(10);
    glPopMatrix();

    //plants
    glPushMatrix();
    glTranslated(9, FLOOR_TOP, 9);
    glCallList(13);
    glPopMatrix();

    glPushMatrix();
    glTranslated(-4, FLOOR_TOP, -9);
    glCallList(13);
    glPopMatrix();
    // Tv 1 Reception
    glPushMatrix();
    glTranslated(0, FLOOR_TOP + 4, 9.5);
    glCallList(17);
    glPopMatrix();

    glPopMatrix();

    //back to the center coodinates 

    // treadmills
    for (int i = -3; i <= 0; ++i) {
        glPushMatrix();
        glTranslated(i * 4, FLOOR_TOP, 16);
        glRotated(180.0, 0.0, 1.0, 0.0);

        glCallList(14);
        for (int i = 0; i < 6; i++)
        {
            glColor3ub(190, 190, 190);
            glPushMatrix();
            glTranslated(0.0f, 0.51f, -1.55f + i * 0.53f + beltPos);
            glScaled(1.2f, 0.02f, 0.1f);
            glutSolidCube(1);
            glColor3ub(95, 95, 95);
            glutWireCube(1);
            glPopMatrix();
        }
        glPopMatrix();
    }

    // bikes 

    for (int i = 0; i <= 3; ++i) {
        glPushMatrix();
        glTranslated(4 + 4 * i, FLOOR_TOP, 16);
        glRotated(180.0, 0.0, 1.0, 0.0);

        drawBike(crankAngle);

        glPopMatrix();
    }

    // Tv 2 Gym
    glPushMatrix();
    glTranslated(29, FLOOR_TOP + 4, -17);
    glRotated(90, 0, 1, 0);
    glCallList(17);
    glPopMatrix();
    // barbel on the floor
    glPushMatrix();
    glTranslated(27, FLOOR_TOP, 14.5);
    glRotated(90, 0, 1, 0);
    glCallList(18);
    glPopMatrix();
    // flat Bench press
    glPushMatrix();
    glTranslated(27, FLOOR_TOP, 7);
    glRotated(270, 0, 1, 0);
    glCallList(19);
    glPopMatrix();
    // incline Bench press
    glPushMatrix();
    glTranslated(27, FLOOR_TOP, 0);
    glRotated(270, 0, 1, 0);
    glCallList(31);
    glPopMatrix();
    // warm up dumbell rack
    glPushMatrix();
    glTranslated(-28, FLOOR_TOP, -14);
    glRotated(90, 0, 1, 0);
    glCallList(21);
    for (int i = 0; i < 6; i++)
    {
        glPushMatrix();
        glTranslated(-2.1f + i * 0.84f, 0.75f, -0.22f);
        glCallList(20);
        glTranslated(0, 1, 0);
        glCallList(20);
        glPopMatrix();
    }
    glPopMatrix();

    // training dumbbell rack: middle of the -Z wall, facing into the gym
    glPushMatrix();
    glTranslated(-12, FLOOR_TOP, -18.5);
    glCallList(32);
    glPopMatrix();

    // 2 cable machines: the weights go up while the handle goes down
    double lift = 0.6 - 0.6 * cos(liftAngle);
    double stackTop = 1.5 + lift;
    double handle = 3.2 - lift;

    // Adjust these in your display/keyboard handler (or constants) to match the two toruses in list 22
    // Tip: if the two toruses are spaced along X instead of Z in list 22, set pulleysAlongX = true.
    static bool   pulleysAlongX = false;
    static double pulleyY = 5;   // lower than 4.6 so cables reach the torus centers
    static double weightAxis = -0.35;  // coordinate of the weight-side torus along the span axis
    static double handleAxis = -0.95;  // coordinate of the handle-side torus along the span axis
    static double lateralAxis = 0.0;    // perpendicular offset if toruses are shifted off-center
    static double cableRadius = 0.022;

    struct CableMachineSpec {
        double x;
        double z;
        double rotY;
    };

    CableMachineSpec cableMachines[] = {
        { -5.0,  0.0,  90.0 },
        { -20.0, 0.0, 270.0 }
    };

    auto drawCableSegment = [](double x1, double y1, double z1,
        double x2, double y2, double z2,
        double radius)
        {
            double dx = x2 - x1;
            double dy = y2 - y1;
            double dz = z2 - z1;
            double length = sqrt(dx * dx + dy * dy + dz * dz);
            if (length < 1e-5) return;

            // Orient a unit cube's +X axis along (dx, dy, dz) using a clean orthonormal basis
            double fx = dx / length, fy = dy / length, fz = dz / length;
            double ux = 0.0, uy = 1.0, uz = 0.0;
            if (fabs(fy) > 0.99) { ux = 1.0; uy = 0.0; uz = 0.0; }

            // right = normalize(cross(forward, up))
            double rx = fy * uz - fz * uy;
            double ry = fz * ux - fx * uz;
            double rz = fx * uy - fy * ux;
            double rLen = sqrt(rx * rx + ry * ry + rz * rz);
            rx /= rLen; ry /= rLen; rz /= rLen;

            // trueUp = cross(right, forward)
            double tux = ry * fz - rz * fy;
            double tuy = rz * fx - rx * fz;
            double tuz = rx * fy - ry * fx;

            double m[16] = {
                rx,  ry,  rz,  0.0,
                tux, tuy, tuz, 0.0,
                fx,  fy,  fz,  0.0,
                (x1 + x2) * 0.5, (y1 + y2) * 0.5, (z1 + z2) * 0.5, 1.0
            };

            glColor3ub(20, 20, 20);
            glPushMatrix();
            glMultMatrixd(m);
            glScaled(radius * 2.0, radius * 2.0, length);
            glutSolidCube(1);
            glColor3ub(10, 10, 10);
            glutWireCube(1);
            glPopMatrix();
        };

    for (int c = 0; c < 2; c++)
    {
        glPushMatrix();
        glTranslated(cableMachines[c].x, FLOOR_TOP, cableMachines[c].z);
        glRotated(cableMachines[c].rotY, 0, 1, 0);
        glCallList(22);

        double wx = pulleysAlongX ? weightAxis : lateralAxis;
        double wz = pulleysAlongX ? lateralAxis : weightAxis;
        double hx = pulleysAlongX ? handleAxis : lateralAxis;
        double hz = pulleysAlongX ? lateralAxis : handleAxis;

        // Weight stack plates
        for (int i = 0; i < 5; i++)
        {
            glColor3ub(50, 50, 55);
            glPushMatrix();
            glTranslated(wx, 0.42 + i * 0.24 + lift, wz);
            glScaled(1.4, 0.21, 0.7);
            glutSolidCube(1);
            glColor3ub(25, 25, 27);
            glutWireCube(1);
            glPopMatrix();
        }

        // 1. Vertical cable from weight stack straight into torus 1 center
        drawCableSegment(wx, stackTop, wz,
            wx, pulleyY, wz,
            cableRadius);

        // 2. Continuous cable passing through torus 1 and torus 2 centers
        drawCableSegment(wx, pulleyY, wz,
            hx, pulleyY, hz,
            cableRadius);

        // 3. Vertical cable from torus 2 center straight down to handle
        drawCableSegment(hx, pulleyY, hz,
            hx, handle, hz,
            cableRadius);

        // Handle bar
        glColor3ub(190, 190, 200);
        glPushMatrix();
        glTranslated(hx, handle, hz);
        glScaled(1.2, 0.12, 0.12);
        glutSolidCube(1);
        glColor3ub(95, 95, 100);
        glutWireCube(1);
        glPopMatrix();
        glTranslated(-10, FLOOR_TOP, -10);
        glRotated(180, 0, 1, 0);

        glPopMatrix();
    }


    // connect high edges + pull-up bar assembly
    const float spanCenterX = -12.5f;
    const float spanLength = 15.0f;
    const float topY = FLOOR_TOP + 5.3f;
    const float railZ = 1.4f;

    // left & right overhead crossbeams (matching frame uprights)
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslated(spanCenterX, topY, side * railZ);
        glScaled(spanLength, 0.25f, 0.25f);
        glColor3ub(200, 40, 40);
        glutSolidCube(1);
        glColor3ub(100, 20, 20);
        glutWireCube(1);
        glPopMatrix();
    }
    // mirrors 
    glPushMatrix();
    glTranslated(-22, FLOOR_TOP+2.5, -19.5);
    glRotated(180, 0, 1, 0);
    glCallList(23);
    glPopMatrix();

    glPushMatrix();
    glTranslated(-10, FLOOR_TOP + 2.5, -19.5);
    glRotated(180, 0, 1, 0);
    glCallList(23);
    glPopMatrix();

    glPushMatrix();
    glTranslated(29.5, FLOOR_TOP + 2.5, 13);
    glRotated(90, 0, 1, 0);
    glCallList(23);
    glPopMatrix();

    glPushMatrix();
    glTranslated(29.5, FLOOR_TOP + 2.5,1);
    glRotated(90, 0, 1, 0);
    glCallList(23);
    glPopMatrix();

    

    glPopMatrix();

    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslated(-25 + (i + 1) * 5, FLOOR_TOP, -10);
        glRotated(180, 0, 1, 0);

        if (i < 2) {
            glCallList(34);
        }
        else {
            
            glPushMatrix();
            glCallList(33);
            glPopMatrix();
        }

        glPopMatrix();
    }


    
    


    // ================= Omar: street lamps and trees =================
    // the sidewalks are at x = -58.5 and x = -41.5, their top is FLOOR_TOP + 0.5

    // lampposts on both sides
    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
        glTranslated(-41.5, FLOOR_TOP + 0.5, -32 + i * 20);
        glCallList(51);
        glPopMatrix();

        glPushMatrix();
        glTranslated(-58.5, FLOOR_TOP + 0.5, -32 + i * 20);
        glCallList(51);
        glPopMatrix();
    }

    // trees between the lamps: pine, round, pine, round
    for (int i = 0; i < 4; i++)
    {
        int tree = 52;
        if (i % 2 == 1)
            tree = 53;

        glPushMatrix();
        glTranslated(-41.5, FLOOR_TOP + 0.5, -12 + i * 14);
        glCallList(tree);
        glPopMatrix();

        glPushMatrix();
        glTranslated(-58.5, FLOOR_TOP + 0.5, -34 + i * 20);
        glCallList(tree);
        glPopMatrix();
    }

    // ================= Omar: stretching corner =================
    // To MOVE an object change its glTranslated(x, y, z):
    //   x = left / right,  z = front / back,  y stays FLOOR_TOP

    // 4 mats
    glPushMatrix();
    glTranslated(-26, FLOOR_TOP, 12);   // mat 1
    glCallList(44);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-23, FLOOR_TOP, 12);   // mat 2
    glCallList(44);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-20, FLOOR_TOP, 12);   // mat 3
    glCallList(44);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-17, FLOOR_TOP, 12);   // mat 4
    glCallList(44);
    glPopMatrix();

    // 3 exercise balls
    glPushMatrix();
    glTranslated(-28, FLOOR_TOP, 4);    // ball 1
    glCallList(45);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-28, FLOOR_TOP, 6);    // ball 2
    glCallList(45);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-28, FLOOR_TOP, 8);    // ball 3
    glCallList(45);
    glPopMatrix();

    // stand with rolled mats
    glPushMatrix();
    glTranslated(-22, FLOOR_TOP, 18.5);
    glCallList(46);
    glPopMatrix();

    // 2 foam rollers
    glPushMatrix();
    glTranslated(-24, FLOOR_TOP, 7);    // roller 1
    glCallList(47);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-21, FLOOR_TOP, 7);    // roller 2
    glCallList(47);
    glPopMatrix();

    // punching bag: move to the ceiling hook, turn by bagAngle, then draw
    glPushMatrix();
    glTranslated(-16, FLOOR_TOP + WALL_H, 4);
    glRotated(bagAngle, 0, 0, 1);
    glCallList(50);
    glPopMatrix();


    drawGlass();                             // keep this last

    glutSwapBuffers();
}

void ReSizeGLScene(int w, int h)
{
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / h, 0.5, 300.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 27:                                  // ESC
        gluDeleteQuadric(quad);
        exit(0);
        break;

    case 'w':                                 // go in
        if (useCamera) { Ex += cosf(th); Ez += sinf(th); }
        else if (dist > 5.0f) dist -= 1.0f;
        break;
    case 's':                                 // go out
        if (useCamera) { Ex -= cosf(th); Ez -= sinf(th); }
        else if (dist < 150.0f) dist += 1.0f;
        break;
    case 'a':                                 // rotate
        if (useCamera) th += 0.05f;
        else rotY -= 3.0f;
        break;
    case 'd':
        if (useCamera) th -= 0.05f;
        else rotY += 3.0f;
        break;
    case 'q': if (rotX < 90.0f)  rotX += 3.0f; break;   // tilt
    case 'e': if (rotX > -90.0f) rotX -= 3.0f; break;

    case 'c': showCeiling = !showCeiling; break;
    case 'v': useCamera = !useCamera; break;
    case 'x': showAxes = !showAxes; break;
    case 'p':
    case ' ': isSpinning = !isSpinning; break;

    case 'r':                                 // reset
        rotX = 40.0f; rotY = 0.0f; dist = 90.0f;
        Ex = -26.0f; Ey = 4.0f; Ez = -18.0f; th = 0.0f;
        spinAngle = 0.0f;
        break;
    }
    glutPostRedisplay();
}

// arrow keys: walk and turn, walls are solid
void Special(int key, int x, int y)
{
    float nx = Ex, nz = Ez;   // the next position

    switch (key)
    {
    case GLUT_KEY_LEFT:
        th += 0.05f;
        break;
    case GLUT_KEY_RIGHT:
        th -= 0.05f;
        break;
    case GLUT_KEY_UP:
        nx = Ex + 0.8f * cos(th);
        nz = Ez + 0.8f * sin(th);
        break;
    case GLUT_KEY_DOWN:
        nx = Ex - 0.8f * cos(th);
        nz = Ez - 0.8f * sin(th);
        break;
    default:
        break;
    }

    // is the next position inside a wall?  0 = no, 1 = yes
    int blocked = 0;

    // gym: front wall, left wall, back wall
    if (nz > 19.15 && nz < 20.35 && nx > -30.4 && nx < 30.4)     blocked = 1;
    if (nx > -30.35 && nx < -29.15 && nz > -19.9 && nz < 19.9)   blocked = 1;
    if (nz > -20.35 && nz < -19.15 && nx > -30.4 && nx < 30.4)   blocked = 1;

    // gym door wall: the door is from z = -13 to -9
    if (nx > 29.15 && nx < 30.35 && nz > -19.9 && nz < 19.9)
    {
        if (nz <= -12.6 || nz >= -9.4)   blocked = 1;
    }

    // corridor side wall
    if (nz > -26.35 && nz < -25.15 && nx > -30.4 && nx < 50.4)   blocked = 1;

    // building entrance wall: the door is from z = -25 to -21
    if (nx > -30.35 && nx < -29.15 && nz > -25.9 && nz < -19.6)
    {
        if (nz <= -24.6 || nz >= -21.4)   blocked = 1;
    }

    // reception: far wall and side wall
    if (nx > 49.15 && nx < 50.35 && nz > -25.9 && nz < -5.6)     blocked = 1;
    if (nz > -6.85 && nz < -5.65 && nx > 29.6 && nx < 49.9)      blocked = 1;

    if (blocked == 0)
    {
        Ex = nx;
        Ez = nz;
    }
    glutPostRedisplay();
}

void timer(int value)
{
    if (isSpinning)
    {
        spinAngle = fmodf(spinAngle + spinSpeed, 360.0f);
        // belt 
        beltPos += 0.05;
        if (beltPos >= 0.53)
            beltPos -= 0.53;

        // bike pedals
        crankAngle -= 3;
        if (crankAngle <= -360)
            crankAngle += 360;
        // cable machine
        liftAngle += 0.03;
        if (liftAngle >= 6.28)
            liftAngle -= 6.28;
        // punching bag (Omar): change the angle, turn back at 12 degrees
        bagAngle += bagStep;
        if (bagAngle > 12 || bagAngle < -12)
            bagStep = -bagStep;
        glutPostRedisplay();
    }
    glutTimerFunc(TIMER_MS, timer, 0);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 800);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("3D Gym");

    InitGL();

    glutReshapeFunc(ReSizeGLScene);
    glutDisplayFunc(DrawGLScene);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(Special);
    glutTimerFunc(TIMER_MS, timer, 0);

    glutMainLoop();
    return 0;
}