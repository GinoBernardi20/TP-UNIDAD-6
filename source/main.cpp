#include "raylib.h"
#include <vector>
#include <cmath>
#include <string>

// --- ESTADOS DEL JUEGO ---
enum GameState { TITLE, GAMEPLAY, GAMEOVER };

// --- UTILIDADES MATEMÁTICAS ---
inline Vector2 Vec2Add(Vector2 v1, Vector2 v2) { return { v1.x + v2.x, v1.y + v2.y }; }
inline Vector2 Vec2Scale(Vector2 v, float s) { return { v.x * s, v.y * s }; }

// --- CLASES ---
class GameObject {
protected:
    Texture2D texture;
    Vector2 position;
    Vector2 velocity;
    float scale;
public:
    virtual void update(float dt) = 0;
    virtual ~GameObject() {}
    void draw() { DrawTextureEx(texture, position, 0.0f, scale, WHITE); }
    Rectangle getBounds() { return { position.x, position.y, (float)texture.width * scale, (float)texture.height * scale }; }
    Vector2 getPosition() { return position; }
    void setPosition(Vector2 pos) { position = pos; }
    float getScale() { return scale; }
    void setScale(float s) { scale = s; }
};

class MaviPlayer : public GameObject {
public:
    MaviPlayer(Texture2D tex, Vector2 pos, float s) { texture = tex; position = pos; scale = s; }
    void update(float dt) override {}
};

class Projectile : public GameObject {
private:
    float gravity = 900.0f;
public:
    Projectile(float angle, float power, Texture2D tex, Vector2 startPos, float s) {
        texture = tex; position = startPos; scale = s;
        float rad = angle * PI / 180.0f;
        velocity.x = cosf(rad) * power;
        velocity.y = -sinf(rad) * power;
    }
    void update(float dt) override {
        velocity.y += gravity * dt;
        position = Vec2Add(position, Vec2Scale(velocity, dt));
    }
};

class Enemy : public GameObject { public: bool escaped = false; };

class EnemyMRU : public Enemy {
public:
    EnemyMRU(Texture2D tex, float speed, float s) {
        texture = tex; scale = s;
        position = { 850, (float)GetRandomValue(50, 450) };
        velocity = { -speed, (float)GetRandomValue(-20, 20) };
    }
    void update(float dt) override {
        position = Vec2Add(position, Vec2Scale(velocity, dt));
        if (position.x < -100) escaped = true;
    }
};

class BouncingEnemy : public Enemy {
private:
    float gravity = 600.0f;
public:
    BouncingEnemy(Texture2D tex, float speed, float s) {
        texture = tex; scale = s;
        position = { (float)GetRandomValue(400, 750), -50 };
        velocity = { -speed, 0 };
    }
    void update(float dt) override {
        velocity.y += gravity * dt;
        position = Vec2Add(position, Vec2Scale(velocity, dt));
        if (position.y > 520 - (texture.height * scale)) velocity.y = -(float)GetRandomValue(350, 500);
        if (position.x < -100) escaped = true;
    }
};

// --- MOTOR DE JUEGO ---
class GameEngine {
private:
    Texture2D texMavi, texBullet, texEnemy, backgroundGameOver;
    MaviPlayer* mavi;
    std::vector<Projectile*> projectiles;
    std::vector<Enemy*> enemies;

    GameState currentStatus = TITLE;
    float angle = 45.0f, power = 600.0f;
    int score = 0, lives = 3;
    float spawnTimer = 0, difficultyMultiplier = 1.0f;

public:
    GameEngine() {
        InitWindow(800, 600, "OPERACION: FURIA CINETICA - GINO");
        SetTargetFPS(60);
        texMavi = LoadTexture("resources/mavi.png");
        texBullet = LoadTexture("resources/bullet.png");
        texEnemy = LoadTexture("resources/enemy.png");
        backgroundGameOver = LoadTexture("resources/background.png");
        mavi = new MaviPlayer(texMavi, { 50, 420 }, 0.6f);
    }

    ~GameEngine() {
        UnloadTexture(texMavi); UnloadTexture(texBullet); UnloadTexture(texEnemy);
        UnloadTexture(backgroundGameOver);
        delete mavi;
        for (auto p : projectiles) delete p;
        for (auto e : enemies) delete e;
        CloseWindow();
    }

