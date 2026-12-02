#include <GL/glut.h>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <cstdio>

// Window dimensions
const int WIN_WIDTH = 800;
const int WIN_HEIGHT = 600;

// Game state
enum GameState { MENU, PLAYING, GAME_OVER };
GameState currentState = MENU;

// Player properties
float playerX = 400.0f;
float playerY = 80.0f;
float playerSpeed = 7.0f;
int playerHealth = 100;
int score = 0;
int highScore = 0;

// Input states for smooth multi-key movement
bool keyLeft = false, keyRight = false, keyUp = false, keyDown = false;

// Entities
struct Bullet {
    float x, y;
    float speed;
    bool active;
};

struct Enemy {
    float x, y;
    float speed;
    float size;
    int type; // 0 = Scout (fast), 1 = Heavy (wide)
    bool active;
};

struct Star {
    float x, y;
    float speed;
    float size;
};

struct Explosion {
    float x, y;
    float radius;
    float maxRadius;
    float alpha;
    bool active;
};

std::vector<Bullet> bullets;
std::vector<Enemy> enemies;
std::vector<Star> stars;
std::vector<Explosion> explosions;

int enemySpawnTimer = 0;
int shootCooldown = 0;

// Helper function to render bitmap text
void drawText(float x, float y, const std::string& text, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(font, c);
    }
}

// Initialize background stars
void initStars() {
    stars.clear();
    for (int i = 0; i < 80; i++) {
        Star s;
        s.x = static_cast<float>(rand() % WIN_WIDTH);
        s.y = static_cast<float>(rand() % WIN_HEIGHT);
        s.speed = 1.0f + static_cast<float>(rand() % 4);
        s.size = (s.speed > 3.0f) ? 2.5f : 1.5f;
        stars.push_back(s);
    }
}

// Reset game variables for a new session
void resetGame() {
    playerX = WIN_WIDTH / 2.0f;
    playerY = 80.0f;
    playerHealth = 100;
    score = 0;
    bullets.clear();
    enemies.clear();
    explosions.clear();
    enemySpawnTimer = 0;
    shootCooldown = 0;
    currentState = PLAYING;
}

// Draw the Player's Fighter Jet using OpenGL Primitives
void drawPlayer(float x, float y) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);

    // Engine afterburner flame (flickering effect)
    float flameLength = 15.0f + (rand() % 10);
    glBegin(GL_TRIANGLES);
        glColor3f(1.0f, 0.4f, 0.0f);
        glVertex2f(-8.0f, -25.0f);
        glVertex2f(8.0f, -25.0f);
        glColor3f(1.0f, 0.9f, 0.2f);
        glVertex2f(0.0f, -25.0f - flameLength);
    glEnd();

    // Main swept wings
    glColor3f(0.2f, 0.5f, 0.85f);
    glBegin(GL_TRIANGLES);
        // Left wing
        glVertex2f(-5.0f, 10.0f);
        glVertex2f(-38.0f, -15.0f);
        glVertex2f(-5.0f, -18.0f);
        // Right wing
        glVertex2f(5.0f, 10.0f);
        glVertex2f(38.0f, -15.0f);
        glVertex2f(5.0f, -18.0f);
    glEnd();

    // Tail stabilizers
    glColor3f(0.15f, 0.35f, 0.65f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-4.0f, -15.0f);
        glVertex2f(-18.0f, -26.0f);
        glVertex2f(-4.0f, -25.0f);

        glVertex2f(4.0f, -15.0f);
        glVertex2f(18.0f, -26.0f);
        glVertex2f(4.0f, -25.0f);
    glEnd();

    // Fuselage (Main Body)
    glColor3f(0.75f, 0.82f, 0.9f);
    glBegin(GL_POLYGON);
        glVertex2f(0.0f, 32.0f);    // Nose cone
        glVertex2f(8.0f, 12.0f);
        glVertex2f(8.0f, -25.0f);
        glVertex2f(-8.0f, -25.0f);
        glVertex2f(-8.0f, 12.0f);
    glEnd();

    // Cockpit canopy
    glColor3f(0.1f, 0.9f, 0.95f);
    glBegin(GL_POLYGON);
        glVertex2f(0.0f, 16.0f);
        glVertex2f(4.5f, 6.0f);
        glVertex2f(3.5f, -6.0f);
        glVertex2f(-3.5f, -6.0f);
        glVertex2f(-4.5f, 6.0f);
    glEnd();

    // Wingtip missile pods
    glColor3f(0.9f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
        glVertex2f(-39.0f, -10.0f); glVertex2f(-36.0f, -10.0f);
        glVertex2f(-36.0f, -18.0f); glVertex2f(-39.0f, -18.0f);

        glVertex2f(36.0f, -10.0f); glVertex2f(39.0f, -10.0f);
        glVertex2f(39.0f, -18.0f); glVertex2f(36.0f, -18.0f);
    glEnd();

    glPopMatrix();
}

