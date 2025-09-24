#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#define MAX_ENEMIES   100
#define MAX_BULLETS   500
#define MAX_OBSTACLES 4
#define NUM_PINS      10

// Bowling sizes/speeds
#define BALL_RADIUS   15
#define PIN_RADIUS    20
#define LANE_LEFT     140
#define LANE_RIGHT    660

typedef enum {
    OPENING_SCENE,
    DIFFICULTY_TRANSITION,
    GAMEPLAY,
    REVIVE_PROMPT,  // New state for revive choice
    MINI_GAME,
    CLOSING_SCENE
} GameState;

typedef enum {
    DIFFICULTY_EASY,
    DIFFICULTY_MEDIUM,
    DIFFICULTY_HARD
} Difficulty;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    bool active;
} Bullet;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    float speed;
    bool active;
} Enemy;

typedef struct {
    Rectangle rect;
    bool active;
} Obstacle;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    float rotation;
    bool fallen;
    bool animating;
} Pin;

// ------------ Globals ------------
Bullet   bullets[MAX_BULLETS];
Enemy    enemies[MAX_ENEMIES];
Obstacle obstacles[MAX_OBSTACLES];
Pin      pins[NUM_PINS];

Vector2  playerPos = {400, 300};
float    playerSpeed = 200.0f;
int      score = 0;
bool     gameOver = false;
bool     secondChanceUsed = false;

Font     emojiFont;
Texture2D pokeballTex;
Texture2D pikachuTex;
Texture2D raichuTex;        // Added for evolved form
Texture2D logo;
Texture2D balhTex;
Texture2D obstacleTex;
Texture2D aoiTex;
Texture2D easyBg;
Texture2D mediumBg;
Texture2D hardBg;
Texture2D homeBg;

// Background music
Music    bgm;
bool     musicPlaying = false;

// Death sound
Sound    deadSound;
bool     deadSoundPlayed = false;

// Elixir buff system
Texture2D elixirTex;
bool     elixirAvailable = false;
Vector2  elixirPos = {0};
bool     elixirReady = false;
float    elixirSpawnTimer = 0.0f;
float    elixirDurationTimer = 0.0f;
float    elixirSpawnInterval = 0.0f;
const float ELIXIR_DURATION = 8.0f;

// Elixir effect variables
bool     elixirEffectActive = false;
float    elixirEffectTimer = 0.0f;
const float ELIXIR_EFFECT_DURATION = 1.0f;

// Thunderstone buff system
Texture2D thunderstoneTex;
bool     thunderstoneAvailable = false;
Vector2  thunderstonePos = {0};
float    thunderstoneSpawnTimer = 0.0f;
float    thunderstoneDurationTimer = 0.0f;
float    thunderstoneSpawnInterval = 0.0f; // Now a variable, not a constant
const float THUNDERSTONE_DURATION = 3.0f;  // Lasts for 3 seconds

// Thunderstone effect variables
bool     thunderstoneEffectActive = false;
float    thunderstoneEffectTimer = 0.0f;
const float THUNDERSTONE_EFFECT_DURATION = 3.0f;

// Bowling state
Vector2  ballPos;
float    t = 0.0f;
float    throwAngle = 0.0f;
const float maxAngle = PI / 6;
Vector2  ellipseCenter;
float    a = 100.0f;
float    b = 500.0f;
float    baseSpeed = 0.02f;
float    ballSpeed = 0.0f;
bool     ballLaunched = false;
float    power = 0.0f;
float    maxPower = 1.0f;
bool     charging = false;
bool     strikeMode = false;
bool     luckyStrike = false;

// Bowling assets
Sound    hitSound;
Texture2D bowlingBg;

// ------------ Helpers ------------
static void ResetElixirState(void) {
    elixirAvailable = false;
    elixirReady = false;
    elixirSpawnTimer = 0.0f;
    elixirDurationTimer = 0.0f;
    elixirEffectActive = false;
    elixirEffectTimer = 0.0f;
}

static void ResetThunderstoneState(void) {
    thunderstoneAvailable = false;
    thunderstoneSpawnTimer = 0.0f;
    thunderstoneDurationTimer = 0.0f;
    thunderstoneEffectActive = false;
    thunderstoneEffectTimer = 0.0f;
}

static void ResetGame(Difficulty difficulty) {
    playerPos = (Vector2){400, 300};
    score = 0;
    gameOver = false;
    deadSoundPlayed = false; // Reset death sound flag
    for (int i = 0; i < MAX_ENEMIES;  i++) enemies[i].active = false;
    for (int i = 0; i < MAX_BULLETS;  i++) bullets[i].active = false;
    for (int i = 0; i < MAX_OBSTACLES; i++) obstacles[i].active = false;
    ResetElixirState();
    ResetThunderstoneState();
}

static void SpawnEnemy(Difficulty difficulty) {
    int screenWidth  = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            int side = GetRandomValue(0, 3);
            Vector2 pos;
            switch (side) {
                case 0: pos = (Vector2){0, GetRandomValue(0, screenHeight)}; break;
                case 1: pos = (Vector2){screenWidth, GetRandomValue(0, screenHeight)}; break;
                case 2: pos = (Vector2){GetRandomValue(0, screenWidth), 0}; break;
                default: pos = (Vector2){GetRandomValue(0, screenWidth), screenHeight}; break;
            }

            float baseSpeed = 50.0f;
            float speed = baseSpeed;
            if (difficulty == DIFFICULTY_MEDIUM) speed = baseSpeed * 1.7f;
            if (difficulty == DIFFICULTY_HARD)   speed = baseSpeed * 2.0f;

            enemies[i].position = pos;
            enemies[i].speed = speed;
            enemies[i].velocity = Vector2Scale(Vector2Normalize(Vector2Subtract(playerPos, pos)), speed);
            enemies[i].active = true;
            break;
        }
    }
}

