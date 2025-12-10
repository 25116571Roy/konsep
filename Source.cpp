#include <sl.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <string> 

/* general info
========singkatan
SC = screen

=======size
asteroid 48 x 48
enemy and player 64 63
fire 32 32
retryButton 128 64
gameOverSC
*/

// Struct for generic moving object
struct FallingObject {
    float x, y;
    float speed;
    bool active;
    bool isEnemy;

    // Enemy-specific fields
    float stopY;
    float patrolDir;      // +1 for right, -1 for left
    float patrolSpeed;
    float lastFireTime;   // Per-enemy fire cooldown
};

struct Bullet {
    float x, y;
    bool active;
    bool isEnemyBullet;  // true = enemy bullet, false = player bullet
};

//================Class
bool isColliding(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)
{
    // Check if the gap between them is too small (meaning they overlap)
    if (abs(x1 - x2) // jarak horizontal (x) benda 1 dan 2
        < (w1 + w2) / 2 // lebar benda 1 dan 2 ditambah terus di rata rata
                        // buat bikin hit box
        && abs(y1 - y2) < (h1 + h2) / 2)
    {
        return true; 
    }
    return false; // Safe
};

void DrawScore(int score, float x, float y, float size, const std::vector<int>& numberTextures) {
    std::string scoreStr = std::to_string(score); //pake std:: karena gak pake using namespace std
    float currentX = x;

    for (char c : scoreStr) {
        int digit = c - '0'; // Convert char '5' to int 5
        int texID = numberTextures[digit];

        slSprite(texID, currentX, y, size, size);
        currentX += size * 0.8f; // Move right for the next number
    }
}

