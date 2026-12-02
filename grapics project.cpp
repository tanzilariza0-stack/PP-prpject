// Space Shooter - C++ + OpenGL + GLUT (single file)
//
// Compile:
//   Linux  : g++ main.cpp -o shooter -lGL -lGLU -lglut
//   Windows: g++ main.cpp -o shooter -lfreeglut -lopengl32 -lglu32   (MinGW + freeglut)
//   macOS  : g++ main.cpp -o shooter -framework OpenGL -framework GLUT
//
// Controls: A/D or Left/Right = move, SPACE = fire (and start/restart), R = restart, ESC = quit

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

const int W = 800, H = 600;

struct Obj { float x, y, w, h, vy; bool dead = false; };   // x,y = center

struct Star { float x, y, s; };

Obj player;
std::vector<Obj> bullets, enemies;
std::vector<Star> stars;
bool keys[256] = {false}, leftKey = false, rightKey = false;
bool started = false, gameOver = false;
int score = 0, lives = 3;
float spawnTimer = 1.0f, fireTimer = 0.0f, flash = 0.0f;
int lastTime = 0;

float frand() { return rand() / (float)RAND_MAX; }

bool hit(const Obj& a, const Obj& b) {
    return fabsf(a.x - b.x) * 2 < a.w + b.w && fabsf(a.y - b.y) * 2 < a.h + b.h;
}

void resetGame() {
    player = {W / 2.0f, 50, 40, 24, 0};
    bullets.clear();
    enemies.clear();
    score = 0; lives = 3;
    spawnTimer = 1.0f; fireTimer = 0; flash = 0;
    gameOver = false;
}

// ---------- drawing helpers ----------
void rect(float cx, float cy, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(cx - w / 2, cy - h / 2); glVertex2f(cx + w / 2, cy - h / 2);
    glVertex2f(cx + w / 2, cy + h / 2); glVertex2f(cx - w / 2, cy + h / 2);
    glEnd();
}

void text(float x, float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (; *s; s++) glutBitmapCharacter(font, *s);
}

void centeredText(float y, const char* s, void* font = GLUT_BITMAP_TIMES_ROMAN_24) {
    int w = 0;
    for (const char* c = s; *c; c++) w += glutBitmapWidth(font, *c);
    text((W - w) / 2.0f, y, s, font);
}

// ---------- game logic ----------
void update(float dt) {
    for (auto& s : stars) { s.y -= s.s * 40 * dt; if (s.y < 0) { s.y = H; s.x = frand() * W; } }
    if (!started || gameOver) return;

    float move = 0;
    if (keys['a'] || leftKey) move -= 1;
    if (keys['d'] || rightKey) move += 1;
    player.x = std::max(player.w / 2, std::min(W - player.w / 2, player.x + move * 420 * dt));

    fireTimer -= dt;
    if (keys[' '] && fireTimer <= 0) {
        bullets.push_back({player.x, player.y + 20, 5, 16, 650});
        fireTimer = 0.2f;
    }
    for (auto& b : bullets) { b.y += b.vy * dt; if (b.y > H + 20) b.dead = true; }

    spawnTimer -= dt;
    if (spawnTimer <= 0) {
        enemies.push_back({20 + frand() * (W - 40), H + 20.0f, 34, 26, 90 + std::min(score, 400) * 0.5f});
        spawnTimer = std::max(0.3f, 1.1f - score / 450.0f);
    }

    for (auto& e : enemies) {
        e.y -= e.vy * dt;
        for (auto& b : bullets)
            if (!e.dead && !b.dead && hit(e, b)) { e.dead = b.dead = true; score += 10; }
        if (!e.dead && hit(e, player)) { e.dead = true; lives--; flash = 0.25f; }
        else if (!e.dead && e.y < -20) { e.dead = true; lives--; flash = 0.25f; }
    }
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Obj& o) { return o.dead; }), enemies.end());
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(), [](const Obj& o) { return o.dead; }), bullets.end());

    flash = std::max(0.0f, flash - dt);
    if (lives <= 0) gameOver = true;
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(0.8f, 0.8f, 0.9f);
    for (auto& s : stars) rect(s.x, s.y, s.s, s.s);

    glColor3f(1, 0.9f, 0.2f);
    for (auto& b : bullets) rect(b.x, b.y, b.w, b.h);

    for (auto& e : enemies) {
        glColor3f(0.95f, 0.3f, 0.25f); rect(e.x, e.y, e.w, e.h);
        glColor3f(1, 1, 1); rect(e.x - 8, e.y, 6, 6); rect(e.x + 8, e.y, 6, 6);
    }

    // player ship
    if (flash > 0) glColor3f(1, 0.4f, 0.4f); else glColor3f(0.3f, 0.85f, 1);
    rect(player.x, player.y, 12, 30);
    rect(player.x, player.y - 6, 40, 10);
    glColor3f(1, 1, 1); rect(player.x, player.y + 6, 6, 8);

    // HUD
    char buf[64];
    glColor3f(1, 1, 1);
    snprintf(buf, sizeof buf, "Score: %d", score); text(10, H - 25, buf);
    snprintf(buf, sizeof buf, "Life: %d", std::max(lives, 0)); text(W - 90, H - 25, buf);

    if (!started) {
        centeredText(H / 2 + 20, "SPACE SHOOTER");
        centeredText(H / 2 - 20, "Press SPACE to start", GLUT_BITMAP_HELVETICA_18);
    } else if (gameOver) {
        glColor3f(1, 0.3f, 0.3f);
        centeredText(H / 2 + 20, "GAME OVER");
        glColor3f(1, 1, 1);
        snprintf(buf, sizeof buf, "Score: %d  -  press R to restart", score);
        centeredText(H / 2 - 20, buf, GLUT_BITMAP_HELVETICA_18);
    }

    glutSwapBuffers();
}

void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = std::min((now - lastTime) / 1000.0f, 0.033f);
    lastTime = now;
    update(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ---------- input ----------
void keyDown(unsigned char k, int, int) {
    if (k == 27) exit(0);
    if (k >= 'A' && k <= 'Z') k += 32;           // treat caps as lowercase
    keys[k] = true;
    if (k == ' ' && !started) started = true;
    if (k == 'r') { resetGame(); started = true; }
}
void keyUp(unsigned char k, int, int) {
    if (k >= 'A' && k <= 'Z') k += 32;
    keys[k] = false;
}
void specialDown(int k, int, int) { if (k == GLUT_KEY_LEFT) leftKey = true; if (k == GLUT_KEY_RIGHT) rightKey = true; }
void specialUp(int k, int, int)   { if (k == GLUT_KEY_LEFT) leftKey = false; if (k == GLUT_KEY_RIGHT) rightKey = false; }

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(W, H);
    glutCreateWindow("Space Shooter - GLUT");

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, W, 0, H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.02f, 0.02f, 0.05f, 1);

    for (int i = 0; i < 60; i++) stars.push_back({frand() * W, frand() * H, frand() * 2 + 1});
    resetGame();

    glutIgnoreKeyRepeat(1);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);

    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