static void SpawnObstacles(void) {
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacles[i].active) {
            float w = (float)obstacleTex.width;
            float h = (float)obstacleTex.height;
            
            // Ensure obstacles don't spawn on player's starting position
            bool tooCloseToPlayer;
            Rectangle obsRect;
            do {
                float x = (float)GetRandomValue(100, GetScreenWidth()  - (int)w);
                float y = (float)GetRandomValue(100, GetScreenHeight() - (int)h);
                obsRect = (Rectangle){x, y, w, h};
                
                // Check if obstacle is too close to player's starting position
                Rectangle playerSafeZone = {
                    playerPos.x - w - 50, 
                    playerPos.y - h - 50, 
                    w + 100, 
                    h + 100
                };
                tooCloseToPlayer = CheckCollisionRecs(obsRect, playerSafeZone);
            } while (tooCloseToPlayer);

            // Ensure obstacles do not overlap with each other
            bool overlap;
            do {
                overlap = false;
                for (int j = 0; j < i; j++) {
                    if (obstacles[j].active && CheckCollisionRecs(obstacles[j].rect, obsRect)) {
                        overlap = true;
                        float x = (float)GetRandomValue(100, GetScreenWidth()  - (int)w);
                        float y = (float)GetRandomValue(100, GetScreenHeight() - (int)h);
                        obsRect = (Rectangle){x, y, w, h};
                        break;
                    }
                }
            } while (overlap);

            obstacles[i].rect = obsRect;
            obstacles[i].active = true;
        }
    }
}

static void ShootBullet(void) {
    if (thunderstoneEffectActive) {
        // Shoot in 4 directions when in Raichu form
        Vector2 directions[] = {{0, -400}, {400, 0}, {0, 400}, {-400, 0}};
        
        for (int d = 0; d < 4; d++) {
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (!bullets[i].active) {
                    bullets[i].position = playerPos;
                    bullets[i].velocity = directions[d];
                    bullets[i].active = true;
                    break;
                }
            }
        }
    } else {
        // Shoot in 1 direction when in Pikachu form
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (!bullets[i].active) {
                bullets[i].position = playerPos;
                bullets[i].velocity = (Vector2){0, -400};
                bullets[i].active = true;
                break;
            }
        }
    }
}

static void LayoutPins(void) {
    const float cx = GetScreenWidth() / 2.0f;
    const float topY = 120.0f;
    const float spacing = 35.0f;

    int idx = 0;
    for (int row = 0; row < 4; row++) {
        for (int i = 0; i <= row; i++) {
            if (idx < NUM_PINS) {
                pins[idx].position.x = cx + (i - row / 2.0f) * spacing;
                pins[idx].position.y = topY + row * spacing;
                pins[idx].fallen = false;
                pins[idx].animating = false;
                pins[idx].velocity = (Vector2){0, 0};
                pins[idx].rotation = 0;
                idx++;
            }
        }
    }
}

static void ResetBowling(void) {
    ballPos = (Vector2){ GetScreenWidth()/2.0f, GetScreenHeight() - 80.0f };
    t = 0.0f;
    throwAngle = 0.0f;
    ballLaunched = false;
    power = 0.0f;
    charging = false;
    strikeMode = false;
    luckyStrike = false;
    LayoutPins();
}