// Draw Enemy Fighter Planes
void drawEnemy(const Enemy& e) {
    glPushMatrix();
    glTranslatef(e.x, e.y, 0.0f);

    if (e.type == 0) {
        // Fast Interceptor (Red/Crimson)
        glColor3f(0.85f, 0.15f, 0.2f);
        glBegin(GL_TRIANGLES);
            glVertex2f(0.0f, -22.0f); // Nose pointing down
            glVertex2f(-24.0f, 14.0f);
            glVertex2f(24.0f, 14.0f);
        glEnd();

        glColor3f(0.3f, 0.05f, 0.05f);
        glBegin(GL_TRIANGLES);
            glVertex2f(0.0f, -10.0f);
            glVertex2f(-8.0f, 6.0f);
            glVertex2f(8.0f, 6.0f);
        glEnd();
    } else {
        // Heavy Bomber (Purple/Orange)
        glColor3f(0.55f, 0.2f, 0.7f);
        glBegin(GL_POLYGON);
            glVertex2f(0.0f, -26.0f);
            glVertex2f(32.0f, -4.0f);
            glVertex2f(26.0f, 20.0f);
            glVertex2f(-26.0f, 20.0f);
            glVertex2f(-32.0f, -4.0f);
        glEnd();

        glColor3f(1.0f, 0.6f, 0.0f);
        glBegin(GL_QUADS);
            glVertex2f(-10.0f, -8.0f); glVertex2f(10.0f, -8.0f);
            glVertex2f(8.0f, 8.0f);    glVertex2f(-8.0f, 8.0f);
        glEnd();
    }

    glPopMatrix();
}

// Draw Laser Bullets
void drawBullets() {
    for (const auto& b : bullets) {
        if (!b.active) continue;
        glColor3f(1.0f, 0.95f, 0.2f);
        glBegin(GL_QUADS);
            glVertex2f(b.x - 2.5f, b.y);
            glVertex2f(b.x + 2.5f, b.y);
            glVertex2f(b.x + 2.5f, b.y + 14.0f);
            glVertex2f(b.x - 2.5f, b.y + 14.0f);
        glEnd();
    }
}

// Draw Expanding Explosion Rings
void drawExplosions() {
    for (const auto& ex : explosions) {
        if (!ex.active) continue;
        glColor4f(1.0f, 0.5f, 0.1f, ex.alpha);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 24; i++) {
            float theta = 2.0f * 3.1415926f * float(i) / 24.0f;
            float dx = ex.radius * cosf(theta);
            float dy = ex.radius * sinf(theta);
            glVertex2f(ex.x + dx, ex.y + dy);
        }
        glEnd();
        glLineWidth(1.0f);
    }
}