    void handleInput() {
        if (currentStatus == TITLE) {
            if (IsKeyPressed(KEY_ENTER)) currentStatus = GAMEPLAY;
        }
        else if (currentStatus == GAMEPLAY) {
            if (IsKeyDown(KEY_UP) && angle < 90) angle += 2.5f;
            if (IsKeyDown(KEY_DOWN) && angle > 0) angle -= 2.5f;
            if (IsKeyDown(KEY_RIGHT) && power < 1000) power += 10.0f;
            if (IsKeyDown(KEY_LEFT) && power > 200) power -= 10.0f;
            if (IsKeyPressed(KEY_SPACE)) shoot();

            if (IsKeyDown(KEY_D) && mavi->getPosition().x < 250)
                mavi->setPosition({ mavi->getPosition().x + 5, mavi->getPosition().y });
            if (IsKeyDown(KEY_A) && mavi->getPosition().x > 10)
                mavi->setPosition({ mavi->getPosition().x - 5, mavi->getPosition().y });
        }
        else if (currentStatus == GAMEOVER) {
            if (IsKeyPressed(KEY_ENTER)) CloseWindow();
        }
    }

    void shoot() {
        Vector2 origin = Vec2Add(mavi->getPosition(), { 30, 10 });
        projectiles.push_back(new Projectile(angle, power, texBullet, origin, 0.4f));
    }

    void update() {
        if (currentStatus != GAMEPLAY) return;

        float dt = GetFrameTime();
        difficultyMultiplier = 1.0f + (score / 2000.0f);

        spawnTimer += dt;
        if (spawnTimer >= (1.5f / difficultyMultiplier)) {
            float speed = (float)GetRandomValue(200, 400) * difficultyMultiplier;
            if (GetRandomValue(0, 1) == 0) enemies.push_back(new EnemyMRU(texEnemy, speed, 0.7f));
            else enemies.push_back(new BouncingEnemy(texEnemy, speed * 0.5f, 0.7f));
            spawnTimer = 0;
        }

        for (int i = projectiles.size() - 1; i >= 0; i--) {
            projectiles[i]->update(dt);
            if (projectiles[i]->getPosition().y > 600 || projectiles[i]->getPosition().x > 800) {
                delete projectiles[i]; projectiles.erase(projectiles.begin() + i);
            }
        }

        for (int i = enemies.size() - 1; i >= 0; i--) {
            enemies[i]->update(dt);
            for (int j = projectiles.size() - 1; j >= 0; j--) {
                if (CheckCollisionRecs(projectiles[j]->getBounds(), enemies[i]->getBounds())) {
                    score += 150;
                    delete enemies[i]; enemies.erase(enemies.begin() + i);
                    delete projectiles[j]; projectiles.erase(projectiles.begin() + j);
                    goto nextEnemy;
                }
            }
            if (enemies[i]->escaped) {
                lives--;
                delete enemies[i]; enemies.erase(enemies.begin() + i);
                if (lives <= 0) currentStatus = GAMEOVER;
            }
        nextEnemy:;
        }
    }

    void render() {
        BeginDrawing();
        ClearBackground({ 20, 20, 25, 255 });

        if (currentStatus == TITLE) {
            DrawText("OPERACION: FURIA CINETICA", 120, 220, 40, SKYBLUE);
            DrawText("PRESIONA [ENTER] PARA INICIAR MISIÓN", 200, 350, 20, WHITE);
        }
        else if (currentStatus == GAMEPLAY) {
            DrawRectangle(0, 520, 800, 80, { 40, 40, 60, 255 });
            mavi->draw();
            for (auto p : projectiles) p->draw();
            for (auto e : enemies) e->draw();

            DrawText(TextFormat("SCORE: %06i", score), 20, 20, 20, GOLD);
            DrawText(TextFormat("VIDAS: %i", lives), 20, 50, 20, RED);
        }
        else if (currentStatus == GAMEOVER) {
            DrawTexture(backgroundGameOver, 0, 0, WHITE);
            DrawText("MISIÓN FALLIDA", 220, 250, 50, RED);
            DrawText("PRESIONA [ENTER] PARA CERRAR", 240, 350, 20, LIGHTGRAY);
        }

        EndDrawing();
    }

    void run() {
        while (!WindowShouldClose()) {
            handleInput();
            update();
            render();
        }
    }
};

int main() {
    GameEngine engine;
    engine.run();
    return 0;
}