// ------------ Main ------------
int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 600;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "Capture or Escape");
    InitAudioDevice();
    SetTargetFPS(60);

    // --- Load assets ---
    if (!FileExists("resources/logo.png")) TraceLog(LOG_WARNING, "logo.png missing!");
    logo = LoadTexture("resources/logo.png");

    if (!FileExists("resources/home.png")) TraceLog(LOG_WARNING, "home.png missing!");
    homeBg = LoadTexture("resources/home.png");

    if (!FileExists("resources/emoji_font.ttf")) TraceLog(LOG_WARNING, "emoji_font.ttf missing! Using default.");
    emojiFont = LoadFont("resources/emoji_font.ttf");
    if (emojiFont.texture.id == 0) emojiFont = GetFontDefault();

    if (!FileExists("resources/pikachu.png")) TraceLog(LOG_WARNING, "pikachu.png missing!");
    pikachuTex = LoadTexture("resources/pikachu.png");

    if (!FileExists("resources/raichu.png")) TraceLog(LOG_WARNING, "raichu.png missing!");
    raichuTex = LoadTexture("resources/raichu.png");

    if (!FileExists("resources/pokeball.png")) TraceLog(LOG_WARNING, "pokeball.png missing!");
    pokeballTex = LoadTexture("resources/pokeball.png");

    if (!FileExists("resources/balh.png")) TraceLog(LOG_WARNING, "balh.png missing!");
    balhTex = LoadTexture("resources/balh.png");

    if (!FileExists("resources/aoi.png")) TraceLog(LOG_WARNING, "aoi.png missing!");
    aoiTex = LoadTexture("resources/aoi.png");

    // Load difficulty backgrounds
    if (!FileExists("resources/easy.png")) TraceLog(LOG_WARNING, "easy.png missing!");
    easyBg = LoadTexture("resources/easy.png");
    
    if (!FileExists("resources/medium.png")) TraceLog(LOG_WARNING, "medium.png missing!");
    mediumBg = LoadTexture("resources/medium.png");
    
    if (!FileExists("resources/hard.png")) TraceLog(LOG_WARNING, "hard.png missing!");
    hardBg = LoadTexture("resources/hard.png");

    if (!FileExists("resources/Rock.png")) TraceLog(LOG_WARNING, "Rock.png missing!");
    Image rockImg = LoadImage("resources/Rock.png");
    ImageResize(&rockImg, rockImg.width / 3, rockImg.height / 3);
    obstacleTex = LoadTextureFromImage(rockImg);
    UnloadImage(rockImg);

    if (!FileExists("resources/elixir.png")) TraceLog(LOG_WARNING, "elixir.png missing! A fallback circle will be drawn.");
    elixirTex = LoadTexture("resources/elixir.png");

    if (!FileExists("resources/thunderstone.png")) TraceLog(LOG_WARNING, "thunderstone.png missing! A fallback circle will be drawn.");
    thunderstoneTex = LoadTexture("resources/thunderstone.png");

    hitSound = LoadSound("resources/strike.wav");
    bowlingBg = LoadTexture("resources/background.png");
    
    // Load death sound
    if (!FileExists("resources/dead.mp3")) TraceLog(LOG_WARNING, "dead.mp3 missing!");
    deadSound = LoadSound("resources/dead.mp3");
    
    // Load background music
    if (!FileExists("resources/bgm.mp3")) TraceLog(LOG_WARNING, "bgm.mp3 missing!");
    bgm = LoadMusicStream("resources/bgm.mp3");
    if (bgm.ctxData != NULL) {
        PlayMusicStream(bgm);
        musicPlaying = true;
        SetMusicVolume(bgm, 0.9f); // Set volume to 90%
    }

    GameState gameState = OPENING_SCENE;
    Difficulty selectedDifficulty = DIFFICULTY_MEDIUM;
    float transitionTimer = 0.0f;

    float gameOverScale = 0.1f;
    float scaleSpeed = 1.5f;
    bool animationComplete = false;
    float enemySpawnTimer = 0.0f;

    ResetBowling();
    ResetElixirState();
    ResetThunderstoneState();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        // Update music stream
        if (musicPlaying) {
            UpdateMusicStream(bgm);
        }

        // Define buttons with positions based on current screen size
        Rectangle easyBtn = { GetScreenWidth()/2 - 100, 250, 200, 50 };
        Rectangle mediumBtn = { GetScreenWidth()/2 - 100, 320, 200, 50 };
        Rectangle hardBtn = { GetScreenWidth()/2 - 100, 390, 200, 50 };
        Rectangle startBtn = { GetScreenWidth()/2 - 100, 460, 200, 50 };

        // Define revive prompt buttons (will be recalculated in DRAW section)
        Rectangle reviveYesBtn, reviveNoBtn;

        // ---------------- UPDATE ----------------
        switch (gameState) {
            case OPENING_SCENE: {
                if (CheckCollisionPointRec(GetMousePosition(), easyBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedDifficulty = DIFFICULTY_EASY;
                if (CheckCollisionPointRec(GetMousePosition(), mediumBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedDifficulty = DIFFICULTY_MEDIUM;
                if (CheckCollisionPointRec(GetMousePosition(), hardBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedDifficulty = DIFFICULTY_HARD;
                if (CheckCollisionPointRec(GetMousePosition(), startBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    ResetGame(selectedDifficulty);
                    if (selectedDifficulty == DIFFICULTY_HARD) SpawnObstacles();
                    // Set elixir spawn interval for all difficulties (including easy)
                    elixirSpawnInterval = (selectedDifficulty == DIFFICULTY_EASY) ? 8.0f : 
                                         (selectedDifficulty == DIFFICULTY_MEDIUM) ? 5.0f : 7.0f;
                    // Set thunderstone spawn interval based on difficulty
                    thunderstoneSpawnInterval = (selectedDifficulty == DIFFICULTY_EASY) ? 8.0f : 
                                               (selectedDifficulty == DIFFICULTY_MEDIUM) ? 10.0f : 12.0f;
                    secondChanceUsed = false;
                    transitionTimer = 0.0f;
                    gameState = DIFFICULTY_TRANSITION;
                }
            } break;

            case DIFFICULTY_TRANSITION: {
                transitionTimer += dt;
                if (transitionTimer >= 2.5f) {
                    gameState = GAMEPLAY;
                }
            } break;

            case GAMEPLAY: {
                // Update elixir effect timer
                if (elixirEffectActive) {
                    elixirEffectTimer -= dt;
                    if (elixirEffectTimer <= 0.0f) {
                        elixirEffectActive = false;
                    }
                }
                
                // Update thunderstone effect timer
                if (thunderstoneEffectActive) {
                    thunderstoneEffectTimer -= dt;
                    if (thunderstoneEffectTimer <= 0.0f) {
                        thunderstoneEffectActive = false;
                    }
                }
                
                if (!gameOver) {
                    float delta_x = 0.0f;
                    if (IsKeyDown(KEY_LEFT))  delta_x -= playerSpeed * dt;
                    if (IsKeyDown(KEY_RIGHT)) delta_x += playerSpeed * dt;
                    float delta_y = 0.0f;
                    if (IsKeyDown(KEY_UP))    delta_y -= playerSpeed * dt;
                    if (IsKeyDown(KEY_DOWN))  delta_y += playerSpeed * dt;
                    playerPos.x += delta_x;
                    playerPos.y += delta_y;

                    if (IsKeyPressed(KEY_SPACE)) ShootBullet();

                    for (int i = 0; i < MAX_BULLETS; i++) {
                        if (bullets[i].active) {
                            bullets[i].position.x += bullets[i].velocity.x * dt;
                            bullets[i].position.y += bullets[i].velocity.y * dt;
                            
                            // Deactivate bullets that go off screen
                            if (bullets[i].position.x < 0 || bullets[i].position.x > GetScreenWidth() ||
                                bullets[i].position.y < 0 || bullets[i].position.y > GetScreenHeight()) {
                                bullets[i].active = false;
                            }
                        }
                    }

                    float spawnInterval = (selectedDifficulty == DIFFICULTY_EASY) ? 1.5f :
                                          (selectedDifficulty == DIFFICULTY_MEDIUM) ? 1.0f : 0.7f;
                    enemySpawnTimer += dt;
                    if (enemySpawnTimer > spawnInterval - (score * 0.01f)) {
                        SpawnEnemy(selectedDifficulty);
                        enemySpawnTimer = 0;
                    }

                    // Elixir spawn logic (now available for all difficulties including easy)
                    if (!elixirAvailable && !elixirReady && elixirSpawnInterval > 0.0f) {
                        elixirSpawnTimer += dt;
                        if (elixirSpawnTimer >= elixirSpawnInterval) {
                            elixirSpawnTimer = 0.0f;
                            float margin = 50.0f;
                            elixirPos.x = GetRandomValue((int)margin, GetScreenWidth() - (int)margin);
                            elixirPos.y = GetRandomValue((int)margin, GetScreenHeight() - (int)margin);
                            elixirAvailable = true;
                            elixirDurationTimer = 0.0f;
                        }
                    }

                    // Elixir duration and collection
                    if (elixirAvailable) {
                        elixirDurationTimer += dt;
                        if (elixirDurationTimer >= ELIXIR_DURATION) {
                            elixirAvailable = false;
                            elixirDurationTimer = 0.0f;
                        } else {
                            float pickupRadius = 50.0f;
                            if (CheckCollisionCircles(playerPos, 20.0f, elixirPos, pickupRadius)) {
                                elixirAvailable = false;
                                elixirReady = true;
                                elixirDurationTimer = 0.0f;
                            }
                        }
                    }

                    // Use elixir to destroy all enemies
                    if (elixirReady && IsKeyPressed(KEY_S)) {
                        int enemiesDestroyed = 0;
                        for (int i = 0; i < MAX_ENEMIES; i++) {
                            if (enemies[i].active) {
                                enemies[i].active = false;
                                enemiesDestroyed++;
                            }
                        }
                        score += enemiesDestroyed; // Add score for each enemy destroyed
                        elixirReady = false;
                        elixirEffectActive = true;
                        elixirEffectTimer = ELIXIR_EFFECT_DURATION;
                    }

                    // Thunderstone spawn logic (available in all difficulties)
                    if (!thunderstoneAvailable) {
                        thunderstoneSpawnTimer += dt;
                        if (thunderstoneSpawnTimer >= thunderstoneSpawnInterval) {
                            thunderstoneSpawnTimer = 0.0f;
                            float margin = 50.0f;
                            thunderstonePos.x = GetRandomValue((int)margin, GetScreenWidth() - (int)margin);
                            thunderstonePos.y = GetRandomValue((int)margin, GetScreenHeight() - (int)margin);
                            thunderstoneAvailable = true;
                            thunderstoneDurationTimer = 0.0f;
                        }
                    }

                    // Thunderstone duration and collection
                    if (thunderstoneAvailable) {
                        thunderstoneDurationTimer += dt;
                        if (thunderstoneDurationTimer >= THUNDERSTONE_DURATION) {
                            thunderstoneAvailable = false;
                            thunderstoneDurationTimer = 0.0f;
                        } else {
                            float pickupRadius = 50.0f;
                            if (CheckCollisionCircles(playerPos, 20.0f, thunderstonePos, pickupRadius)) {
                                thunderstoneAvailable = false;
                                thunderstoneEffectActive = true;
                                thunderstoneEffectTimer = THUNDERSTONE_EFFECT_DURATION;
                            }
                        }
                    }

                    for (int i = 0; i < MAX_ENEMIES; i++) {
                        if (enemies[i].active) {
                            Vector2 direction = Vector2Subtract(playerPos, enemies[i].position);
                            if (Vector2Length(direction) > 0.0f)
                                enemies[i].velocity = Vector2Scale(Vector2Normalize(direction), enemies[i].speed);
                            enemies[i].position = Vector2Add(enemies[i].position, Vector2Scale(enemies[i].velocity, dt));

                            if (CheckCollisionCircles(enemies[i].position, 20, playerPos, 20)) {
                                // NEW: Show revive prompt instead of automatically going to mini-game
                                if (!secondChanceUsed) {
                                    gameState = REVIVE_PROMPT;
                                } else {
                                    gameOver = true;
                                    gameState = CLOSING_SCENE;
                                    // Play death sound when Pikachu dies
                                    if (!deadSoundPlayed && deadSound.frameCount > 0) {
                                        PlaySound(deadSound);
                                        deadSoundPlayed = true;
                                    }
                                }
                                break;
                            }

                            for (int j = 0; j < MAX_BULLETS; j++) {
                                if (bullets[j].active && CheckCollisionCircles(enemies[i].position, 20, bullets[j].position, 5)) {
                                    enemies[i].active = false;
                                    bullets[j].active = false;
                                    score++;
                                    break;
                                }
                            }
                        }
                    }

                    if (selectedDifficulty == DIFFICULTY_HARD) {
                        Rectangle playerRect = {
                            playerPos.x - pikachuTex.width/2.0f,
                            playerPos.y - pikachuTex.height/2.0f,
                            (float)pikachuTex.width,
                            (float)pikachuTex.height
                        };
                        for (int i = 0; i < MAX_OBSTACLES; i++) {
                            if (obstacles[i].active && CheckCollisionRecs(playerRect, obstacles[i].rect)) {
                                // NEW: Show revive prompt instead of automatically going to mini-game
                                if (!secondChanceUsed) {
                                    gameState = REVIVE_PROMPT;
                                } else {
                                    gameOver = true;
                                    gameState = CLOSING_SCENE;
                                    // Play death sound when Pikachu dies
                                    if (!deadSoundPlayed && deadSound.frameCount > 0) {
                                        PlaySound(deadSound);
                                        deadSoundPlayed = true;
                                    }
                                }
                            }
                        }
                    }
                }
            } break;

            case REVIVE_PROMPT: {
                // Calculate button positions here so they're available for both update and draw
                float centerX = GetScreenWidth() / 2.0f;
                float centerY = GetScreenHeight() / 2.0f;
                reviveYesBtn = (Rectangle){ centerX - 120, centerY + 50, 100, 40 };
                reviveNoBtn = (Rectangle){ centerX + 20, centerY + 50, 100, 40 };

                // Handle revive choice
                if (CheckCollisionPointRec(GetMousePosition(), reviveYesBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    // Player chooses to try revive
                    ResetBowling();
                    ResetElixirState();
                    ResetThunderstoneState();
                    gameState = MINI_GAME;
                }
                if (CheckCollisionPointRec(GetMousePosition(), reviveNoBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    // Player chooses not to revive - game over
                    gameOver = true;
                    secondChanceUsed = true; // Mark second chance as used
                    gameState = CLOSING_SCENE;
                    // Play death sound
                    if (!deadSoundPlayed && deadSound.frameCount > 0) {
                        PlaySound(deadSound);
                        deadSoundPlayed = true;
                    }
                }
                
                // Also allow keyboard selection
                if (IsKeyPressed(KEY_Y)) {
                    // Yes - try revive
                    ResetBowling();
                    ResetElixirState();
                    ResetThunderstoneState();
                    gameState = MINI_GAME;
                }
                if (IsKeyPressed(KEY_N)) {
                    // No - game over
                    gameOver = true;
                    secondChanceUsed = true; // Mark second chance as used
                    gameState = CLOSING_SCENE;
                    if (!deadSoundPlayed && deadSound.frameCount > 0) {
                        PlaySound(deadSound);
                        deadSoundPlayed = true;
                    }
                }
            } break;

            case MINI_GAME: {
                // Toggle strike mode
                if (IsKeyPressed(KEY_S) && !ballLaunched) {
                    strikeMode = !strikeMode;
                    if (strikeMode) {
                        luckyStrike = (GetRandomValue(0, 1) == 1);
                    }
                }

                // Adjust angle
                if (!ballLaunched) {
                    if (IsKeyDown(KEY_LEFT)) throwAngle -= 0.02f;
                    if (IsKeyDown(KEY_RIGHT)) throwAngle += 0.02f;
                    throwAngle = Clamp(throwAngle, -maxAngle, maxAngle);
                    ballPos.x = GetScreenWidth()/2.0f + sinf(throwAngle) * a;
                    ballPos.y = GetScreenHeight() - 80.0f;
                }

                // Power charging
                if (IsKeyDown(KEY_SPACE) && !ballLaunched) {
                    charging = true;
                    power += 0.01f;
                    power = Clamp(power, 0.0f, maxPower);
                }
                if (IsKeyReleased(KEY_SPACE) && charging) {
                    charging = false;
                    ellipseCenter = (Vector2){ GetScreenWidth()/2.0f, GetScreenHeight() + 50 };
                    ballLaunched = true;
                    t = 0.0f;
                    ballSpeed = baseSpeed + power * 0.05f;
                }

                // Ball movement (elliptical path)
                if (ballLaunched) {
                    t += ballSpeed;
                    float x = a * cosf(t);
                    float y = b * sinf(t);
                    ballPos.x = ellipseCenter.x + x * cosf(throwAngle) - y * sinf(throwAngle);
                    ballPos.y = ellipseCenter.y - x * sinf(throwAngle) - y * cosf(throwAngle);

                    // Keep ball within lane bounds
                    if (ballPos.x < LANE_LEFT + BALL_RADIUS) ballPos.x = LANE_LEFT + BALL_RADIUS;
                    if (ballPos.x > LANE_RIGHT - BALL_RADIUS) ballPos.x = LANE_RIGHT - BALL_RADIUS;

                    // Collision detection
                    for (int i = 0; i < NUM_PINS; i++) {
                        if (!pins[i].fallen && CheckCollisionCircles(ballPos, BALL_RADIUS, pins[i].position, PIN_RADIUS)) {
                            bool isStrikeCondition = (strikeMode && luckyStrike) || (fabsf(throwAngle) < 0.1f && power > 0.8f);
                            if (isStrikeCondition) {
                                for (int j = 0; j < NUM_PINS; j++) {
                                    pins[j].fallen = true;
                                    pins[j].animating = true;
                                    pins[j].velocity = (Vector2){(float)GetRandomValue(-5, 5), (float)GetRandomValue(5, 10)};
                                    pins[j].rotation = (float)GetRandomValue(0, 360);
                                }
                                if (hitSound.frameCount > 0) PlaySound(hitSound);
                                break;
                            } else {
                                pins[i].fallen = true;
                                pins[i].animating = true;
                                pins[i].velocity = (Vector2){(float)GetRandomValue(-5, 5), (float)GetRandomValue(5, 10)};
                                pins[i].rotation = (float)GetRandomValue(0, 360);
                                if (hitSound.frameCount > 0) PlaySound(hitSound);
                            }
                        }
                    }

                    // Ball leaves lane
                    if (t >= PI / 2) {
                        bool strike = true;
                        for (int i = 0; i < NUM_PINS; i++) {
                            if (!pins[i].fallen) { strike = false; break; }
                        }
                        if (strike) {
                            secondChanceUsed = true;
                            // Only reset game state, not the score
                            playerPos = (Vector2){400, 300};
                            gameOver = false;
                            for (int i = 0; i < MAX_ENEMIES;  i++) enemies[i].active = false;
                            for (int i = 0; i < MAX_BULLETS;  i++) bullets[i].active = false;
                            ResetElixirState();
                            ResetThunderstoneState();
                            gameState = GAMEPLAY;
                        } else {
                            gameOver = true;
                            secondChanceUsed = true; // Mark second chance as used
                            gameState = CLOSING_SCENE;
                            // Play death sound when Pikachu dies in mini-game
                            if (!deadSoundPlayed && deadSound.frameCount > 0) {
                                PlaySound(deadSound);
                                deadSoundPlayed = true;
                            }
                        }
                        ResetBowling();
                    }
                }

                // Pin animation
                for (int i = 0; i < NUM_PINS; i++) {
                    if (pins[i].animating) {
                        pins[i].position.x += pins[i].velocity.x;
                        pins[i].position.y += pins[i].velocity.y;
                        pins[i].velocity.y += 0.3f;
                        pins[i].rotation += 10.0f;
                        if (pins[i].position.y > GetScreenHeight() + 50.0f) {
                            pins[i].animating = false;
                        }
                    }
                }
            } break;

            case CLOSING_SCENE: {
                if (!animationComplete) {
                    gameOverScale += scaleSpeed * dt;
                    if (gameOverScale >= 1.0f) {
                        gameOverScale = 1.0f;
                        animationComplete = true;
                    }
                }
                if (animationComplete) {
                    if (IsKeyPressed(KEY_R)) {
                        ResetGame(selectedDifficulty);
                        if (selectedDifficulty == DIFFICULTY_HARD) SpawnObstacles();
                        secondChanceUsed = false;
                        gameState = GAMEPLAY;
                    }
                    if (IsKeyPressed(KEY_H)) {
                        ResetGame(selectedDifficulty);
                        secondChanceUsed = false;
                        gameState = OPENING_SCENE;
                    }
                }
            } break;
        }

        // ---------------- DRAW ----------------
        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (gameState) {
            case OPENING_SCENE: {
                // Draw home background full screen
                if (homeBg.id != 0) {
                    DrawTexturePro(
                        homeBg,
                        (Rectangle){0, 0, (float)homeBg.width, (float)homeBg.height},
                        (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
                        (Vector2){0, 0}, 0.0f, WHITE
                    );
                } else {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), DARKGRAY);
                    DrawText("home.png missing!", GetScreenWidth()/2 - 100, GetScreenHeight()/2, 20, RED);
                }

                // Draw logo in the middle above buttons
                if (logo.id != 0) {
                    float logoScale = 0.3f; // Smaller scale
                    float logoWidth = logo.width * logoScale;
                    float logoHeight = logo.height * logoScale;
                    float logoX = GetScreenWidth()/2 - logoWidth/2;
                    float logoY = 50; // Positioned at the top
                    DrawTextureEx(logo, (Vector2){logoX, logoY}, 0.0f, logoScale, WHITE);
                }

                // Draw UI elements on top
                DrawTextEx(emojiFont, "Select Game Difficulty", (Vector2){GetScreenWidth()/2 - 160, 200}, 30, 2, WHITE);

                DrawRectangleRec(easyBtn, selectedDifficulty == DIFFICULTY_EASY ? LIME : LIGHTGRAY);
                
                // Center text in buttons
                Vector2 textSize = MeasureTextEx(emojiFont, "Easy", 20, 2);
                DrawTextEx(emojiFont, "Easy", 
                          (Vector2){easyBtn.x + (easyBtn.width - textSize.x)/2, easyBtn.y + (easyBtn.height - textSize.y)/2}, 
                          20, 2, DARKGRAY);

                DrawRectangleRec(mediumBtn, selectedDifficulty == DIFFICULTY_MEDIUM ? LIME : LIGHTGRAY);
                textSize = MeasureTextEx(emojiFont, "Medium", 20, 2);
                DrawTextEx(emojiFont, "Medium", 
                          (Vector2){mediumBtn.x + (mediumBtn.width - textSize.x)/2, mediumBtn.y + (mediumBtn.height - textSize.y)/2}, 
                          20, 2, DARKGRAY);

                DrawRectangleRec(hardBtn, selectedDifficulty == DIFFICULTY_HARD ? LIME : LIGHTGRAY);
                textSize = MeasureTextEx(emojiFont, "Hard", 20, 2);
                DrawTextEx(emojiFont, "Hard", 
                          (Vector2){hardBtn.x + (hardBtn.width - textSize.x)/2, hardBtn.y + (hardBtn.height - textSize.y)/2}, 
                          20, 2, DARKGRAY);

                DrawRectangleRec(startBtn, SKYBLUE);
                textSize = MeasureTextEx(emojiFont, "Start", 30, 2);
                DrawTextEx(emojiFont, "Start", 
                          (Vector2){startBtn.x + (startBtn.width - textSize.x)/2, startBtn.y + (startBtn.height - textSize.y)/2}, 
                          30, 2, DARKBLUE);
            } break;

            case DIFFICULTY_TRANSITION: {
                if (aoiTex.id != 0) {
                    // Calculate scale to fit image within screen while preserving aspect ratio
                    float scale = fminf((float)GetScreenWidth() / aoiTex.width, (float)GetScreenHeight() / aoiTex.height);
                    float scaledWidth = aoiTex.width * scale;
                    float scaledHeight = aoiTex.height * scale;
                    // Center the image
                    float x = (GetScreenWidth() - scaledWidth) / 2.0f;
                    float y = (GetScreenHeight() - scaledHeight) / 2.0f;
                    DrawTexturePro(
                        aoiTex,
                        (Rectangle){0, 0, (float)aoiTex.width, (float)aoiTex.height},
                        (Rectangle){x, y, scaledWidth, scaledHeight},
                        (Vector2){0, 0}, 0.0f, WHITE
                    );
                } else {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), DARKGRAY);
                    DrawText("aoi.png missing!", GetScreenWidth()/2 - 100, GetScreenHeight()/2, 20, RED);
                }
            } break;

            case GAMEPLAY: {
                // Draw the appropriate background based on difficulty
                Texture2D currentBg;
                switch(selectedDifficulty) {
                    case DIFFICULTY_EASY: currentBg = easyBg; break;
                    case DIFFICULTY_MEDIUM: currentBg = mediumBg; break;
                    case DIFFICULTY_HARD: currentBg = hardBg; break;
                }
                
                if (currentBg.id != 0) {
                    DrawTexturePro(
                        currentBg,
                        (Rectangle){0, 0, (float)currentBg.width, (float)currentBg.height},
                        (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
                        (Vector2){0, 0}, 0.0f, WHITE
                    );
                } else {
                    // Fallback to solid color if texture missing
                    ClearBackground(selectedDifficulty == DIFFICULTY_EASY ? GREEN : 
                                   (selectedDifficulty == DIFFICULTY_MEDIUM ? BLUE : RED));
                }

                // Draw elixir effect if active
                if (elixirEffectActive) {
                    float progress = 1.0f - (elixirEffectTimer / ELIXIR_EFFECT_DURATION);
                    float radius = 10.0f + progress * 100.0f;
                    int alpha = (int)(255 * (1.0f - progress));
                    Color color = Fade(YELLOW, alpha/255.0f);
                    
                    // Draw expanding circles from player position
                    for (int i = 0; i < 3; i++) {
                        float offset = i * 20.0f * progress;
                        DrawCircleLines(playerPos.x, playerPos.y, radius - offset, color);
                    }
                    
                    // Draw "ELIXIR ACTIVATED!" text
                    DrawTextEx(emojiFont, "ELIXIR ACTIVATED!", 
                              (Vector2){GetScreenWidth()/2 - 120, GetScreenHeight()/2 - 30}, 
                              30, 2, Fade(YELLOW, alpha/255.0f));
                }

                // Draw thunderstone effect if active
                if (thunderstoneEffectActive) {
                    float progress = 1.0f - (thunderstoneEffectTimer / THUNDERSTONE_EFFECT_DURATION);
                    float radius = 10.0f + progress * 100.0f;
                    int alpha = (int)(255 * (1.0f - progress));
                    Color color = Fade(ORANGE, alpha/255.0f);
                    
                    // Draw expanding circles from player position
                    for (int i = 0; i < 3; i++) {
                        float offset = i * 20.0f * progress;
                        DrawCircleLines(playerPos.x, playerPos.y, radius - offset, color);
                    }
                    
                    // Draw "RAICHU EVOLVED!" text
                    DrawTextEx(emojiFont, "RAICHU EVOLVED!", 
                              (Vector2){GetScreenWidth()/2 - 100, GetScreenHeight()/2 - 30}, 
                              30, 2, Fade(ORANGE, alpha/255.0f));
                }

                // Draw player character (Pikachu or Raichu) - both with same size and hitbox
                if (thunderstoneEffectActive && raichuTex.id != 0) {
                    // Draw Raichu scaled to Pikachu's size
                    Rectangle srcRec = { 0, 0, (float)raichuTex.width, (float)raichuTex.height };
                    Rectangle destRec = { playerPos.x, playerPos.y, (float)pikachuTex.width, (float)pikachuTex.height };
                    Vector2 origin = { (float)pikachuTex.width/2, (float)pikachuTex.height/2 };
                    DrawTexturePro(raichuTex, srcRec, destRec, origin, 0.0f, WHITE);
                } else {
                    DrawTexture(pikachuTex, playerPos.x - pikachuTex.width/2, playerPos.y - pikachuTex.height/2, WHITE);
                }

                for (int i = 0; i < MAX_BULLETS; i++) {
                    if (bullets[i].active) DrawCircleV(bullets[i].position, 5, WHITE);
                }

                for (int i = 0; i < MAX_ENEMIES; i++) {
                    if (enemies[i].active) {
                        DrawTexture(pokeballTex, enemies[i].position.x - pokeballTex.width/2, enemies[i].position.y - pokeballTex.height/2, WHITE);
                    }
                }

                // Draw elixir with correct aspect ratio
                if (elixirAvailable) {
                    if (elixirTex.id != 0) {
                        // Calculate size while maintaining aspect ratio
                        float elixirWidth = 100.0f;
                        float elixirHeight = elixirWidth * (float)elixirTex.height / (float)elixirTex.width;
                        
                        DrawTexturePro(
                            elixirTex,
                            (Rectangle){0, 0, (float)elixirTex.width, (float)elixirTex.height},
                            (Rectangle){elixirPos.x, elixirPos.y, elixirWidth, elixirHeight},
                            (Vector2){elixirWidth/2, elixirHeight/2}, 0.0f, WHITE
                        );
                    } else {
                        DrawCircleV(elixirPos, 50.0f, PURPLE);
                        DrawText("E", (int)elixirPos.x - 20, (int)elixirPos.y - 24, 40, WHITE);
                    }
                }

                // Draw thunderstone with correct aspect ratio
                if (thunderstoneAvailable) {
                    if (thunderstoneTex.id != 0) {
                        // Calculate size while maintaining aspect ratio
                        float thunderstoneWidth = 100.0f;
                        float thunderstoneHeight = thunderstoneWidth * (float)thunderstoneTex.height / (float)thunderstoneTex.width;
                        
                        DrawTexturePro(
                            thunderstoneTex,
                            (Rectangle){0, 0, (float)thunderstoneTex.width, (float)thunderstoneTex.height},
                            (Rectangle){thunderstonePos.x, thunderstonePos.y, thunderstoneWidth, thunderstoneHeight},
                            (Vector2){thunderstoneWidth/2, thunderstoneHeight/2}, 0.0f, WHITE
                        );
                    } else {
                        DrawCircleV(thunderstonePos, 50.0f, ORANGE);
                        DrawText("T", (int)thunderstonePos.x - 20, (int)thunderstonePos.y - 24, 40, WHITE);
                    }
                }

                // Show elixir status
                if (elixirReady) {
                    DrawText("Elixir READY! Press S to clear enemies!", 20, 50, 18, WHITE);
                }

                if (selectedDifficulty == DIFFICULTY_HARD) {
                    for (int i = 0; i < MAX_OBSTACLES; i++) {
                        if (obstacles[i].active) {
                            Rectangle src = {0, 0, (float)obstacleTex.width, (float)obstacleTex.height};
                            Rectangle dst = obstacles[i].rect;
                            DrawTexturePro(obstacleTex, src, dst, (Vector2){0,0}, 0.0f, WHITE);
                        }
                    }
                }

                // Show thunderstone status
                if (thunderstoneEffectActive) {
                    DrawText(TextFormat("RAICHU FORM: %.1f seconds left", thunderstoneEffectTimer), 
                            20, 80, 18, ORANGE);
                }

                // Changed score color from BLACK to WHITE
                DrawTextEx(emojiFont, TextFormat("Score: %d", score), (Vector2){20, 20}, 20, 2, WHITE);
            } break;

            case REVIVE_PROMPT: {
                float centerX = GetScreenWidth() / 2.0f;
                float centerY = GetScreenHeight() / 2.0f;
                
                // Calculate button positions
                reviveYesBtn = (Rectangle){ centerX - 120, centerY + 50, 100, 40 };
                reviveNoBtn = (Rectangle){ centerX + 20, centerY + 50, 100, 40 };
                
                // Draw semi-transparent overlay
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));
                
                // Draw prompt box with better proportions
                Rectangle promptBox = { centerX - 220, centerY - 120, 440, 240 };
                DrawRectangleRounded(promptBox, 0.1f, 10, DARKGRAY);
                DrawRectangleRoundedLines(promptBox, 0.1f, 10, 4, GOLD);
                
                // Draw title with proper centering
                const char* titleText = "SECOND CHANCE AVAILABLE!";
                Vector2 titleSize = MeasureTextEx(emojiFont, titleText, 28, 2);
                DrawTextEx(emojiFont, titleText, 
                          (Vector2){centerX - titleSize.x/2, promptBox.y + 30}, 
                          28, 2, YELLOW);
                
                // Draw description text with proper wrapping and centering
                const char* line1 = "Do you want to try the bowling mini-game";
                const char* line2 = "for a chance to revive?";
                
                Vector2 line1Size = MeasureTextEx(emojiFont, line1, 22, 2);
                Vector2 line2Size = MeasureTextEx(emojiFont, line2, 22, 2);
                
                DrawTextEx(emojiFont, line1, 
                          (Vector2){centerX - line1Size.x/2, promptBox.y + 80}, 
                          22, 2, WHITE);
                DrawTextEx(emojiFont, line2, 
                          (Vector2){centerX - line2Size.x/2, promptBox.y + 110}, 
                          22, 2, WHITE);
                
                // Draw buttons with hover effects
                Color yesColor = CheckCollisionPointRec(GetMousePosition(), reviveYesBtn) ? GREEN : LIME;
                Color noColor = CheckCollisionPointRec(GetMousePosition(), reviveNoBtn) ? RED : MAROON;
                
                DrawRectangleRounded(reviveYesBtn, 0.3f, 8, yesColor);
                DrawRectangleRounded(reviveNoBtn, 0.3f, 8, noColor);
                
                DrawRectangleRoundedLines(reviveYesBtn, 0.3f, 8, 2, BLACK);
                DrawRectangleRoundedLines(reviveNoBtn, 0.3f, 8, 2, BLACK);
                
                // Draw button text with perfect centering
                const char* yesText = "YES (Y)";
                const char* noText = "NO (N)";
                
                Vector2 yesTextSize = MeasureTextEx(emojiFont, yesText, 20, 2);
                Vector2 noTextSize = MeasureTextEx(emojiFont, noText, 20, 2);
                
                DrawTextEx(emojiFont, yesText, 
                          (Vector2){reviveYesBtn.x + (reviveYesBtn.width - yesTextSize.x)/2, 
                                   reviveYesBtn.y + (reviveYesBtn.height - yesTextSize.y)/2}, 
                          20, 2, BLACK);
                DrawTextEx(emojiFont, noText, 
                          (Vector2){reviveNoBtn.x + (reviveNoBtn.width - noTextSize.x)/2, 
                                   reviveNoBtn.y + (reviveNoBtn.height - noTextSize.y)/2}, 
                          20, 2, WHITE);
                
                // Draw instructions at the bottom
                const char* instructionText = "Click buttons or press Y/N keys";
                Vector2 instructionSize = MeasureTextEx(emojiFont, instructionText, 18, 2);
                DrawTextEx(emojiFont, instructionText, 
                          (Vector2){centerX - instructionSize.x/2, promptBox.y + 200}, 
                          18, 2, LIGHTGRAY);
            } break;

            case MINI_GAME: {
                if (bowlingBg.id != 0) {
                    DrawTexturePro(bowlingBg,
                                   (Rectangle){0,0,(float)bowlingBg.width,(float)bowlingBg.height},
                                   (Rectangle){0,0,(float)GetScreenWidth(),(float)GetScreenHeight()},
                                   (Vector2){0,0}, 0.0f, WHITE);
                } else {
                    ClearBackground(DARKGREEN);
                    DrawRectangle(LANE_LEFT - 20, 60, (LANE_RIGHT - LANE_LEFT) + 40, GetScreenHeight() - 120, BROWN);
                }

                DrawText("SECOND CHANCE! Score a STRIKE to revive!", 140, 20, 24, WHITE);
                DrawText("Angle: LEFT/RIGHT | Power: Hold SPACE | S: Strike Mode", 120, 50, 18,WHITE);

                for (int i = 0; i < NUM_PINS; i++) {
                    if (!pins[i].fallen || pins[i].animating) {
                        DrawCircleV(pins[i].position, PIN_RADIUS, WHITE);
                        DrawCircleV(pins[i].position, 8, RED);
                    }
                }

                DrawCircleV(ballPos, BALL_RADIUS, BLUE);

                if (!ballLaunched) {
                    Vector2 guideEnd = {ballPos.x + 50 * sinf(throwAngle), ballPos.y - 50 * cosf(throwAngle)};
                    DrawLineEx(ballPos, guideEnd, 2, strikeMode ? RED : DARKBLUE);
                }

                if (charging) {
                    DrawRectangle(50, GetScreenHeight() - 40, (int)(200 * (power / maxPower)), 20, GREEN);
                    DrawRectangleLines(50, GetScreenHeight() - 40, 200, 20, BLACK);
                }
            } break;

            case CLOSING_SCENE: {
                // Use home background for closing scene
                if (homeBg.id != 0) {
                    DrawTexturePro(
                        homeBg,
                        (Rectangle){0, 0, (float)homeBg.width, (float)homeBg.height},
                        (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
                        (Vector2){0, 0}, 0.0f, WHITE
                    );
                } else {
                    ClearBackground(BLACK);
                }
                
                DrawTexture(balhTex, GetScreenWidth()/2 - balhTex.width/2, GetScreenHeight()/2 - balhTex.height - 50, WHITE);
                
                // Center the text for all screen sizes
                const char* message = "OOPS THE POKEMON IS CAPTURED!";
                Vector2 textSize = MeasureTextEx(emojiFont, message, 40 * gameOverScale, 2);
                DrawTextEx(emojiFont, message, 
                          (Vector2){GetScreenWidth()/2 - textSize.x/2, GetScreenHeight()/2 - 50}, 
                          40 * gameOverScale, 2, RED);

                if (animationComplete) {
                    const char* replayText = "Press R to Replay";
                    const char* homeText = "Press H to go to Home Menu";
                    
                    Vector2 replaySize = MeasureTextEx(emojiFont, replayText, 20, 2);
                    Vector2 homeSize = MeasureTextEx(emojiFont, homeText, 20, 2);
                    
                    DrawTextEx(emojiFont, replayText, 
                              (Vector2){GetScreenWidth()/2 - replaySize.x/2, GetScreenHeight()/2 + 30}, 
                              20, 2, WHITE);
                    DrawTextEx(emojiFont, homeText, 
                              (Vector2){GetScreenWidth()/2 - homeSize.x/2, GetScreenHeight()/2 + 60}, 
                              20, 2, WHITE);
                }
            } break;
        }

        EndDrawing();
    }

    // Cleanup
    UnloadTexture(logo);
    UnloadTexture(homeBg);
    if (emojiFont.texture.id) UnloadFont(emojiFont);
    UnloadTexture(pokeballTex);
    UnloadTexture(pikachuTex);
    UnloadTexture(raichuTex);        // Added for evolved form
    UnloadTexture(balhTex);
    UnloadTexture(aoiTex);
    UnloadTexture(easyBg);
    UnloadTexture(mediumBg);
    UnloadTexture(hardBg);
    if (obstacleTex.id != 0) UnloadTexture(obstacleTex);
    if (bowlingBg.id != 0) UnloadTexture(bowlingBg);
    if (elixirTex.id != 0) UnloadTexture(elixirTex);
    if (thunderstoneTex.id != 0) UnloadTexture(thunderstoneTex);
    if (hitSound.frameCount > 0) UnloadSound(hitSound);
    if (deadSound.frameCount > 0) UnloadSound(deadSound); // Unload death sound
    if (bgm.ctxData != NULL) UnloadMusicStream(bgm);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}