// Draw Heads-Up Display (Score & Health Bar)
void drawHUD() {
    // Score text
    glColor3f(1.0f, 1.0f, 1.0f);
    char scoreStr[64];
    sprintf(scoreStr, "SCORE: %d   HIGH SCORE: %d", score, highScore);
    drawText(20, WIN_HEIGHT - 30, scoreStr);

    // Health Bar Outline
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(WIN_WIDTH - 220, WIN_HEIGHT - 30, "HP:");
    glBegin(GL_LINE_LOOP);
        glVertex2f(WIN_WIDTH - 180, WIN_HEIGHT - 33);
        glVertex2f(WIN_WIDTH - 30, WIN_HEIGHT - 33);
        glVertex2f(WIN_WIDTH - 30, WIN_HEIGHT - 17);
        glVertex2f(WIN_WIDTH - 180, WIN_HEIGHT - 17);
    glEnd();

    // Health Bar Fill
    float healthWidth = (playerHealth / 100.0f) * 146.0f;
    if (playerHealth > 50) glColor3f(0.2f, 0.9f, 0.3f);
    else if (playerHealth > 25) glColor3f(1.0f, 0.8f, 0.0f);
    else glColor3f(0.9f, 0.2f, 0.2f);

    if (playerHealth > 0) {
        glBegin(GL_QUADS);
            glVertex2f(WIN_WIDTH - 178, WIN_HEIGHT - 31);
            glVertex2f(WIN_WIDTH - 178 + healthWidth, WIN_HEIGHT - 31);
            glVertex2f(WIN_WIDTH - 178 + healthWidth, WIN_HEIGHT - 19);
            glVertex2f(WIN_WIDTH - 178, WIN_HEIGHT - 19);
        glEnd();
    }
}

// Main Display Callback
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // 1. Draw Parallax Starfield
    for (const auto& s : stars) {
        glPointSize(s.size);
        glColor3f(0.8f, 0.85f, 1.0f);
        glBegin(GL_POINTS);
            glVertex2f(s.x, s.y);
        glEnd();
    }

    if (currentState == MENU) {
        drawPlayer(WIN_WIDTH / 2.0f, 220.0f);
        glColor3f(0.2f, 0.8f, 1.0f);
        drawText(WIN_WIDTH / 2.0f - 125, 420, "SKY STRIKER: 2D FIGHTER", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1.0f, 1.0f, 1.0f);
        drawText(WIN_WIDTH / 2.0f - 115, 360, "Press ENTER to Launch");
        drawText(WIN_WIDTH / 2.0f - 140, 320, "Controls: Arrow Keys / WASD to Move");
        drawText(WIN_WIDTH / 2.0f - 95, 290, "SPACEBAR to Fire");
    }
    else if (currentState == PLAYING) {
        drawBullets();
        for (const auto& e : enemies) {
            if (e.active) drawEnemy(e);
        }
        drawPlayer(playerX, playerY);
        drawExplosions();
        drawHUD();
    }
    else if (currentState == GAME_OVER) {
        drawExplosions();
        drawHUD();
        glColor3f(1.0f, 0.25f, 0.25f);
        drawText(WIN_WIDTH / 2.0f - 75, 340, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1.0f, 1.0f, 1.0f);
        char finalScore[64];
        sprintf(finalScore, "Final Score: %d", score);
        drawText(WIN_WIDTH / 2.0f - 65, 300, finalScore);
        drawText(WIN_WIDTH / 2.0f - 115, 260, "Press 'R' to Play Again");
    }

    glutSwapBuffers();
}

// Spawn a new explosion effect
void triggerExplosion(float x, float y, float maxRad) {
    Explosion ex = { x, y, 5.0f, maxRad, 1.0f, true };
    explosions.push_back(ex);
}

