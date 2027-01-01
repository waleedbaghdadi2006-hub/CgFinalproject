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
    { true,  -19.75f, -30.0f,  30.0f,  -20.0f,  26.0f, 2.0f, 6.5f, true  },  // -Z: view to corridor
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
bool  useCamera = false;
float Ex = 36.0f, Ey = 4.0f, Ez = -16.0f;   // starts outside the entrance
float th = 0.0f;                             // direction angle (0 = +X)

// Animation (for the moving objects later)
float spinAngle = 0.0f;
float spinSpeed = 1.5f;
bool  isSpinning = false;
const int TIMER_MS = 16;                     // ~60 FPS

bool showAxes = true;
GLUquadricObj* quad = NULL;                  // shared by all objects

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
    // console
    glColor3ub(40, 40, 45);
    glPushMatrix();
    glTranslated(0.0f, 2.8f, -1.65f);
    glScaled(1.8f, 0.6f, 0.2f);
    glutSolidCube(1);
    glColor3ub(20, 20, 22);
    glutWireCube(1);
    glPopMatrix();
    // console screen
    glColor3ub(90, 200, 160);
    glPushMatrix();
    glTranslated(0.0f, 2.8f, -1.53f);
    glScaled(0.9f, 0.4f, 0.04f);
    glutSolidCube(1);
    glColor3ub(45, 100, 80);
    glutWireCube(1);
    glPopMatrix();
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
        logoVertex(116 + 9.3f * cos(a), 185 + 9.3f * sin(a));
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
    if (showCeiling) drawCeiling();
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
    glRotated(90,0,1,0);
    glCallList(11);
    glPopMatrix();
    // cooler 
    glPushMatrix();
    glTranslated(8.7,FLOOR_TOP,-9);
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

    glPopMatrix();

    // Place your partner's objects here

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
        if (useCamera) { Ex += cos(th); Ez += sin(th); }
        else if (dist > 5.0f) dist -= 1.0f;
        break;
    case 's':                                 // go out
        if (useCamera) { Ex -= cos(th); Ez -= sin(th); }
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

void timer(int value)
{
    if (isSpinning)
    {
        spinAngle = fmod(spinAngle + spinSpeed, 360.0f);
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
    glutTimerFunc(TIMER_MS, timer, 0);

    glutMainLoop();
    return 0;
}