int main() {
    slWindow(600, 800, "Space Ship", false);

    // Load textures
    int spaceship = slLoadTexture("spaceship.png");
    int background = slLoadTexture("background.jpg");
    int asteroidTex = slLoadTexture("asteroid.png");
    int playerFireTex = slLoadTexture("fire.png");      // Player bullet
    int enemyTex = slLoadTexture("enemy.png");
    int enemyFireTex = slLoadTexture("enemy_fire.png"); // Enemy bullet
    int gameOverSC = slLoadTexture("gameOverSC.png");
    int retryButton = slLoadTexture("retryButton.png");

    std::vector<int> numberTextures;
    for (int i = 0; i <= 9; i++) {
        // Keeps your naming: costumeNum000.png, costumeNum001.png...
        std::string path = "costumeNum00" + std::to_string(i) + ".png";
        numberTextures.push_back(slLoadTexture(path.c_str()));
    }

    int fontID = slLoadFont("Spicy Sale.ttf");
    // Load SFX
    int fireSFX = slLoadWAV("fireSFX.wav");

    // --- GAME VARIABLE
    float posX = 300.0f;
    float posY = 400.0f;
    int score = 0; // <--- NEW: Score variable added here

    std::vector<FallingObject> asteroids;
    std::vector<FallingObject> enemies;
    std::vector<Bullet> bullets;

    float lastAsteroidSpawn = 0.0f;
    float lastEnemySpawn = 0.0f;
    float lastPlayerFireTime = 0.0f;

    float baseAsteroidSpawnInterval = 2.0f;
    float asteroidSpeedBase = 100.0f;
    float gameStartTime = slGetTime();

    bool isGameOver = false; // Tracks if we are dead

    srand(static_cast<unsigned>(time(0)));

    while (!slShouldClose()) {
        float currentTime = slGetTime();
        float deltaTime = slGetDeltaTime();

        slSetBackColor(0, 0, 0);
        slSprite(background, 300, 400, 600, 800); // Always draw BG

        // ============================
        //      GAME OVER LOGIC
        // ============================
        if (isGameOver) {
            // Draw Game Over Image
            slSprite(gameOverSC, 300, 500, 400, 200);

            // Draw Retry Button (Center: 300,300 | Size: 128 64)
            slSprite(retryButton, 300, 300, 128, 64);

            // Draw Final Score (Optional: Show score on game over screen)
            DrawScore(score, 280, 400, 40, numberTextures); // <--- NEW
            slSetFont(fontID, 24); // Set the active font and size
            slSetTextAlign(SL_ALIGN_CENTER); // Optional: Center the text like Unity
            slText(300, 450, "GAME OVER");   // Draw simple string
            /* slText(300, 400, std::to_string(score).c_str()); */// Draw variable
             // Check for Click on Retry
            if (slGetMouseButton(SL_MOUSE_BUTTON_LEFT)) {
                int mx = slGetMouseX();
                int my = slGetMouseY();

                // Check collision with button box (Left:200, Right:400, Bot:260, Top:340)
                if (mx >= 200 && mx <= 400 && my >= 260 && my <= 340) {
                    // RESET GAME
                    isGameOver = false;
                    asteroids.clear();
                    enemies.clear();
                    bullets.clear();
                    posX = 300.0f;
                    posY = 400.0f;
                    score = 0; // <--- NEW: Reset score to 0
                    gameStartTime = currentTime; // Reset difficulty timer
                }
            }
        }
        // ============================
        //      NORMAL GAME LOGIC
        // ============================
        else {
            // --- Player Controls ---
            if (slGetKey(SL_KEY_RIGHT)) posX += 200 * deltaTime;
            if (slGetKey(SL_KEY_LEFT))  posX -= 200 * deltaTime;
            if (slGetKey(SL_KEY_UP))     posY += 200 * deltaTime;
            if (slGetKey(SL_KEY_DOWN))   posY -= 200 * deltaTime;

            posX = std::max(32.0f, std::min(568.0f, posX));
            posY = std::max(32.0f, std::min(768.0f, posY));

            // --- Shooting ---
            if (slGetKey(' ') && (currentTime - lastPlayerFireTime) >= 0.9f) {
                slSoundPlay(fireSFX);
                Bullet b;
                b.x = posX;
                b.y = posY + 30;
                b.active = true;
                b.isEnemyBullet = false;
                bullets.push_back(b);
                lastPlayerFireTime = currentTime;
            }

            // --- Update Bullets ---
            for (auto& bullet : bullets) {
                if (!bullet.active) continue;
                if (bullet.isEnemyBullet) {
                    bullet.y -= 200 * deltaTime; // Enemy bullets fall DOWN
                    if (bullet.y < -50) bullet.active = false;
                }
                else {
                    bullet.y += 300 * deltaTime; // Player bullets fly UP
                    if (bullet.y > 850) bullet.active = false;
                }
            }

            // --- Spawn Logic ---
            float elapsedTime = currentTime - gameStartTime;
            float asteroidSpawnInterval = baseAsteroidSpawnInterval / (1.0f + elapsedTime * 0.1f);
            float asteroidSpeed = asteroidSpeedBase * (1.0f + elapsedTime * 0.05f);

            // Spawn Asteroids
            if (currentTime - lastAsteroidSpawn >= asteroidSpawnInterval) {
                FallingObject ast;
                ast.x = static_cast<float>(rand() % 536 + 32);
                ast.y = 850;
                ast.speed = asteroidSpeed;
                ast.active = true;
                ast.isEnemy = false;
                asteroids.push_back(ast);
                lastAsteroidSpawn = currentTime;
            }

            // Spawn Enemies
            if (currentTime - lastEnemySpawn >= 3.0f) {
                FallingObject en;
                en.x = static_cast<float>(rand() % 536 + 32);
                en.y = 850;
                en.speed = 80.0f;
                en.active = true;
                en.isEnemy = true;
                en.stopY = static_cast<float>(rand() % 400 + 300); // Stop somewhere in middle
                en.patrolDir = (rand() % 2 == 0) ? 1.0f : -1.0f;
                en.patrolSpeed = 80.0f;
                en.lastFireTime = currentTime;
                enemies.push_back(en);
                lastEnemySpawn = currentTime;
            }

            // --- Update Asteroids ---
            for (auto& ast : asteroids) {
                if (!ast.active) continue;
                ast.y -= ast.speed * deltaTime;
                if (ast.y < -50) ast.active = false;
            }

            // --- Update Enemies ---
            for (auto& en : enemies) {
                if (!en.active) continue;

                if (en.y > en.stopY) {
                    en.y -= en.speed * deltaTime;
                }
                else {
                    en.x += en.patrolDir * en.patrolSpeed * deltaTime;
                    if (en.x <= 30) { en.x = 30; en.patrolDir = 1.0f; }
                    else if (en.x >= 570) { en.x = 570; en.patrolDir = -1.0f; }

                    if (currentTime - en.lastFireTime >= 1.5f) {
                        Bullet b;
                        b.x = en.x;
                        b.y = en.y - 20;
                        b.active = true;
                        b.isEnemyBullet = true;
                        bullets.push_back(b);
                        en.lastFireTime = currentTime;
                    }
                }
            }

            // ==========================================
            // COLLISION LOGIC
            // ==========================================

            // 1. Player vs Asteroids (GAME OVER)
            for (const auto& ast : asteroids) {
                if (ast.active && isColliding(posX, posY, 64, 63, ast.x, ast.y, 48, 48)) {
                    isGameOver = true;
                }
            }

            // 2. Player vs Enemy Bullets (GAME OVER)
            for (const auto& bullet : bullets) {
                if (bullet.active && bullet.isEnemyBullet) {
                    if (isColliding(posX, posY, 64, 63, bullet.x, bullet.y, 12, 24)) {
                        isGameOver = true;
                    }
                }
            }

            // 3. Player Bullets vs Enemies (SHOOTING ENEMIES)
            for (auto& b : bullets) {
                if (!b.active || b.isEnemyBullet) continue; // Only player bullets

                for (auto& en : enemies) {
                    if (!en.active) continue;
                    // Check collision (Bullet: 16x32, Enemy: 50x50)
                    if (isColliding(b.x, b.y, 16, 32, en.x, en.y, 50, 50)) {
                        b.active = false; // Destroy bullet
                        en.active = false; // Destroy enemy
                        score += 10; // <--- NEW: Add 10 points!
                        break;
                    }
                }
            }

            // --- Cleanup ---
            asteroids.erase(std::remove_if(asteroids.begin(), asteroids.end(),
                [](const FallingObject& o) { return !o.active; }), asteroids.end());

            enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                [](const FallingObject& o) { return !o.active; }), enemies.end());

            bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                [](const Bullet& b) { return !b.active; }), bullets.end());

            // --- Render ---
            for (const auto& bullet : bullets) {
                if (bullet.isEnemyBullet) slSprite(enemyFireTex, bullet.x, bullet.y, 12, 24);
                else slSprite(playerFireTex, bullet.x, bullet.y, 16, 32);
            }
            for (const auto& ast : asteroids) slSprite(asteroidTex, ast.x, ast.y, 48, 48);
            for (const auto& en : enemies) slSprite(enemyTex, en.x, en.y, 50, 50);
            slSprite(spaceship, posX, posY, 64, 63);

            // Draw Score (Top Left)
            DrawScore(score, 50, 750, 30, numberTextures); // <--- NEW: Display score
        }

        slRender();
    }

    slClose();
    return 0;
}