// Game Logic Update Loop (~60 FPS)
void update(int value) {
    // Animate stars in all states
    for (auto& s : stars) {
        s.y -= s.speed;
        if (s.y < 0) {
            s.y = WIN_HEIGHT;
            s.x = static_cast<float>(rand() % WIN_WIDTH);
        }
    }

    if (currentState == PLAYING) {
        // Smooth Player Movement
        if (keyLeft && playerX > 45.0f) playerX -= playerSpeed;
        if (keyRight && playerX < WIN_WIDTH - 45.0f) playerX += playerSpeed;
        if (keyUp && playerY < WIN_HEIGHT - 50.0f) playerY += playerSpeed;
        if (keyDown && playerY > 40.0f) playerY -= playerSpeed;

        if (shootCooldown > 0) shootCooldown--;

        // Update Bullets
        for (auto& b : bullets) {
            if (!b.active) continue;
            b.y += b.speed;
            if (b.y > WIN_HEIGHT) b.active = false;
        }

        // Spawn Enemies
        enemySpawnTimer++;
        int spawnRate = (score > 500) ? 35 : 55;
        if (enemySpawnTimer >= spawnRate) {
            Enemy e;
            e.x = 50.0f + static_cast<float>(rand() % (WIN_WIDTH - 100));
            e.y = WIN_HEIGHT + 30.0f;
            e.type = rand() % 2;
            e.speed = (e.type == 0) ? 4.5f : 2.5f;
            e.size = (e.type == 0) ? 22.0f : 30.0f;
            e.active = true;
            enemies.push_back(e);
            enemySpawnTimer = 0;
        }

        // Update Enemies & Check Collisions
        for (auto& e : enemies) {
            if (!e.active) continue;
            e.y -= e.speed;

            // Off-screen check
            if (e.y < -30.0f) {
                e.active = false;
                continue;
            }

            // Bullet-to-Enemy Collision (AABB)
            for (auto& b : bullets) {
                if (!b.active) continue;
                if (fabs(b.x - e.x) < e.size && fabs(b.y - e.y) < e.size) {
                    b.active = false;
                    e.active = false;
                    score += (e.type == 0) ? 10 : 25;
                    if (score > highScore) highScore = score;
                    triggerExplosion(e.x, e.y, 40.0f);
                    break;
                }
            }

            // Player-to-Enemy Collision
            if (e.active && fabs(playerX - e.x) < (e.size + 20.0f) && fabs(playerY - e.y) < (e.size + 20.0f)) {
                e.active = false;
                playerHealth -= 25;
                triggerExplosion(e.x, e.y, 50.0f);
                if (playerHealth <= 0) {
                    playerHealth = 0;
                    triggerExplosion(playerX, playerY, 80.0f);
                    currentState = GAME_OVER;
                }
            }
        }
    }

    // Update Explosions
    for (auto& ex : explosions) {
        if (!ex.active) continue;
        ex.radius += 2.5f;
        ex.alpha -= 0.05f;
        if (ex.radius >= ex.maxRadius || ex.alpha <= 0.0f) {
            ex.active = false;
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// Keyboard Input Handlers
void handleKeyDown(unsigned char key, int x, int y) {
    if (key == 13 && currentState == MENU) { // ENTER key
        resetGame();
    } else if ((key == 'r' || key == 'R') && currentState == GAME_OVER) {
        resetGame();
    } else if (key == ' ' && currentState == PLAYING && shootCooldown == 0) {
        // Fire dual wingtip cannons
        bullets.push_back({ playerX - 18.0f, playerY + 10.0f, 12.0f, true });
        bullets.push_back({ playerX + 18.0f, playerY + 10.0f, 12.0f, true });
        shootCooldown = 10;
    } else if (key == 'a' || key == 'A') keyLeft = true;
    else if (key == 'd' || key == 'D') keyRight = true;
    else if (key == 'w' || key == 'W') keyUp = true;
    else if (key == 's' || key == 'S') keyDown = true;
    else if (key == 27) exit(0); // ESC to quit
}

void handleKeyUp(unsigned char key, int x, int y) {
    if (key == 'a' || key == 'A') keyLeft = false;
    else if (key == 'd' || key == 'D') keyRight = false;
    else if (key == 'w' || key == 'W') keyUp = false;
    else if (key == 's' || key == 'S') keyDown = false;
}

void handleSpecialDown(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) keyLeft = true;
    else if (key == GLUT_KEY_RIGHT) keyRight = true;
    else if (key == GLUT_KEY_UP) keyUp = true;
    else if (key == GLUT_KEY_DOWN) keyDown = true;
}

void handleSpecialUp(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT) keyLeft = false;
    else if (key == GLUT_KEY_RIGHT) keyRight = false;
    else if (key == GLUT_KEY_UP) keyUp = false;
    else if (key == GLUT_KEY_DOWN) keyDown = false;
}

// OpenGL Initialization
void initOpenGL() {
    glClearColor(0.04f, 0.05f, 0.12f, 1.0f); // Deep night sky blue
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, WIN_WIDTH, 0.0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    srand(static_cast<unsigned int>(time(0)));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Sky Striker - OpenGL Fighter Plane Game");

    initOpenGL();
    initStars();

    glutDisplayFunc(display);
    glutKeyboardFunc(handleKeyDown);
    glutKeyboardUpFunc(handleKeyUp);
    glutSpecialFunc(handleSpecialDown);
    glutSpecialUpFunc(handleSpecialUp);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}
