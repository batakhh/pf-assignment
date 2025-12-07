#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm> // for min/max
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// Screen dimensions
int screen_x = 1150;
int screen_y = 896;

// Enemy types
#define TYPE_GHOST 0
#define TYPE_SKELETON 1
#define TYPE_INVISIBLE 2
#define TYPE_CHELNOV 3
#define TYPE_MINION 4   // boss minion

// Power-up types
#define POWERUP_SPEED 0
#define POWERUP_RANGE 1
#define POWERUP_POWER 2
#define POWERUP_LIFE 3

// Game structures
struct Player
{
    float x, y;
    float velocityX, velocityY;
    bool onGround, facingRight, isAlive, isJumping, isVacuuming, tookDamage;
    int lives, height, width, characterType, totalPoints, comboStreak;
    int killStreak, aerialDefeats;
    float speed, baseSpeed, jumpStrength, levelStartTime, lastKillTime;
    Sprite sprite;
    Texture texture;
};

struct Enemy
{
    float x, y, velocityX, velocityY, originalY;
    float shootTimer, pauseTimer, pauseDuration, invisTimer, invisDuration;
    float windupTimer;
    bool active, facingRight, paused, visible, canBeCaptured;
    bool inWindup, isBeingSucked;
    int type, height, width;
    Sprite sprite;
    Texture texture;
};

struct Bullet
{
    float x, y, velocityX, velocityY;
    bool active;
    int direction, width, height;
    Sprite sprite;
    Texture texture;
};

struct LevelGrid
{
    char **grid;
    int height, width, cellSize;
    Texture blockTexture, backgroundTexture, platformTexture;
    Sprite blockSprite, backgroundSprite, platformSprite;
};

struct Physics
{
    float gravity, terminalVelocity, friction, bounceFactor;
};

struct GameUI
{
    Font font;
    Text playerInfo, levelInfo, scoreInfo, comboInfo;
};

struct Vacuum
{
    int *capturedEnemyTypes;
    int maxCapacity, currentCount;
    bool isFull, isActive;
    float range, baseRange, suctionForce, baseSuctionForce, captureDistance, angle;
    Texture vacuumTexture;
    Sprite vacuumSprite;
};

struct ThrownEnemy
{
    int type, width, height;
    float x, y, velocityX, velocityY;
    bool active, isRolling;
    Sprite sprite;
    Texture texture;
};

struct ThrownEnemyCluster
{
    int *enemyTypes, enemyCount, maxEnemies;
    float x, y, velocityX, velocityY, radius;
    float bounceTimer, rotationAngle, rotationSpeed;
    bool active, isBouncing;
    Texture throwTextures[5]; // 5 types: 0..4
};

struct PowerUp
{
    float x, y, floatTimer, duration, timer;
    int type, width, height;
    bool active;
    Sprite sprite;
    Texture texture;
};

struct LevelState
{
    int currentLevel, level1EnemiesKilled, level1TotalEnemies;
    bool level1Complete, level2Complete;
    float levelTime;
};

struct Boss
{
    float x, y;
    int width, height;
    int maxHealth, health;
    bool active, enraged;
    float moveTimer, moveDir;
    float spawnTimer, spawnInterval;
    Sprite sprite;
    Texture texture;
};

struct Tentacle
{
    float x, y;
    int width, height;
    bool active;
    Sprite sprite;
};

struct TentacleManager
{
    Tentacle* tentacles;
    int count;
    Texture texture;  // shared tentacle texture
};

// Function forward declarations
void cleanupVacuum(Vacuum &vacuum);
void cleanupThrownEnemyCluster(ThrownEnemyCluster &cluster);
void cleanupLevelGrid(LevelGrid &level);
int getEnemyCapturePoints(int enemyType);
int getEnemyDefeatPoints(int enemyType);
int getMultiKillBonus(int killCount);
void addPoints(Player &player, int points, const string &reason);
void checkMultiKill(Player &player);
void calculateLevelBonus(Player &player, LevelState &levelState);
void initVacuum(Vacuum &vacuum, int capacity);
void initThrownEnemyCluster(ThrownEnemyCluster &cluster, int maxEnemies);

void initUI(GameUI &ui);
void orientSpriteFacingRight(Sprite &s, int width);
void orientSpriteFacingLeft(Sprite &s, int width);
void initPlayer(Player &player, int characterChoice);
void initEnemy(Enemy &enemy, int type, float x, float y);
void initBullet(Bullet &bullet);
void initThrownEnemy(ThrownEnemy &thrown, int type, float x, float y, float vx, float vy);
void initPowerUp(PowerUp &powerup, int type, float x, float y);
void initLevelGrid(LevelGrid &level, int cellSize = 64);
void createLevel1(LevelGrid &level);
void createLevel2(LevelGrid &level);
void createBossLevel(LevelGrid &level);
void displayLevel(RenderWindow &window, LevelGrid &level);
bool tileSolid(LevelGrid &level, int gridY, int gridX);
bool clearLineBetween(LevelGrid &level, int row, int colA, int colB);
void updateEnemyPhysics(Enemy &enemy, LevelGrid &level, Physics &physics);
void updatePlayerPhysics(Player &player, LevelGrid &level, Physics &physics, LevelState &levelState, Clock &levelClock);
void updateEnemies(Enemy enemies[], int enemyCount, LevelGrid &level, Physics &physics, Player &player, Bullet bullets[], int maxBullets, float deltaTime);
void updateBullets(Bullet bullets[], int maxBullets, LevelGrid &level, float deltaTime);
bool checkCollision(float x1, float y1, int w1, int h1, float x2, float y2, int w2, int h2);
bool checkCircleCollision(float x1, float y1, float r1, float x2, float y2, float r2);
void handlePlayerInput(Player &player, Vacuum &vacuum);
void applyVacuumEffect(Vacuum &vacuum, Player &player, Enemy enemies[], int enemyCount, float deltaTime);
void throwSingleEnemy(Vacuum &vacuum, Player &player, ThrownEnemy thrownEnemies[], int maxThrown, int direction = -1);
void throwAllEnemies(Vacuum &vacuum, Player &player, ThrownEnemyCluster &cluster);
void updateThrownEnemies(ThrownEnemy thrownEnemies[], int maxThrown, Enemy enemies[], int enemyCount, LevelGrid &level, Physics &physics, Player &player, float deltaTime);
void updateThrownEnemyCluster(ThrownEnemyCluster &cluster, LevelGrid &level, Physics &physics, Enemy enemies[], int enemyCount, float deltaTime, Player &player);
void updatePowerUps(PowerUp powerups[], int powerupCount, Player &player, Vacuum &vacuum, float deltaTime);
void drawThrownEnemyCluster(RenderWindow &window, ThrownEnemyCluster &cluster);
void drawCapturedEnemies(RenderWindow &window, Vacuum &vacuum, Player &player);
void initBoss(Boss &boss);
void initTentacleManager(TentacleManager &tm);
void spawnTentacle(TentacleManager &tm);
void clearTentacles(TentacleManager &tm);
void updateBoss(Boss &boss, TentacleManager &tm, float dt);
void updateTentacles(TentacleManager &tm, float dt);
void drawTentacles(RenderWindow &window, TentacleManager &tm);
void handleBossCollisions(Boss &boss, TentacleManager &tm,
                          ThrownEnemy thrownEnemies[], int maxThrown,
                          Player &player, Enemy enemies[], int &enemyCount);

int main()
{
    // Setup random number generator
    srand((unsigned)time(0));

    cout << "=== TUMBLE POP ===" << endl;
    cout << "Choose your character:" << endl;
    cout << "1. Yellow TumblePopper (Fast - 1.5x speed)" << endl;
    cout << "2. Green TumblePopper (Strong - 1.2x vacuum power)" << endl;
    cout << "Enter choice (1 or 2): ";

    int characterChoice;
    cin >> characterChoice;
    if (characterChoice != 1 && characterChoice != 2)
    {
        characterChoice = 1;
    }

    // Create game window
    RenderWindow window(VideoMode(screen_x, screen_y), "Tumble-POP", Style::Titlebar | Style::Close);
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);

    // Initialize game objects
    Player player;
    LevelGrid level;
    Physics physics;
    GameUI ui;
    Vacuum vacuum;
    ThrownEnemyCluster thrownCluster;
    LevelState levelState;
    Boss boss;
    TentacleManager tentManager;
    bool bossLevelLoaded = false;

    // Setup physics
    physics.gravity = 1.0f;
    physics.terminalVelocity = 20.0f;
    physics.friction = 0.35f;
    physics.bounceFactor = 0.7f;

    // Setup level state
    levelState.currentLevel = 1;
    levelState.level1EnemiesKilled = 0;
    levelState.level1TotalEnemies = 12;
    levelState.level1Complete = false;
    levelState.level2Complete = false;
    levelState.levelTime = 0;

    // Setup player
    player.x = 64;
    player.y = 704;
    initPlayer(player, characterChoice);

    // Setup level and UI
    initLevelGrid(level);
    createLevel1(level);
    initUI(ui);

    // Setup vacuum and cluster
    initVacuum(vacuum, 3);
    initThrownEnemyCluster(thrownCluster, 3);
    initTentacleManager(tentManager);

    // Setup enemies array
    const int maxEnemies = 40;
    Enemy enemies[maxEnemies];
    for (int e = 0; e < maxEnemies; e++)
    {
        enemies[e].active = false;
    }

    // Setup bullets array
    const int maxBullets = 20;
    Bullet bullets[maxBullets];
    for (int i = 0; i < maxBullets; i++)
    {
        initBullet(bullets[i]);
    }

    // Setup thrown enemies array
    const int maxThrownEnemies = 10;
    ThrownEnemy thrownEnemies[maxThrownEnemies];
    for (int i = 0; i < maxThrownEnemies; i++)
    {
        thrownEnemies[i].active = false;
    }

    // Setup power-ups array
    const int maxPowerUps = 10;
    PowerUp powerups[maxPowerUps];
    for (int i = 0; i < maxPowerUps; i++)
    {
        powerups[i].active = false;
    }

    // Enemy heights for positioning
    int enemyHeight[5] = {60, 64, 64, 64, 48};
    int enemyCount = 0;

    // Create level 1 enemies (12 total)
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 4 * level.cellSize + 10, 3 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 8 * level.cellSize + 10, 6 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 2 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 9 * level.cellSize + 10, 8 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 5 * level.cellSize + 10, 3 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 12 * level.cellSize + 10, 3 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 3 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_GHOST]);
    initEnemy(enemies[enemyCount++], TYPE_GHOST, 14 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_GHOST]);

    initEnemy(enemies[enemyCount++], TYPE_SKELETON, 2 * level.cellSize + 10, 7 * level.cellSize - enemyHeight[TYPE_SKELETON]);
    initEnemy(enemies[enemyCount++], TYPE_SKELETON, 15 * level.cellSize + 10, 7 * level.cellSize - enemyHeight[TYPE_SKELETON]);
    initEnemy(enemies[enemyCount++], TYPE_SKELETON, 8 * level.cellSize + 10, 3 * level.cellSize - enemyHeight[TYPE_SKELETON]);
    initEnemy(enemies[enemyCount++], TYPE_SKELETON, 9 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_SKELETON]);

    // Create power-ups
    initPowerUp(powerups[0], POWERUP_SPEED, 6 * level.cellSize, 2 * level.cellSize);
    initPowerUp(powerups[1], POWERUP_LIFE, 10 * level.cellSize, 9 * level.cellSize);
    int powerupCount = 2;

    // Setup background music
    Music backgroundMusic;
    if (backgroundMusic.openFromFile("Assets/mus.ogg"))
    {
        backgroundMusic.setVolume(20);
        backgroundMusic.play();
        backgroundMusic.setLoop(true);
    }
    else
    {
        cout << "Warning: Could not load background music" << endl;
    }

    // Display controls
    cout << "\n=== CONTROLS ===" << endl;
    cout << "Arrow Keys / WASD: Move and jump (W/Up for jump)" << endl;
    cout << "Space: Activate vacuum (player stops moving)" << endl;
    cout << "While holding Space: Use WASD to change vacuum direction" << endl;
    cout << "Z: Throw single enemy projectile" << endl;
    cout << "X: Throw ALL enemies as bouncing cluster ball" << endl;
    cout << "ESC: Exit" << endl;
    cout << "\n=== LEVEL 1 ===" << endl;
    cout << "Defeat all enemies: 8 Ghosts + 4 Skeletons" << endl;
    cout << "Vacuum capacity: 3 enemies" << endl;
    cout << "\nGame started!" << endl;

    // Game timing
    Clock gameClock;
    Clock levelClock;
    player.levelStartTime = levelClock.getElapsedTime().asSeconds();
    bool levelCompleted = false;
    bool gameCompleted = false;

    // Main game loop
    while (window.isOpen())
    {
        float deltaTime = gameClock.restart().asSeconds();
        Event event;

        // Handle events
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed)
            {
                window.close();
            }
            if (event.type == Event::KeyPressed)
            {
                if (event.key.code == Keyboard::Escape)
                {
                    window.close();
                }
                else if (event.key.code == Keyboard::Z && !gameCompleted)
                {
                    throwSingleEnemy(vacuum, player, thrownEnemies, maxThrownEnemies);
                }
                else if (event.key.code == Keyboard::X && !gameCompleted)
                {
                    throwAllEnemies(vacuum, player, thrownCluster);
                }
            }
        }

        int activeCount = 0;
        if (!gameCompleted)
        {
            // Update game state
            handlePlayerInput(player, vacuum);
            updatePlayerPhysics(player, level, physics, levelState, levelClock);
            updateEnemies(enemies, enemyCount, level, physics, player, bullets, maxBullets, deltaTime);
            updateBullets(bullets, maxBullets, level, deltaTime);
            updateThrownEnemies(thrownEnemies, maxThrownEnemies, enemies, enemyCount, level, physics, player, deltaTime);
            updateThrownEnemyCluster(thrownCluster, level, physics, enemies, enemyCount, deltaTime, player);
            updatePowerUps(powerups, powerupCount, player, vacuum, deltaTime);

            // ---------- Boss level update ----------
            if (levelState.currentLevel == 3 && bossLevelLoaded && boss.active)
            {
                updateBoss(boss, tentManager, deltaTime);
                updateTentacles(tentManager, deltaTime);

                handleBossCollisions(boss, tentManager,
                                     thrownEnemies, maxThrownEnemies,
                                     player, enemies, enemyCount);
            }

            // Update kill streak timer
            player.lastKillTime += deltaTime;
            if (player.lastKillTime > 2.0f)
            {
                checkMultiKill(player);
                player.lastKillTime = 0;
            }

            // Handle vacuum effects
            if (vacuum.isActive)
            {
                applyVacuumEffect(vacuum, player, enemies, enemyCount, deltaTime);

                // Position vacuum sprite
                float vacX = player.x + player.width / 2;
                float vacY = player.y + player.height / 2;
                float angleRad = vacuum.angle * 3.14159f / 180.0f;
                float offsetX = cos(angleRad) * 40.0f;
                float offsetY = sin(angleRad) * 40.0f;

                vacuum.vacuumSprite.setPosition(vacX + offsetX, vacY + offsetY);
                vacuum.vacuumSprite.setRotation(vacuum.angle + 90);
            }
            else
            {
                // Reset suction state for all enemies
                for (int i = 0; i < enemyCount; i++)
                {
                    enemies[i].isBeingSucked = false;
                }
            }

            // Check for player-enemy collisions
            for (int i = 0; i < enemyCount; i++)
            {
                if (enemies[i].active && !enemies[i].isBeingSucked)
                {
                    Enemy &e = enemies[i];
                    if (checkCollision(player.x, player.y, player.width, player.height,
                                       e.x, e.y, e.width, e.height))
                    {
                        player.lives = 0;
                        player.tookDamage = true;
                        player.comboStreak = 0;
                        player.totalPoints -= 100;

                        cout << "Player killed by enemy! GAME OVER!" << endl;
                        player.isAlive = false;
                        break;
                    }
                }
            }

            // Check for player-bullet collisions
            for (int i = 0; i < maxBullets; i++)
            {
                if (bullets[i].active && checkCollision(player.x, player.y, player.width, player.height,
                                                        bullets[i].x, bullets[i].y, bullets[i].width, bullets[i].height))
                {
                    player.lives--;
                    player.tookDamage = true;
                    player.comboStreak = 0;
                    player.totalPoints -= 50;

                    cout << "Player hit by bullet! Lives: " << player.lives
                         << " | Points: " << player.totalPoints << endl;
                    if (player.lives <= 0)
                    {
                        player.isAlive = false;
                    }
                    bullets[i].active = false;
                }
            }

            // Count active enemies
            bool allDead = true;
            for (int i = 0; i < enemyCount; i++)
            {
                if (enemies[i].active)
                {
                    allDead = false;
                    activeCount++;
                }
            }

            // ---------- FIXED: Level completion for BOTH Level 1 & 2 ----------
            if (allDead && !levelCompleted)
            {
                if (levelState.currentLevel == 1)
                {
                    levelCompleted = true;
                    levelState.level1Complete = true;
                    levelState.levelTime =
                        levelClock.getElapsedTime().asSeconds() - player.levelStartTime;

                    calculateLevelBonus(player, levelState);

                    cout << "\n=== LEVEL 1 COMPLETE! ===" << endl;
                    cout << "All enemies defeated!" << endl;
                    cout << "Time: " << levelState.levelTime << " seconds" << endl;
                    cout << "Score: " << player.totalPoints << " points!" << endl;
                    cout << "\nPress L to load Level 2" << endl;
                }
                else if (levelState.currentLevel == 2)
                {
                    levelCompleted = true;
                    levelState.level2Complete = true;
                    levelState.levelTime =
                        levelClock.getElapsedTime().asSeconds() - player.levelStartTime;

                    calculateLevelBonus(player, levelState);

                    cout << "\n=== LEVEL 2 COMPLETE! ===" << endl;
                    cout << "All enemies defeated!" << endl;
                    cout << "Time: " << levelState.levelTime << " seconds" << endl;
                    cout << "Score: " << player.totalPoints << " points!" << endl;
                    cout << "\nPress L to load BOSS LEVEL" << endl;
                }
            }

            // ---------- Boss level finished ----------
            if (!gameCompleted && levelState.currentLevel == 3 &&
                !boss.active)
            {
                gameCompleted = true;
                levelCompleted = true;
                levelState.levelTime =
                    levelClock.getElapsedTime().asSeconds() - player.levelStartTime;

                calculateLevelBonus(player, levelState);
                addPoints(player, 8000, "Boss Level Clear Bonus");

                cout << "\n=== BOSS DEFEATED! ===" << endl;
                cout << "Time: " << levelState.levelTime << " seconds" << endl;
                cout << "Final Score: " << player.totalPoints << " points!" << endl;
                cout << "\n=== GAME COMPLETE ===" << endl;
                cout << "Press ESC to exit." << endl;
            }

            // Load level 2 when L is pressed after Level 1 complete
            if (levelCompleted &&
                Keyboard::isKeyPressed(Keyboard::L) &&
                levelState.currentLevel == 1)
            {
                levelState.currentLevel = 2;
                levelState.levelTime = 0;
                player.tookDamage = false;
                player.comboStreak = 0;
                player.lives = 3;
                player.x = 64;
                player.y = 704;

                // Reset player stats
                player.speed = player.baseSpeed;
                vacuum.range = vacuum.baseRange;
                vacuum.suctionForce = vacuum.baseSuctionForce;

                // Reinitialize vacuum
                cleanupVacuum(vacuum);
                initVacuum(vacuum, 5);

                // Create level 2
                cleanupLevelGrid(level);
                initLevelGrid(level);
                createLevel2(level);

                // Create level 2 enemies (20 total)
                enemyCount = 0;
                initEnemy(enemies[enemyCount++], TYPE_GHOST, 3 * level.cellSize + 10, 2 * level.cellSize - enemyHeight[TYPE_GHOST]);
                initEnemy(enemies[enemyCount++], TYPE_GHOST, 12 * level.cellSize + 10, 2 * level.cellSize - enemyHeight[TYPE_GHOST]);
                initEnemy(enemies[enemyCount++], TYPE_GHOST, 5 * level.cellSize + 10, 12 * level.cellSize - enemyHeight[TYPE_GHOST]);
                initEnemy(enemies[enemyCount++], TYPE_GHOST, 12 * level.cellSize + 10, 12 * level.cellSize - enemyHeight[TYPE_GHOST]);

                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 4 * level.cellSize + 10, 4 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 6 * level.cellSize + 10, 4 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 8 * level.cellSize + 10, 4 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 10 * level.cellSize + 10, 4 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 12 * level.cellSize + 10, 4 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 5 * level.cellSize + 10, 8 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 7 * level.cellSize + 10, 8 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 9 * level.cellSize + 10, 8 * level.cellSize - enemyHeight[TYPE_SKELETON]);
                initEnemy(enemies[enemyCount++], TYPE_SKELETON, 11 * level.cellSize + 10, 8 * level.cellSize - enemyHeight[TYPE_SKELETON]);

                initEnemy(enemies[enemyCount++], TYPE_INVISIBLE, 6 * level.cellSize + 10, 6 * level.cellSize - enemyHeight[TYPE_INVISIBLE]);
                initEnemy(enemies[enemyCount++], TYPE_INVISIBLE, 9 * level.cellSize + 10, 6 * level.cellSize - enemyHeight[TYPE_INVISIBLE]);
                initEnemy(enemies[enemyCount++], TYPE_INVISIBLE, 12 * level.cellSize + 10, 6 * level.cellSize - enemyHeight[TYPE_INVISIBLE]);

                initEnemy(enemies[enemyCount++], TYPE_CHELNOV, 4 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_CHELNOV]);
                initEnemy(enemies[enemyCount++], TYPE_CHELNOV, 7 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_CHELNOV]);
                initEnemy(enemies[enemyCount++], TYPE_CHELNOV, 10 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_CHELNOV]);
                initEnemy(enemies[enemyCount++], TYPE_CHELNOV, 13 * level.cellSize + 10, 10 * level.cellSize - enemyHeight[TYPE_CHELNOV]);

                // Create level 2 power-ups
                powerupCount = 4;
                initPowerUp(powerups[0], POWERUP_SPEED, 3 * level.cellSize, 2 * level.cellSize);
                initPowerUp(powerups[1], POWERUP_RANGE, 9 * level.cellSize, 5 * level.cellSize);
                initPowerUp(powerups[2], POWERUP_POWER, 6 * level.cellSize, 9 * level.cellSize);
                initPowerUp(powerups[3], POWERUP_LIFE, 12 * level.cellSize, 9 * level.cellSize);

                levelCompleted = false;
                player.levelStartTime = levelClock.getElapsedTime().asSeconds();

                cout << "\n=== LEVEL 2 ===" << endl;
                cout << "Enemies: 3 Invisible Man, 4 Chelnov, 9 Skeletons, 4 Ghosts" << endl;
                cout << "Vacuum capacity: 5 enemies" << endl;
                cout << "Defeat all enemies!" << endl;
            }

            // ---------- Load Boss Level when L pressed after Level 2 ----------
            if (!bossLevelLoaded &&
                levelCompleted &&
                Keyboard::isKeyPressed(Keyboard::L) &&
                levelState.currentLevel == 2)
            {
                // move to level 3
                levelState.currentLevel = 3;
                bossLevelLoaded = true;
                levelCompleted = false;
                gameCompleted = false;

                player.x = 64;
                player.y = 704;
                player.lives = 3;
                player.tookDamage = false;
                player.comboStreak = 0;

                // reset vacuum (still dynamic)
                cleanupVacuum(vacuum);
                initVacuum(vacuum, 5);

                // rebuild level
                cleanupLevelGrid(level);
                initLevelGrid(level);
                createBossLevel(level);

                // init boss + tentacles
                initBoss(boss);
                clearTentacles(tentManager);

                // spawn a couple of initial minions
                enemyCount = 0;
              // spawn a couple of initial minions
enemyCount = 0;

// assume there is a platform at row 4, so place minions ON it
int minionPlatformRow = 4;
float minionY = minionPlatformRow * level.cellSize - enemyHeight[TYPE_MINION];

initEnemy(enemies[enemyCount++], TYPE_MINION,
          screen_x / 2.f - 100.f, minionY);
initEnemy(enemies[enemyCount++], TYPE_MINION,
          screen_x / 2.f + 100.f, minionY);


                powerupCount = 0; // no powerups in boss level
                player.levelStartTime = levelClock.getElapsedTime().asSeconds();

                cout << "\n=== BOSS LEVEL (Level 3) ===" << endl;
                cout << "Capture minions, throw them at Octopus HEAD to deal damage!" << endl;
                cout << "Tentacles and boss touch = instant death." << endl;
            }
        }

        // ---------- UI TEXT (also fixed L prompt for lvl 2) ----------
        string levelText = "LEVEL: " + to_string(levelState.currentLevel);
        if (levelState.currentLevel == 1)
            levelText += "\nEnemies: " + to_string(activeCount) + "/12";
        else if (levelState.currentLevel == 2)
            levelText += "\nEnemies: " + to_string(activeCount) + "/20";
        else
            levelText += "\nBOSS";

        if (levelCompleted && (levelState.currentLevel == 1 || levelState.currentLevel == 2))
            levelText += "\nCOMPLETE! Press L";
        else if (gameCompleted)
            levelText += "\nGAME COMPLETE!";

        ui.levelInfo.setString(levelText);
        ui.scoreInfo.setString("SCORE: " + to_string(player.totalPoints));

        string comboText = "COMBO: " + to_string(player.comboStreak);
        if (player.comboStreak >= 3)
            comboText += " (x" + to_string((player.comboStreak >= 5) ? 2.0f : 1.5f) + ")";
        ui.comboInfo.setString(comboText);

        string info = "Position: (" + to_string((int)player.x) + ", " + to_string((int)player.y) + ")";
        info += "\nLives: " + to_string(player.lives);
        info += "\nSpeed: " + to_string(player.speed).substr(0, 4);
        if (player.isVacuuming)
            info += "\nVACUUMING (WASD=Direction)";
        info += "\nVacuum: " + to_string(vacuum.currentCount) + "/" + to_string(vacuum.maxCapacity);
        if (vacuum.isFull)
            info += " (FULL - Can't Suck)";
        info += "\nRange: " + to_string((int)vacuum.range);
        info += "\nPower: " + to_string(vacuum.suctionForce).substr(0, 4);
        info += "\nDirection: ";
        switch ((int)vacuum.angle)
        {
        case 0:
            info += "RIGHT";
            break;
        case 90:
            info += "DOWN";
            break;
        case 180:
            info += "LEFT";
            break;
        case 270:
            info += "UP";
            break;
        }
        info += "\nAerial Defeats: " + to_string(player.aerialDefeats);
        info += "\nMulti-kill: " + to_string(player.killStreak);
        ui.playerInfo.setString(info);

        // Draw everything
        window.clear(Color(30, 30, 50));
        displayLevel(window, level);

        // Draw power-ups
        for (int i = 0; i < powerupCount; i++)
        {
            if (powerups[i].active)
            {
                powerups[i].sprite.setPosition(powerups[i].x, powerups[i].y);
                window.draw(powerups[i].sprite);
            }
        }

        // Draw enemies
        for (int i = 0; i < enemyCount; i++)
        {
            if (enemies[i].active)
            {
                if (enemies[i].isBeingSucked)
                {
                    enemies[i].sprite.setColor(Color(200, 200, 255, 200));
                }
                window.draw(enemies[i].sprite);
                enemies[i].sprite.setColor(Color::White);
            }
        }

        // Draw bullets
        for (int i = 0; i < maxBullets; i++)
        {
            if (bullets[i].active)
            {
                bullets[i].sprite.setPosition(bullets[i].x - bullets[i].width / 2,
                                              bullets[i].y - bullets[i].height / 2);
                window.draw(bullets[i].sprite);
            }
        }

        // Draw thrown enemies
        for (int i = 0; i < maxThrownEnemies; i++)
        {
            if (thrownEnemies[i].active)
            {
                window.draw(thrownEnemies[i].sprite);
            }
        }

        // Draw thrown enemy cluster
        drawThrownEnemyCluster(window, thrownCluster);

        // Draw boss & tentacles (level 3)
        if (levelState.currentLevel == 3 && bossLevelLoaded && boss.active)
        {
            drawTentacles(window, tentManager);
            window.draw(boss.sprite);
        }

        // Draw vacuum if active
        if (vacuum.isActive)
        {
            window.draw(vacuum.vacuumSprite);
        }

        // Draw captured enemies orbiting player
        drawCapturedEnemies(window, vacuum, player);

        // Draw player and UI
        window.draw(player.sprite);
        window.draw(ui.playerInfo);
        window.draw(ui.levelInfo);
        window.draw(ui.scoreInfo);
        window.draw(ui.comboInfo);

        window.display();

        // Game over check
        if (!player.isAlive)
        {
            cout << "\n=== GAME OVER ===" << endl;
            cout << "You ran out of lives!" << endl;
            cout << "Final Score: " << player.totalPoints << " points" << endl;
            window.close();
        }
    }

    // Cleanup
    backgroundMusic.stop();
    cleanupLevelGrid(level);
    cleanupVacuum(vacuum);
    cleanupThrownEnemyCluster(thrownCluster);

    cout << "Game ended successfully!" << endl;
    return 0;
}

// Clean up vacuum memory
void cleanupVacuum(Vacuum &vacuum)
{
    if (vacuum.capturedEnemyTypes != nullptr)
    {
        delete[] vacuum.capturedEnemyTypes;
        vacuum.capturedEnemyTypes = nullptr;
    }
}

// Clean up thrown enemy cluster memory
void cleanupThrownEnemyCluster(ThrownEnemyCluster &cluster)
{
    if (cluster.enemyTypes != nullptr)
    {
        delete[] cluster.enemyTypes;
        cluster.enemyTypes = nullptr;
    }
}

// Get points for capturing an enemy
int getEnemyCapturePoints(int enemyType)
{
    switch (enemyType)
    {
    case TYPE_GHOST:
        return 50;
    case TYPE_SKELETON:
        return 75;
    case TYPE_INVISIBLE:
        return 150;
    case TYPE_CHELNOV:
        return 200;
    case TYPE_MINION:
        return 60; // boss minion
    default:
        return 0;
    }
}

// Get points for defeating an enemy
int getEnemyDefeatPoints(int enemyType)
{
    return getEnemyCapturePoints(enemyType) * 2;
}

// Calculate multi-kill bonus
int getMultiKillBonus(int killCount)
{
    if (killCount >= 5)
        return 500;
    if (killCount >= 4)
        return 300;
    if (killCount >= 3)
        return 150;
    if (killCount >= 2)
        return 50;
    return 0;
}

// Add points to player score with combo multiplier
void addPoints(Player &player, int points, const string &reason)
{
    float multiplier = 1.0f;
    if (player.comboStreak >= 5)
        multiplier = 2.0f;
    else if (player.comboStreak >= 3)
        multiplier = 1.5f;

    int finalPoints = (int)(points * multiplier);
    player.totalPoints += finalPoints;

    player.killStreak++;
    player.lastKillTime = 0;

    cout << reason << ": +" << finalPoints << " points";
    if (multiplier > 1.0f)
        cout << " (x" << multiplier << " combo)";
    cout << " | Total: " << player.totalPoints << endl;
}

// Check and apply multi-kill bonus
void checkMultiKill(Player &player)
{
    if (player.killStreak >= 2)
    {
        int bonus = getMultiKillBonus(player.killStreak);
        if (bonus > 0)
        {
            player.totalPoints += bonus;
            cout << "MULTI-KILL BONUS! " << player.killStreak << " kills: +" << bonus << " points!" << endl;
        }
    }
    player.killStreak = 0;
}

// Calculate level completion bonuses
void calculateLevelBonus(Player &player, LevelState &levelState)
{
    float levelTime = levelState.levelTime;
    int levelNumber = levelState.currentLevel;

    // Level clear bonus
    int levelBonus = (levelNumber == 1) ? 1000 : 2000;
    addPoints(player, levelBonus, "Level Clear Bonus");

    // No damage bonus
    if (!player.tookDamage)
    {
        int noDamageBonus = (levelNumber == 1) ? 1500 : 2500;
        addPoints(player, noDamageBonus, "No Damage Bonus");
    }

    // Speed bonus based on completion time
    if (levelNumber == 1)
    {
        if (levelTime < 30)
            addPoints(player, 2000, "Speed Demon (<30s)");
        else if (levelTime < 45)
            addPoints(player, 1000, "Fast Clear (<45s)");
        else if (levelTime < 60)
            addPoints(player, 500, "Good Speed (<60s)");
    }
    else
    {
        if (levelTime < 60)
            addPoints(player, 3000, "Speed Demon (<60s)");
        else if (levelTime < 90)
            addPoints(player, 1500, "Fast Clear (<90s)");
        else if (levelTime < 120)
            addPoints(player, 750, "Good Speed (<120s)");
    }

    // All enemies defeated bonus (only works if you track level1EnemiesKilled)
    if (levelNumber == 1 && levelState.level1EnemiesKilled >= levelState.level1TotalEnemies)
    {
        addPoints(player, 500, "All Enemies Defeated Bonus");
    }
}

// Initialize vacuum
void initVacuum(Vacuum &vacuum, int capacity)
{
    vacuum.capturedEnemyTypes = new int[capacity];
    for (int i = 0; i < capacity; i++)
    {
        vacuum.capturedEnemyTypes[i] = -1;
    }
    vacuum.maxCapacity = capacity;
    vacuum.currentCount = 0;
    vacuum.isFull = false;
    vacuum.range = 220.f;
    vacuum.baseRange = 220.f;
    vacuum.suctionForce = 5.0f;
    vacuum.baseSuctionForce = 5.0f;
    vacuum.captureDistance = 30.f;
    vacuum.angle = 0.f;
    vacuum.isActive = false;

    if (!vacuum.vacuumTexture.loadFromFile("Assets/vaccum.png"))
    {
        cout << "Warning: Could not load Assets/vaccum.png" << endl;
    }
    vacuum.vacuumSprite.setTexture(vacuum.vacuumTexture);
    vacuum.vacuumSprite.setOrigin(vacuum.vacuumTexture.getSize().x / 2.f, vacuum.vacuumTexture.getSize().y / 2.f);
    vacuum.vacuumSprite.setScale(1.f, 1.f);
}

// Initialize thrown enemy cluster
void initThrownEnemyCluster(ThrownEnemyCluster &cluster, int maxEnemies)
{
    cluster.enemyTypes = new int[maxEnemies];
    for (int i = 0; i < maxEnemies; i++)
    {
        cluster.enemyTypes[i] = -1;
    }
    cluster.maxEnemies = maxEnemies;
    cluster.enemyCount = 0;
    cluster.active = false;
    cluster.x = 0;
    cluster.y = 0;
    cluster.velocityX = 0;
    cluster.velocityY = 0;
    cluster.radius = 30.0f;
    cluster.isBouncing = false;
    cluster.bounceTimer = 0;
    cluster.rotationAngle = 0;
    cluster.rotationSpeed = 2.0f;

    // Load throw textures for each enemy type
    if (!cluster.throwTextures[TYPE_GHOST].loadFromFile("Assets/ghostThrow.png"))
    {
        cout << "Warning: Could not load ghostThrow.png" << endl;
    }
    if (!cluster.throwTextures[TYPE_SKELETON].loadFromFile("Assets/skeltonThrow.png"))
    {
        cout << "Warning: Could not load skeltonThrow.png" << endl;
    }
    if (!cluster.throwTextures[TYPE_INVISIBLE].loadFromFile("Assets/invisibleThrow.png"))
    {
        cout << "Warning: Could not load invisibleThrow.png" << endl;
    }
    if (!cluster.throwTextures[TYPE_CHELNOV].loadFromFile("Assets/chelnovThrow.png"))
    {
        cout << "Warning: Could not load chelnovThrow.png" << endl;
    }
    if (!cluster.throwTextures[TYPE_MINION].loadFromFile("Assets/min1.png"))
    {
        cout << "Warning: Could not load min1.png" << endl;
    }
}

// Initialize UI elements
void initUI(GameUI &ui)
{
    if (ui.font.loadFromFile("Assets/arial.ttf"))
    {
        ui.playerInfo.setFont(ui.font);
        ui.playerInfo.setCharacterSize(18);
        ui.playerInfo.setFillColor(Color::White);
        ui.playerInfo.setOutlineColor(Color::Black);
        ui.playerInfo.setOutlineThickness(1);
        ui.playerInfo.setPosition(10, 10);

        ui.levelInfo.setFont(ui.font);
        ui.levelInfo.setCharacterSize(20);
        ui.levelInfo.setFillColor(Color::Yellow);
        ui.levelInfo.setOutlineColor(Color::Black);
        ui.levelInfo.setOutlineThickness(1);
        ui.levelInfo.setPosition(screen_x - 200, 10);

        ui.scoreInfo.setFont(ui.font);
        ui.scoreInfo.setCharacterSize(24);
        ui.scoreInfo.setFillColor(Color::Cyan);
        ui.scoreInfo.setOutlineColor(Color::Black);
        ui.scoreInfo.setOutlineThickness(1);
        ui.scoreInfo.setPosition(screen_x / 2 - 100, 10);

        ui.comboInfo.setFont(ui.font);
        ui.comboInfo.setCharacterSize(22);
        ui.comboInfo.setFillColor(Color::Magenta);
        ui.comboInfo.setOutlineColor(Color::Black);
        ui.comboInfo.setOutlineThickness(1);
        ui.comboInfo.setPosition(screen_x / 2 - 100, 40);
    }
}

// Make sprite face right by flipping it
void orientSpriteFacingRight(Sprite &s, int width)
{
    Vector2f sc = s.getScale();
    sc.x = -fabs(sc.x);
    s.setScale(sc);
    s.setOrigin((float)width, 0.f);
}

// Make sprite face left (normal orientation)
void orientSpriteFacingLeft(Sprite &s, int width)
{
    Vector2f sc = s.getScale();
    sc.x = fabs(sc.x);
    s.setScale(sc);
    s.setOrigin(0.f, 0.f);
}

// Initialize player with chosen character
void initPlayer(Player &player, int characterChoice)
{
    player.isAlive = true;
    player.lives = 3;
    player.onGround = false;
    player.facingRight = true;
    player.isJumping = false;
    player.velocityX = 0;
    player.velocityY = 0;
    player.characterType = characterChoice;
    player.totalPoints = 0;
    player.comboStreak = 0;
    player.tookDamage = false;
    player.levelStartTime = 0;
    player.killStreak = 0;
    player.lastKillTime = 0;
    player.aerialDefeats = 0;
    player.isVacuuming = false;

    if (characterChoice == 1) // Yellow character (fast)
    {
        player.speed = 7.5f;
        player.baseSpeed = 7.5f;
        player.jumpStrength = -22.0f;
        player.height = 64;
        player.width = 40;
        if (player.texture.loadFromFile("Assets/yellow.png"))
        {
            player.sprite.setTexture(player.texture);
            player.sprite.setTextureRect(IntRect(0, 0, 40, 64));
        }
        else
        {
            cout << "Warning: Could not load yellow.png" << endl;
        }
    }
    else // Green character (strong)
    {
        player.speed = 5.0f;
        player.baseSpeed = 5.0f;
        player.jumpStrength = -20.0f;
        player.height = 64;
        player.width = 50;
        if (player.texture.loadFromFile("Assets/green.png"))
        {
            player.sprite.setTexture(player.texture);
            player.sprite.setTextureRect(IntRect(0, 0, 50, 64));
        }
        else
        {
            cout << "Warning: Could not load green.png" << endl;
        }
    }

    player.sprite.setScale(1.2f, 1.2f);
    if (player.facingRight)
        orientSpriteFacingRight(player.sprite, player.width);
    else
        orientSpriteFacingLeft(player.sprite, player.width);
    player.sprite.setPosition(player.x, player.y);
}

// Initialize enemy with specific type and position
void initEnemy(Enemy &enemy, int type, float x, float y)
{
    enemy.x = x;
    enemy.y = y;
    enemy.originalY = y;
    enemy.velocityX = 0.0f;
    enemy.velocityY = 0.0f;
    enemy.active = true;
    enemy.facingRight = true;
    enemy.type = type;
    enemy.shootTimer = 0.f;
    enemy.pauseTimer = 0.f;
    enemy.pauseDuration = 0.f;
    enemy.paused = false;
    enemy.invisTimer = 0.f;
    enemy.invisDuration = 0.f;
    enemy.visible = true;
    enemy.canBeCaptured = true;
    enemy.windupTimer = 0.f;
    enemy.inWindup = false;
    enemy.isBeingSucked = false;

    // Set properties based on enemy type
    if (type == TYPE_GHOST)
    {
        enemy.width = 63;
        enemy.height = 60;
        enemy.velocityX = 0.8f;
        if (enemy.texture.loadFromFile("Assets/ghost.png"))
        {
            enemy.sprite.setTexture(enemy.texture);
            enemy.sprite.setTextureRect(IntRect(0, 0, enemy.width, enemy.height));
            enemy.sprite.setScale(0.9f, 0.9f);
        }
        else
        {
            cout << "Warning: Could not load ghost.png" << endl;
        }
    }
    else if (type == TYPE_SKELETON)
    {
        enemy.width = 43;
        enemy.height = 64;
        enemy.velocityX = 1.6f;
        if (enemy.texture.loadFromFile("Assets/skelton.png"))
        {
            enemy.sprite.setTexture(enemy.texture);
            enemy.sprite.setTextureRect(IntRect(0, 0, enemy.width, enemy.height));
            enemy.sprite.setScale(1.1f, 1.1f);
        }
        else
        {
            cout << "Warning: Could not load skelton.png" << endl;
        }
    }
    else if (type == TYPE_INVISIBLE)
    {
        enemy.width = 39;
        enemy.height = 64;
        enemy.velocityX = 1.2f;
        if (enemy.texture.loadFromFile("Assets/invisible.png"))
        {
            enemy.sprite.setTexture(enemy.texture);
            enemy.sprite.setTextureRect(IntRect(0, 0, enemy.width, enemy.height));
            enemy.sprite.setScale(1.1f, 1.1f);
        }
        else
        {
            cout << "Warning: Could not load invisible.png" << endl;
        }
        enemy.invisDuration = 2.0f + (rand() % 3);
    }
    else if (type == TYPE_CHELNOV)
    {
        enemy.width = 43;
        enemy.height = 64;
        enemy.velocityX = 1.4f;
        if (enemy.texture.loadFromFile("Assets/chelnov.png"))
        {
            enemy.sprite.setTexture(enemy.texture);
            enemy.sprite.setTextureRect(IntRect(0, 0, enemy.width, enemy.height));
            enemy.sprite.setScale(1.1f, 1.0f);
        }
        else
        {
            cout << "Warning: Could not load chelnov.png" << endl;
        }
    }
    else if (type == TYPE_MINION)
    {
        enemy.width = 48;
        enemy.height = 48;
        enemy.velocityX = (rand() % 2 == 0 ? -1.4f : 1.4f);
        if (enemy.texture.loadFromFile("Assets/min1.png"))
        {
            enemy.sprite.setTexture(enemy.texture);
            enemy.sprite.setTextureRect(IntRect(0, 0, enemy.width, enemy.height));
            enemy.sprite.setScale(1.0f, 1.0f);
        }
        else
        {
            cout << "Warning: Could not load Assets/min1.png" << endl;
        }
    }

    // Set sprite orientation and position
    if (enemy.facingRight)
        orientSpriteFacingRight(enemy.sprite, enemy.width);
    else
        orientSpriteFacingLeft(enemy.sprite, enemy.width);
    enemy.sprite.setPosition(enemy.x, enemy.y);
}

// Initialize bullet
void initBullet(Bullet &bullet)
{
    bullet.active = false;
    bullet.x = 0;
    bullet.y = 0;
    bullet.velocityX = 0;
    bullet.velocityY = 0;
    bullet.direction = 0;
    bullet.width = 15;
    bullet.height = 15;

    if (!bullet.texture.loadFromFile("Assets/bullet.png"))
    {
        cout << "Warning: Could not load bullet.png - using placeholder" << endl;
        bullet.sprite.setTextureRect(IntRect(0, 0, bullet.width, bullet.height));
        bullet.sprite.setColor(Color::Red);
    }
    else
    {
        bullet.sprite.setTexture(bullet.texture);
        bullet.sprite.setScale(0.8f, 0.8f);
    }
}

// Initialize thrown enemy projectile
void initThrownEnemy(ThrownEnemy &thrown, int type, float x, float y, float vx, float vy)
{
    thrown.type = type;
    thrown.x = x;
    thrown.y = y;
    thrown.velocityX = vx;
    thrown.velocityY = vy;
    thrown.active = true;
    thrown.width = 30;
    thrown.height = 30;
    thrown.isRolling = false;

    // Load appropriate texture based on enemy type
    if (type == TYPE_GHOST)
    {
        thrown.texture.loadFromFile("Assets/ghostThrow.png");
    }
    else if (type == TYPE_SKELETON)
    {
        thrown.texture.loadFromFile("Assets/skeltonThrow.png");
    }
    else if (type == TYPE_INVISIBLE)
    {
        thrown.texture.loadFromFile("Assets/invisibleThrow.png");
    }
    else if (type == TYPE_CHELNOV)
    {
        thrown.texture.loadFromFile("Assets/chelnovThrow.png");
    }
    else if (type == TYPE_MINION)
    {
        thrown.texture.loadFromFile("Assets/min1.png");
    }
    thrown.sprite.setTexture(thrown.texture);
    thrown.sprite.setScale(0.8f, 0.8f);
}

// Initialize power-up
void initPowerUp(PowerUp &powerup, int type, float x, float y)
{
    powerup.x = x;
    powerup.y = y;
    powerup.type = type;
    powerup.active = true;
    powerup.floatTimer = 0;
    powerup.width = 32;
    powerup.height = 32;
    powerup.duration = 10.0f;
    powerup.timer = 0;

    // Determine texture file based on power-up type
    string textureFile;
    switch (type)
    {
    case POWERUP_SPEED:
        textureFile = "Assets/speed.png";
        break;
    case POWERUP_RANGE:
        textureFile = "Assets/range.png";
        break;
    case POWERUP_POWER:
        textureFile = "Assets/power.png";
        break;
    case POWERUP_LIFE:
        textureFile = "Assets/life.png";
        break;
    }

    // Load texture or create colored placeholder
    if (!powerup.texture.loadFromFile(textureFile))
    {
        cout << "Warning: Could not load " << textureFile << " - using colored square" << endl;
        powerup.sprite.setTextureRect(IntRect(0, 0, 32, 32));
        switch (type)
        {
        case POWERUP_SPEED:
            powerup.sprite.setColor(Color::Green);
            break;
        case POWERUP_RANGE:
            powerup.sprite.setColor(Color::Blue);
            break;
        case POWERUP_POWER:
            powerup.sprite.setColor(Color::Red);
            break;
        case POWERUP_LIFE:
            powerup.sprite.setColor(Color::Yellow);
            break;
        }
    }
    else
    {
        powerup.sprite.setTexture(powerup.texture);
    }

    powerup.sprite.setScale(0.5, 0.5);
}

void initBoss(Boss &boss)
{
    boss.width  = 96;
    boss.height = 96;

    // row of the boss platform in the grid
    int platformRow = 3;                 // boss stands above row 3
    float platformY = platformRow * 64.f;

    // top-left of boss (collision box)
    boss.x = screen_x / 2.f - boss.width / 2.f;
    boss.y = platformY - boss.height;    // boss sits ON the platform, not inside it

    boss.maxHealth = 8;
    boss.health    = boss.maxHealth;
    boss.active    = true;
    boss.enraged   = false;
    boss.moveTimer = 0;
    boss.moveDir   = 1;
    boss.spawnTimer    = 0;
    boss.spawnInterval = 2.5f;

    if (!boss.texture.loadFromFile("Assets/Octopus.png"))
        cout << "Warning: Could not load Assets/Octopus.png" << endl;

    boss.sprite.setTexture(boss.texture);
    boss.sprite.setOrigin(boss.width / 2.f, boss.height / 2.f);
    boss.sprite.setPosition(boss.x + boss.width / 2.f,
                            boss.y + boss.height / 2.f);
}


void initTentacleManager(TentacleManager &tm)
{
    tm.tentacles = nullptr;
    tm.count     = 0;
    if (!tm.texture.loadFromFile("Assets/Tentacles.png"))
        cout << "Warning: Could not load Assets/Tentacles.png" << endl;
}

void clearTentacles(TentacleManager &tm)
{
    if (tm.tentacles != nullptr)
    {
        delete[] tm.tentacles;
        tm.tentacles = nullptr;
    }
    tm.count = 0;
}

// dynamic resize, like vacuum
void spawnTentacle(TentacleManager &tm)
{
    int newCount = tm.count + 1;
    Tentacle *newArr = new Tentacle[newCount];

    for (int i = 0; i < tm.count; i++)
        newArr[i] = tm.tentacles[i];

    float x = 64.f + (float)(rand() % (screen_x - 128));
    float y = screen_y - 64.f * 2; // from ground up

    newArr[newCount - 1].x = x;
    newArr[newCount - 1].y = y;
    newArr[newCount - 1].width  = 39;
    newArr[newCount - 1].height = 168;
    newArr[newCount - 1].active = true;

    newArr[newCount - 1].sprite.setTexture(tm.texture);
    newArr[newCount - 1].sprite.setPosition(x, y);

    if (tm.tentacles != nullptr)
        delete[] tm.tentacles;

    tm.tentacles = newArr;
    tm.count     = newCount;
}

void updateBoss(Boss &boss, TentacleManager &tm, float dt)
{
    if (!boss.active) return;

    // simple left-right move
    boss.moveTimer += dt;
    boss.x += boss.moveDir * 80.f * dt;

    if (boss.x < 100.f)
        boss.moveDir = 1.f;
    else if (boss.x + boss.width > screen_x - 100.f)
        boss.moveDir = -1.f;

    // spawn tentacles regularly
    boss.spawnTimer += dt;
    if (boss.spawnTimer >= boss.spawnInterval)
    {
        boss.spawnTimer = 0.f;
        spawnTentacle(tm);
    }

    // enraged (faster) when low HP
    if (!boss.enraged && boss.health <= boss.maxHealth / 2)
    {
        boss.enraged = true;
        boss.spawnInterval = 1.5f;
    }

    boss.sprite.setPosition(boss.x + boss.width / 2.f, boss.y + boss.height / 2.f);
}

void updateTentacles(TentacleManager &tm, float /*dt*/)
{
    for (int i = 0; i < tm.count; i++)
    {
        if (!tm.tentacles[i].active) continue;
        tm.tentacles[i].sprite.setPosition(tm.tentacles[i].x, tm.tentacles[i].y);
    }
}

void drawTentacles(RenderWindow &window, TentacleManager &tm)
{
    for (int i = 0; i < tm.count; i++)
    {
        if (!tm.tentacles[i].active) continue;
        window.draw(tm.tentacles[i].sprite);
    }
}

// Initialize level grid
void initLevelGrid(LevelGrid &level, int cellSize)
{
    level.height = 14;
    level.width = 18;
    level.cellSize = cellSize;

    // Allocate memory for grid
    level.grid = new char *[level.height];
    for (int i = 0; i < level.height; i++)
    {
        level.grid[i] = new char[level.width];
        for (int j = 0; j < level.width; j++)
        {
            level.grid[i][j] = ' ';
        }
    }

    // Load textures
    if (!level.blockTexture.loadFromFile("Assets/block1.png"))
    {
        cout << "Error loading block texture!" << endl;
    }
    level.blockSprite.setTexture(level.blockTexture);

    if (!level.platformTexture.loadFromFile("Assets/platform.png"))
    {
        level.platformTexture = level.blockTexture;
    }
    level.platformSprite.setTexture(level.platformTexture);

    if (!level.backgroundTexture.loadFromFile("Assets/bg.png"))
    {
        cout << "Error loading background texture!" << endl;
    }
    level.backgroundSprite.setTexture(level.backgroundTexture);
}

// Create level 1 layout
void createLevel1(LevelGrid &level)
{
    // Border walls
    for (int j = 0; j < level.width; j++)
    {
        level.grid[0][j] = '#';
        level.grid[level.height - 1][j] = '#';
    }
    for (int i = 1; i < level.height - 1; i++)
    {
        level.grid[i][0] = '#';
        level.grid[i][level.width - 1] = '#';
    }

    // Horizontal platforms
    for (int j = 3; j <= 14; j++)
    {
        level.grid[3][j] = '#';
        level.grid[10][j] = '#';
    }

    // Additional platforms
    level.grid[5][1] = '#';
    level.grid[5][16] = '#';

    level.grid[7][1] = '#';
    level.grid[7][2] = '#';
    level.grid[7][3] = '#';
    level.grid[7][4] = '#';

    level.grid[8][7] = '#';
    level.grid[8][8] = '#';
    level.grid[8][9] = '#';
    level.grid[8][10] = '#';
    level.grid[6][7] = '#';
    level.grid[6][8] = '#';
    level.grid[6][9] = '#';
    level.grid[6][10] = '#';

    level.grid[7][13] = '#';
    level.grid[7][14] = '#';
    level.grid[7][15] = '#';
    level.grid[7][16] = '#';

    level.grid[12][1] = '#';
    level.grid[12][2] = '#';
    level.grid[12][15] = '#';
    level.grid[12][16] = '#';
}

// Create level 2 layout
void createLevel2(LevelGrid &level)
{
    // Clear grid
    for (int i = 0; i < level.height; i++)
    {
        for (int j = 0; j < level.width; j++)
        {
            level.grid[i][j] = ' ';
        }
    }

    // Border walls
    for (int j = 0; j < level.width; j++)
    {
        level.grid[0][j] = '#';
        level.grid[level.height - 1][j] = '#';
    }
    for (int i = 1; i < level.height - 1; i++)
    {
        level.grid[i][0] = '#';
        level.grid[i][level.width - 1] = '#';
    }

    // Horizontal platforms
    for (int j = 4; j <= 13; j++)
    {
        level.grid[2][j] = '#';
        level.grid[4][j] = '#';
        level.grid[6][j] = '#';
        level.grid[8][j] = '#';
        level.grid[10][j] = '#';
        level.grid[12][j] = '#';
    }

    // Diagonal platforms
    for (int i = 0; i < 4; i++)
    {
        int startRow = 5 + i;
        int startCol = 4 + i;
        for (int j = 0; j < 6; j++)
        {
            if (startRow + j < level.height - 1 && startCol + j < level.width - 1)
            {
                level.grid[startRow + j][startCol + j] = '#';
            }
        }
    }

    // Additional platforms
    level.grid[3][3] = '#';
    level.grid[5][1] = '#';
    level.grid[10][1] = '#';
    level.grid[8][3] = '#';
    level.grid[11][14] = '#';
    level.grid[11][15] = '#';

    level.grid[4][16] = '#';
    level.grid[8][16] = '#';
    level.grid[6][14] = '#';
}

// Boss level layout
void createBossLevel(LevelGrid &level)
{
    // Clear everything
    for (int i = 0; i < level.height; i++)
    {
        for (int j = 0; j < level.width; j++)
        {
            level.grid[i][j] = ' ';
        }
    }

    // Border walls (same as other levels)
    for (int j = 0; j < level.width; j++)
    {
        level.grid[0][j] = '#';                          // top
        level.grid[level.height - 1][j] = '#';           // bottom
    }
    for (int i = 1; i < level.height - 1; i++)
    {
        level.grid[i][0] = '#';                          // left
        level.grid[i][level.width - 1] = '#';            // right
    }

    // Extra "ground" row one above the bottom to stand on
    int row = level.height - 2;                          // 12
    for (int j = 1; j < level.width - 1; j++)
        level.grid[row][j] = '#';

    // Now build a staircase of platforms going up:
    // each step is 2 rows higher, slightly narrower,
    // so your jump can always reach the next one.

    row = level.height - 4;                              // 10
    for (int j = 2; j < level.width - 2; j++)
        level.grid[row][j] = '#';

    row = level.height - 6;                              // 8
    for (int j = 3; j < level.width - 3; j++)
        level.grid[row][j] = '#';

    row = level.height - 8;                              // 6
    for (int j = 4; j < level.width - 4; j++)
        level.grid[row][j] = '#';

    row = level.height - 10;                             // 4
    for (int j = 5; j < level.width - 5; j++)
        level.grid[row][j] = '#';

    row = level.height - 12;                             // 2
    for (int j = 6; j < level.width - 6; j++)
        level.grid[row][j] = '#';

    // This gives you:
    // row 12: wide platform
    // row 10: a bit shorter
    // row  8: shorter
    // row  6: shorter
    // row  4: shorter
    // row  2: top platform under the boss
}


// Display level on screen
void displayLevel(RenderWindow &window, LevelGrid &level)
{
    window.draw(level.backgroundSprite);

    for (int i = 0; i < level.height; i++)
    {
        for (int j = 0; j < level.width; j++)
        {
            if (level.grid[i][j] == '#')
            {
                if (i > 0 && i < level.height - 1)
                {
                    level.platformSprite.setPosition(j * level.cellSize, i * level.cellSize);
                    window.draw(level.platformSprite);
                }
                else
                {
                    level.blockSprite.setPosition(j * level.cellSize, i * level.cellSize);
                    window.draw(level.blockSprite);
                }
            }
        }
    }
}

// Check if a tile is solid (contains a platform/wall)
bool tileSolid(LevelGrid &level, int gridY, int gridX)
{
    if (gridY < 0 || gridY >= level.height || gridX < 0 || gridX >= level.width)
        return false;
    return level.grid[gridY][gridX] == '#';
}

// Check if line between two columns on same row is clear of obstacles
bool clearLineBetween(LevelGrid &level, int row, int colA, int colB)
{
    if (row < 0 || row >= level.height)
        return false;

    int start = min(colA, colB) + 1;
    int end = max(colA, colB) - 1;

    for (int c = start; c <= end; c++)
    {
        if (c >= 0 && c < level.width && level.grid[row][c] == '#')
            return false;
    }
    return true;
}

// Update enemy physics (movement and platform boundaries)
void updateEnemyPhysics(Enemy &enemy, LevelGrid &level, Physics &physics)
{
    if (!enemy.active || enemy.isBeingSucked)
        return;

    float newX = enemy.x + enemy.velocityX;
    enemy.y = enemy.originalY; // Keep original Y position

    // Reverse direction at screen edges
    if (enemy.velocityX < 0 && newX < 0)
    {
        enemy.velocityX = -enemy.velocityX;
        enemy.facingRight = true;
        newX = 0;
    }
    else if (enemy.velocityX > 0 && newX + enemy.width > screen_x)
    {
        enemy.velocityX = -enemy.velocityX;
        enemy.facingRight = false;
        newX = screen_x - enemy.width;
    }

    // Check platform below enemy
    int gridYBelow = (int)((enemy.originalY + enemy.height) / level.cellSize);
    if (gridYBelow < 0 || gridYBelow >= level.height)
    {
        enemy.x = newX;
        enemy.sprite.setPosition(enemy.x, enemy.y);
        return;
    }

    // Check if platform exists under left and right sides
    int leftGridX = (int)(newX / level.cellSize);
    int rightGridX = (int)((newX + enemy.width) / level.cellSize);

    bool hasPlatformUnderLeft = false;
    bool hasPlatformUnderRight = false;

    if (leftGridX >= 0 && leftGridX < level.width)
        hasPlatformUnderLeft = (level.grid[gridYBelow][leftGridX] == '#');

    if (rightGridX >= 0 && rightGridX < level.width)
        hasPlatformUnderRight = (level.grid[gridYBelow][rightGridX] == '#');

    // Reverse direction if reaching platform edge
    if (enemy.velocityX < 0 && !hasPlatformUnderLeft)
    {
        enemy.velocityX = -enemy.velocityX;
        enemy.facingRight = true;
        newX = enemy.x;
    }
    else if (enemy.velocityX > 0 && !hasPlatformUnderRight)
    {
        enemy.velocityX = -enemy.velocityX;
        enemy.facingRight = false;
        newX = enemy.x;
    }

    enemy.x = newX;

    // Keep within screen bounds
    if (enemy.x < 0)
        enemy.x = 0;
    if (enemy.x + enemy.width > screen_x)
        enemy.x = screen_x - enemy.width;

    // Update sprite position and orientation
    enemy.sprite.setPosition(enemy.x, enemy.y);
    if (enemy.facingRight)
        orientSpriteFacingRight(enemy.sprite, enemy.width);
    else
        orientSpriteFacingLeft(enemy.sprite, enemy.width);
}

// Update player physics including movement, jumping, and collision
void updatePlayerPhysics(Player &player, LevelGrid &level, Physics &physics, LevelState &levelState, Clock &levelClock)
{
    if (!player.isAlive)
        return;

    // Handle vacuuming state
    if (player.isVacuuming)
    {
        player.velocityX = 0;
        player.velocityY = 0;
    }
    else
    {
        // Apply gravity when not on ground
        if (!player.onGround)
        {
            player.velocityY += physics.gravity;
            if (player.velocityY > physics.terminalVelocity)
                player.velocityY = physics.terminalVelocity;
        }
    }

    // Calculate new position
    float newX = player.x + player.velocityX;
    float newY = player.y + player.velocityY;

    // Check left collision
    if (player.velocityX < 0)
    {
        int leftGridX = (int)newX / level.cellSize;
        int gridYTop = (int)(player.y + 10) / level.cellSize;
        int gridYBottom = (int)(player.y + player.height - 10) / level.cellSize;

        if (leftGridX >= 0 && (tileSolid(level, gridYTop, leftGridX) || tileSolid(level, gridYBottom, leftGridX)))
        {
            newX = (leftGridX + 1) * level.cellSize;
            player.velocityX = 0;
        }
    }
    // Check right collision
    else if (player.velocityX > 0)
    {
        int rightGridX = (int)(newX + player.width) / level.cellSize;
        int gridYTop = (int)(player.y + 10) / level.cellSize;
        int gridYBottom = (int)(player.y + player.height - 10) / level.cellSize;

        if (rightGridX < level.width && (tileSolid(level, gridYTop, rightGridX) || tileSolid(level, gridYBottom, rightGridX)))
        {
            newX = rightGridX * level.cellSize - player.width;
            player.velocityX = 0;
        }
    }

    player.onGround = false;

    // Check downward collision (landing on ground)
    if (player.velocityY > 0)
    {
        int feetGridY = (int)(newY + player.height) / level.cellSize;
        int leftGridX = (int)(player.x + 5) / level.cellSize;
        int rightGridX = (int)(player.x + player.width - 5) / level.cellSize;

        if (feetGridY < level.height)
        {
            if ((leftGridX >= 0 && tileSolid(level, feetGridY, leftGridX)) ||
                (rightGridX < level.width && tileSolid(level, feetGridY, rightGridX)))
            {
                newY = feetGridY * level.cellSize - player.height;
                player.velocityY = 0;
                player.onGround = true;
                player.isJumping = false;
            }
        }
    }
    // Check upward collision (hitting ceiling)
    else if (player.velocityY < 0)
    {
        int headGridY = (int)newY / level.cellSize;
        int leftGridX = (int)(player.x + 5) / level.cellSize;
        int rightGridX = (int)(player.x + player.width - 5) / level.cellSize;

        if (headGridY >= 0)
        {
            if ((leftGridX >= 0 && tileSolid(level, headGridY, leftGridX)) ||
                (rightGridX < level.width && tileSolid(level, headGridY, rightGridX)))
            {
                newY = (headGridY + 1) * level.cellSize;
                player.velocityY = 0;
            }
        }
    }

    player.x = newX;
    player.y = newY;

    // Keep player within screen bounds
    if (player.x < 0)
        player.x = 0;
    if (player.x + player.width > screen_x)
        player.x = screen_x - player.width;
    if (player.y < 0)
    {
        player.y = 0;
        player.velocityY = 0;
    }
    if (player.y + player.height > screen_y)
    {
        player.y = screen_y - player.height;
        player.velocityY = 0;
        player.onGround = true;
    }

    // Level 2 sliding effect when on ground and not moving
    if (levelState.currentLevel == 2 && player.onGround && !player.isVacuuming)
    {
        // Check if player is not pressing movement keys
        bool notMoving = !Keyboard::isKeyPressed(Keyboard::Left) &&
                         !Keyboard::isKeyPressed(Keyboard::A) &&
                         !Keyboard::isKeyPressed(Keyboard::Right) &&
                         !Keyboard::isKeyPressed(Keyboard::D);

        if (notMoving)
        {
            // Apply sliding force to the right
            player.x += 0.6f;

            // Check wall collision during slide
            int rightGridX = (int)(player.x + player.width) / level.cellSize;
            int gridYTop = (int)(player.y + 10) / level.cellSize;
            int gridYBottom = (int)(player.y + player.height - 10) / level.cellSize;

            if (rightGridX < level.width && (tileSolid(level, gridYTop, rightGridX) || tileSolid(level, gridYBottom, rightGridX)))
            {
                player.x = rightGridX * level.cellSize - player.width;
            }

            // Keep within screen bounds
            if (player.x + player.width > screen_x)
                player.x = screen_x - player.width;
        }
    }

    // Update sprite position and orientation
    player.sprite.setPosition(player.x, player.y);
    if (player.facingRight)
        orientSpriteFacingRight(player.sprite, player.width);
    else
        orientSpriteFacingLeft(player.sprite, player.width);
}

// Update all enemies including their AI and shooting
void updateEnemies(Enemy enemies[], int enemyCount, LevelGrid &level, Physics &physics,
                   Player &player, Bullet bullets[], int maxBullets, float deltaTime)
{
    for (int i = 0; i < enemyCount; i++)
    {
        Enemy &e = enemies[i];
        if (!e.active)
            continue;

        if (!e.isBeingSucked)
        {
            // Ghost behavior: random direction changes
            if (e.type == TYPE_GHOST)
            {
                if (rand() % 800 < 4)
                {
                    e.velocityX = -e.velocityX;
                    e.facingRight = !e.facingRight;
                }
            }
            // Skeleton behavior: occasional pauses
            else if (e.type == TYPE_SKELETON)
            {
                if (!e.paused && rand() % 1000 < 6)
                {
                    e.paused = true;
                    e.pauseDuration = 0.4f + (rand() % 100) / 100.0f;
                    e.pauseTimer = 0.f;
                }
                if (e.paused)
                {
                    e.pauseTimer += deltaTime;
                    if (e.pauseTimer >= e.pauseDuration)
                    {
                        e.paused = false;
                        if (rand() % 2 == 0)
                            e.velocityX = -e.velocityX;
                    }
                }
            }
            // Invisible Man behavior: teleportation and invisibility
            else if (e.type == TYPE_INVISIBLE)
            {
                e.invisTimer += deltaTime;
                if (e.invisTimer >= e.invisDuration)
                {
                    // Find platform to teleport to
                    int gridYBelow = (int)((e.y + e.height) / level.cellSize);
                    int centerCol = (int)(e.x + e.width / 2) / level.cellSize;
                    int leftCol = centerCol, rightCol = centerCol;

                    // Find platform boundaries
                    while (leftCol - 1 >= 0 && level.grid[gridYBelow][leftCol - 1] == '#')
                        leftCol--;
                    while (rightCol + 1 < level.width && level.grid[gridYBelow][rightCol + 1] == '#')
                        rightCol++;

                    // Teleport to random position on platform
                    if (rightCol > leftCol)
                    {
                        int targetCol = leftCol + (rand() % (rightCol - leftCol + 1));
                        float targetX = targetCol * level.cellSize + (level.cellSize - e.width) / 2.0f;
                        e.x = targetX;
                        e.originalY = e.y;
                    }

                    // Reset invisibility timer
                    e.invisDuration = 2.0f + (rand() % 3);
                    e.invisTimer = 0.f;
                    e.visible = true;
                }

                // Toggle visibility for blinking effect
                if ((int)(e.invisTimer * 4) % 2 == 0)
                    e.visible = false;
                else
                    e.visible = true;
            }
            // Chelnov behavior: shooting at player
            else if (e.type == TYPE_CHELNOV)
            {
                // Increment shoot timer
                e.shootTimer += deltaTime;

                // Check if ready to shoot
                if (!e.inWindup && e.shootTimer >= 4.0f)
                {
                    // Reset timer immediately to prevent multiple checks
                    e.shootTimer = 0.f;

                    // Find platform below enemy
                    int enemyPlatformRow = -1;
                    int enemyFeetY = (int)((e.y + e.height) / level.cellSize);
                    if (enemyFeetY < level.height)
                    {
                        int enemyCenterX = (int)((e.x + e.width / 2) / level.cellSize);
                        if (enemyCenterX >= 0 && enemyCenterX < level.width &&
                            level.grid[enemyFeetY][enemyCenterX] == '#')
                        {
                            enemyPlatformRow = enemyFeetY;
                        }
                    }

                    // Find platform below player
                    int playerPlatformRow = -1;
                    int playerFeetY = (int)((player.y + player.height) / level.cellSize);
                    if (playerFeetY < level.height)
                    {
                        int playerCenterX = (int)((player.x + player.width / 2) / level.cellSize);
                        if (playerCenterX >= 0 && playerCenterX < level.width &&
                            level.grid[playerFeetY][playerCenterX] == '#')
                        {
                            playerPlatformRow = playerFeetY;
                        }
                    }

                    // Only shoot if on same platform as player
                    if (enemyPlatformRow == playerPlatformRow && enemyPlatformRow != -1)
                    {
                        // Check if facing player
                        bool facingPlayer = (e.facingRight && player.x > e.x) ||
                                            (!e.facingRight && player.x < e.x);

                        if (facingPlayer)
                        {
                            float distance = fabs(player.x - e.x);
                            if (distance <= 450.0f) // Shooting range
                            {
                                int enemyCol = (int)((e.x + e.width / 2) / level.cellSize);
                                int playerCol = (int)((player.x + player.width / 2) / level.cellSize);

                                // Check if line of sight is clear
                                if (clearLineBetween(level, enemyPlatformRow, enemyCol, playerCol))
                                {
                                    // Start windup for shooting
                                    e.facingRight = (player.x > e.x);
                                    e.inWindup = true;
                                    e.windupTimer = 0.f;
                                    e.canBeCaptured = false;
                                    e.velocityX = 0.f;
                                }
                            }
                        }
                    }
                }

                // Handle windup and shooting
                if (e.inWindup)
                {
                    e.windupTimer += deltaTime;
                    if (e.windupTimer >= 1.0f)
                    {
                        // Find available bullet slot and fire
                        for (int b = 0; b < maxBullets; b++)
                        {
                            if (!bullets[b].active)
                            {
                                bullets[b].active = true;
                                bullets[b].x = e.x + (e.facingRight ? e.width : 0);
                                bullets[b].y = e.y + e.height / 2;
                                float bulletSpeed = 5.5f;

                                if (!bullets[b].texture.loadFromFile("Assets/bullet.png"))
                                {
                                    bullets[b].sprite.setTextureRect(IntRect(0, 0, 10, 10));
                                }
                                else
                                {
                                    bullets[b].sprite.setTexture(bullets[b].texture);
                                    bullets[b].sprite.setScale(0.5f, 0.5f);
                                }

                                bullets[b].velocityY = 0.f;
                                bullets[b].velocityX = e.facingRight ? bulletSpeed : -bulletSpeed;
                                bullets[b].direction = e.facingRight ? 0 : 2;
                                break;
                            }
                        }

                        // End windup
                        e.inWindup = false;
                        e.canBeCaptured = true;
                        e.shootTimer = 0.f; // Reset timer after shooting
                        e.velocityX = (e.facingRight ? 1.4f : -1.4f);
                    }
                }
            }

            // Update physics (don't move during windup or pause)
            if (!e.paused && !e.isBeingSucked && !e.inWindup)
            {
                updateEnemyPhysics(e, level, physics);
            }
            else
            {
                e.sprite.setPosition(e.x, e.y);
                if (e.facingRight)
                    orientSpriteFacingRight(e.sprite, e.width);
                else
                    orientSpriteFacingLeft(e.sprite, e.width);
            }
        }

        // Handle invisibility visual effect
        if (e.type == TYPE_INVISIBLE)
        {
            if (e.visible)
                e.sprite.setColor(Color(255, 255, 255, 255));
            else
                e.sprite.setColor(Color(255, 255, 255, 90));
        }
        else
        {
            e.sprite.setColor(Color::White);
        }
    }
}

// Update bullet positions and check collisions
void updateBullets(Bullet bullets[], int maxBullets, LevelGrid &level, float deltaTime)
{
    for (int i = 0; i < maxBullets; i++)
    {
        if (!bullets[i].active)
            continue;

        // Move bullet
        bullets[i].x += bullets[i].velocityX;
        bullets[i].y += bullets[i].velocityY;

        // Check collision with level geometry
        int gridX = (int)bullets[i].x / level.cellSize;
        int gridY = (int)bullets[i].y / level.cellSize;

        if (gridX >= 0 && gridX < level.width && gridY >= 0 && gridY < level.height)
        {
            if (level.grid[gridY][gridX] == '#')
            {
                bullets[i].active = false;
                continue;
            }
        }

        // Deactivate if outside screen bounds
        if (bullets[i].x < 0 || bullets[i].x > screen_x || bullets[i].y < 0 || bullets[i].y > screen_y)
        {
            bullets[i].active = false;
        }

        // Update sprite position
        bullets[i].sprite.setPosition(bullets[i].x - bullets[i].width / 2, bullets[i].y - bullets[i].height / 2);
    }
}

// Check rectangle collision between two objects
bool checkCollision(float x1, float y1, int w1, int h1, float x2, float y2, int w2, int h2)
{
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

// Check circle collision between two objects
bool checkCircleCollision(float x1, float y1, float r1, float x2, float y2, float r2)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    float distance = sqrt(dx * dx + dy * dy);
    return distance < (r1 + r2);
}

// Handle player keyboard input
void handlePlayerInput(Player &player, Vacuum &vacuum)
{
    if (!player.isAlive)
        return;

    // Vacuum activation
    if (Keyboard::isKeyPressed(Keyboard::Space))
    {
        if (!vacuum.isFull)
        {
            player.isVacuuming = true;
            vacuum.isActive = true;

            // Set vacuum direction based on WASD keys
            if (Keyboard::isKeyPressed(Keyboard::D))
                vacuum.angle = 0;
            else if (Keyboard::isKeyPressed(Keyboard::A))
                vacuum.angle = 180;
            else if (Keyboard::isKeyPressed(Keyboard::W))
                vacuum.angle = 270;
            else if (Keyboard::isKeyPressed(Keyboard::S))
                vacuum.angle = 90;

            player.velocityX = 0; // Stop movement while vacuuming
        }
    }
    else
    {
        player.isVacuuming = false;
        vacuum.isActive = false;

        float moveSpeed = player.speed;

        // Movement controls
        if (Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A))
        {
            player.velocityX = -moveSpeed;
            player.facingRight = false;
        }
        else if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D))
        {
            player.velocityX = moveSpeed;
            player.facingRight = true;
        }
        else
        {
            player.velocityX = 0;
        }

        // Jumping
        if ((Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W)) && player.onGround)
        {
            player.velocityY = player.jumpStrength;
            player.onGround = false;
            player.isJumping = true;
        }
    }
}

// Apply vacuum suction effect to nearby enemies
void applyVacuumEffect(Vacuum &vacuum, Player &player, Enemy enemies[], int enemyCount, float deltaTime)
{
    if (vacuum.isFull || !vacuum.isActive)
        return;

    // Player center position
    float px = player.x + player.width / 2.0f;
    float py = player.y + player.height / 2.0f;

    // Suction direction based on vacuum angle
    float angleRad = vacuum.angle * 3.14159f / 180.0f;
    float suctionDirX = cos(angleRad);
    float suctionDirY = sin(angleRad);
    (void)suctionDirX;
    (void)suctionDirY;

    // Reset suction state for all enemies
    for (int i = 0; i < enemyCount; i++)
    {
        enemies[i].isBeingSucked = false;
    }

    // Apply suction to each enemy
    for (int i = 0; i < enemyCount; i++)
    {
        Enemy &e = enemies[i];
        if (!e.active || !e.canBeCaptured)
            continue;

        // Enemy center position
        float ex = e.x + e.width / 2.0f;
        float ey = e.y + e.height / 2.0f;
        float dx = ex - px;
        float dy = ey - py;

        // Check if enemy is within range
        float dist = sqrt(dx * dx + dy * dy);
        if (dist > vacuum.range)
            continue;

        // Check if enemy is within vacuum cone
        float angleToEnemy = atan2(dy, dx) * 180.0f / 3.14159f;
        if (angleToEnemy < 0)
            angleToEnemy += 360;

        float angleDiff = fabs(angleToEnemy - vacuum.angle);
        if (angleDiff > 180)
            angleDiff = 360 - angleDiff;

        if (angleDiff > 45) // 45 degree cone
            continue;

        // Apply suction force
        float pull = vacuum.suctionForce * deltaTime * 60.f;
        float nx = (px - ex) / dist;
        float ny = (py - ey) / dist;
        e.x += nx * pull;
        e.y += ny * pull;
        e.sprite.setPosition(e.x, e.y);

        e.isBeingSucked = true;

        // Capture enemy if close enough
        if (dist <= vacuum.captureDistance)
        {
            // Find empty slot in vacuum
            for (int slot = 0; slot < vacuum.maxCapacity; slot++)
            {
                if (vacuum.capturedEnemyTypes[slot] == -1)
                {
                    vacuum.capturedEnemyTypes[slot] = e.type;

                    // Award points for capture
                    int capturePoints = getEnemyCapturePoints(e.type);
                    player.comboStreak++;
                    addPoints(player, capturePoints, "Enemy Captured");

                    // Deactivate enemy
                    e.active = false;
                    e.visible = false;
                    e.paused = true;
                    e.velocityX = 0;
                    e.velocityY = 0;
                    e.isBeingSucked = false;

                    // Update vacuum state
                    vacuum.currentCount++;
                    if (vacuum.currentCount >= vacuum.maxCapacity)
                    {
                        vacuum.isFull = true;
                    }
                    break;
                }
            }
        }
    }
}

// Throw a single captured enemy as projectile
void throwSingleEnemy(Vacuum &vacuum, Player &player, ThrownEnemy thrownEnemies[], int maxThrown, int direction)
{
    if (vacuum.currentCount <= 0)
        return;

    // Find first captured enemy
    int enemyType = -1;
    int slotIndex = -1;
    for (int i = 0; i < vacuum.maxCapacity; i++)
    {
        if (vacuum.capturedEnemyTypes[i] != -1)
        {
            enemyType = vacuum.capturedEnemyTypes[i];
            slotIndex = i;
            break;
        }
    }

    if (enemyType == -1)
        return;

    // Find available thrown enemy slot
    for (int i = 0; i < maxThrown; i++)
    {
        if (!thrownEnemies[i].active)
        {
            float startX = player.x + player.width / 2;
            float startY = player.y + player.height / 2;
            float vx = 0, vy = 0;

            // Set velocity based on direction
            if (direction == -1) // Default: throw in facing direction
            {
                vx = player.facingRight ? 12.0f : -12.0f;
                vy = -5.0f;
                startX = player.x + (player.facingRight ? player.width + 10 : -20);
                startY = player.y + 20;
            }
            else
            {
                switch (direction)
                {
                case 0: // Right
                    vx = 12.0f;
                    vy = 0;
                    break;
                case 1: // Up
                    vx = 0;
                    vy = -12.0f;
                    startY -= 20;
                    break;
                case 2: // Left
                    vx = -12.0f;
                    vy = 0;
                    break;
                case 3: // Down
                    vx = 0;
                    vy = 12.0f;
                    startY += 20;
                    break;
                }
            }

            // Initialize thrown enemy
            initThrownEnemy(thrownEnemies[i], enemyType, startX, startY, vx, vy);

            // Remove from vacuum
            vacuum.capturedEnemyTypes[slotIndex] = -1;
            vacuum.currentCount--;
            vacuum.isFull = false;
            break;
        }
    }
}

// Throw all captured enemies as a cluster
void throwAllEnemies(Vacuum &vacuum, Player &player, ThrownEnemyCluster &cluster)
{
    if (vacuum.currentCount <= 0)
        return;

    // Count captured enemies
    int count = 0;
    for (int i = 0; i < vacuum.maxCapacity; i++)
    {
        if (vacuum.capturedEnemyTypes[i] != -1)
        {
            count++;
        }
    }

    if (count == 0)
        return;

    // Initialize cluster
    cluster.active = true;
    cluster.enemyCount = 0;

    // Transfer enemies from vacuum to cluster
    for (int i = 0; i < vacuum.maxCapacity; i++)
    {
        if (vacuum.capturedEnemyTypes[i] != -1)
        {
            cluster.enemyTypes[cluster.enemyCount] = vacuum.capturedEnemyTypes[i];
            cluster.enemyCount++;
            vacuum.capturedEnemyTypes[i] = -1;
        }
    }

    // Set cluster position and velocity
    cluster.x = player.x + player.width / 2;
    cluster.y = player.y + player.height / 2;
    cluster.velocityX = player.facingRight ? 10.0f : -10.0f;
    cluster.velocityY = -3.0f;
    cluster.radius = 20.0f + (count * 8.0f);

    // Clear vacuum
    vacuum.currentCount = 0;
    vacuum.isFull = false;
}

// Update thrown enemy projectiles
void updateThrownEnemies(ThrownEnemy thrownEnemies[], int maxThrown, Enemy enemies[],
                         int enemyCount, LevelGrid &level, Physics &physics, Player &player,
                         float deltaTime)
{
    for (int i = 0; i < maxThrown; i++)
    {
        if (!thrownEnemies[i].active)
            continue;

        // Apply gravity
        thrownEnemies[i].velocityY += physics.gravity;

        // Update position
        thrownEnemies[i].x += thrownEnemies[i].velocityX;
        thrownEnemies[i].y += thrownEnemies[i].velocityY;

        // Deactivate if outside horizontal bounds
        if (thrownEnemies[i].x < 0 || thrownEnemies[i].x > screen_x - thrownEnemies[i].width)
        {
            thrownEnemies[i].active = false;
            continue;
        }

        // Bounce off bottom of screen
        if (thrownEnemies[i].y + thrownEnemies[i].height >= screen_y)
        {
            thrownEnemies[i].y = screen_y - thrownEnemies[i].height;
            thrownEnemies[i].velocityY = -thrownEnemies[i].velocityY * physics.bounceFactor;
            thrownEnemies[i].isRolling = true;
        }

        // Bounce off top of screen
        if (thrownEnemies[i].y < 0)
        {
            thrownEnemies[i].y = 0;
            thrownEnemies[i].velocityY = -thrownEnemies[i].velocityY * physics.bounceFactor;
        }

        // Check collision with level geometry
        int gridX = (int)(thrownEnemies[i].x + thrownEnemies[i].width / 2) / level.cellSize;
        int gridY = (int)(thrownEnemies[i].y + thrownEnemies[i].height / 2) / level.cellSize;

        int gridXLeft = (int)thrownEnemies[i].x / level.cellSize;
        int gridXRight = (int)(thrownEnemies[i].x + thrownEnemies[i].width) / level.cellSize;

        if (gridXLeft >= 0 && gridXLeft < level.width && gridXRight >= 0 && gridXRight < level.width)
        {
            if (tileSolid(level, gridY, gridXLeft) || tileSolid(level, gridY, gridXRight))
            {
                thrownEnemies[i].active = false;
                continue;
            }
        }

        // Check collision with platform below
        int gridYTop = (int)thrownEnemies[i].y / level.cellSize;
        int gridYBottom = (int)(thrownEnemies[i].y + thrownEnemies[i].height) / level.cellSize;

        if (gridYBottom >= 0 && gridYBottom < level.height)
        {
            if (tileSolid(level, gridYBottom, gridX))
            {
                thrownEnemies[i].y = gridYBottom * level.cellSize - thrownEnemies[i].height;
                thrownEnemies[i].velocityY = -thrownEnemies[i].velocityY * physics.bounceFactor;
                thrownEnemies[i].isRolling = true;
            }
        }

        // Check collision with platform above
        if (gridYTop >= 0 && gridYTop < level.height)
        {
            if (tileSolid(level, gridYTop, gridX))
            {
                thrownEnemies[i].y = (gridYTop + 1) * level.cellSize;
                thrownEnemies[i].velocityY = -thrownEnemies[i].velocityY * physics.bounceFactor;
            }
        }

        // Check collision with enemies
        for (int e = 0; e < enemyCount; e++)
        {
            if (enemies[e].active &&
                checkCollision(thrownEnemies[i].x, thrownEnemies[i].y,
                               thrownEnemies[i].width, thrownEnemies[i].height,
                               enemies[e].x, enemies[e].y,
                               enemies[e].width, enemies[e].height))
            {
                // Check for aerial defeat bonus
                bool aerialDefeat = (thrownEnemies[i].velocityY < 0) || (player.y + player.height < enemies[e].y);
                if (aerialDefeat)
                {
                    player.aerialDefeats++;
                    addPoints(player, 100, "Aerial Defeat Bonus");
                }

                // Award points for defeating enemy
                int defeatPoints = getEnemyDefeatPoints(enemies[e].type);
                player.comboStreak++;
                addPoints(player, defeatPoints, "Enemy Defeated by Projectile");

                // Deactivate both thrown enemy and hit enemy
                enemies[e].active = false;
                thrownEnemies[i].active = false;
                break;
            }
        }

        // Update sprite position
        thrownEnemies[i].sprite.setPosition(thrownEnemies[i].x, thrownEnemies[i].y);
    }
}

// Update thrown enemy cluster
void updateThrownEnemyCluster(ThrownEnemyCluster &cluster, LevelGrid &level, Physics &physics,
                              Enemy enemies[], int enemyCount, float deltaTime, Player &player)
{
    if (!cluster.active || cluster.enemyCount <= 0)
        return;

    // Rotate cluster
    cluster.rotationAngle += cluster.rotationSpeed * deltaTime;
    if (cluster.rotationAngle > 360.0f)
        cluster.rotationAngle -= 360.0f;

    // Apply gravity
    cluster.velocityY += physics.gravity * 0.5f;

    // Calculate new position
    float newX = cluster.x + cluster.velocityX;
    float newY = cluster.y + cluster.velocityY;

    // Bounce off screen edges
    if (newX - cluster.radius < 0 || newX + cluster.radius > screen_x)
    {
        if (cluster.enemyCount >= 3)
        {
            addPoints(player, 300, "Vacuum Burst Bonus");
        }

        if (cluster.enemyCount > 1)
        {
            cluster.enemyCount--;
            cluster.radius = 20.0f + (cluster.enemyCount * 8.0f);
            newX = cluster.x;
            cluster.velocityX = -cluster.velocityX * physics.bounceFactor;
        }
        else
        {
            cluster.active = false;
            cluster.enemyCount = 0;
            return;
        }
    }

    // Bounce off top and bottom
    if (newY - cluster.radius < 0)
    {
        newY = cluster.radius;
        cluster.velocityY = -cluster.velocityY * physics.bounceFactor;
    }
    else if (newY + cluster.radius > screen_y)
    {
        newY = screen_y - cluster.radius;
        cluster.velocityY = -cluster.velocityY * physics.bounceFactor;
    }

    // Check collision with level geometry
    int centerGridX = (int)(newX / level.cellSize);
    int centerGridY = (int)(newY / level.cellSize);

    for (int y = max(0, centerGridY - 2); y <= min(level.height - 1, centerGridY + 2); y++)
    {
        for (int x = max(0, centerGridX - 2); x <= min(level.width - 1, centerGridX + 2); x++)
        {
            if (level.grid[y][x] == '#')
            {
                float tileX = x * level.cellSize + level.cellSize / 2.0f;
                float tileY = y * level.cellSize + level.cellSize / 2.0f;

                float dx = newX - tileX;
                float dy = newY - tileY;
                float distance = sqrt(dx * dx + dy * dy);

                if (distance < (cluster.radius + level.cellSize / 2.0f))
                {
                    if (abs(dx) > abs(dy)) // Horizontal collision
                    {
                        if (cluster.enemyCount > 1)
                        {
                            cluster.enemyCount--;
                            cluster.radius = 20.0f + (cluster.enemyCount * 8.0f);
                            newX = cluster.x;
                            cluster.velocityX = -cluster.velocityX * physics.bounceFactor;
                        }
                        else
                        {
                            cluster.active = false;
                            cluster.enemyCount = 0;
                            return;
                        }
                    }
                    else // Vertical collision
                    {
                        cluster.velocityY = -cluster.velocityY * physics.bounceFactor;
                        newY = cluster.y;
                    }
                }
            }
        }
    }

    // Update cluster position
    cluster.x = newX;
    cluster.y = newY;

    // Check collision with enemies
    for (int i = 0; i < enemyCount; i++)
    {
        Enemy &e = enemies[i];
        if (e.active && e.canBeCaptured && !e.isBeingSucked)
        {
            float enemyCenterX = e.x + e.width / 2.0f;
            float enemyCenterY = e.y + e.height / 2.0f;
            float enemyRadius = max(e.width, e.height) / 2.0f;

            if (checkCircleCollision(cluster.x, cluster.y, cluster.radius,
                                     enemyCenterX, enemyCenterY, enemyRadius))
            {
                // Award points for defeating enemy
                int defeatPoints = getEnemyDefeatPoints(e.type);
                player.comboStreak++;

                if (cluster.enemyCount >= 3)
                {
                    addPoints(player, 300, "Vacuum Burst Bonus");
                }
                addPoints(player, defeatPoints, "Enemy Defeated by Cluster");

                e.active = false;

                // Reduce cluster size
                if (cluster.enemyCount > 1)
                {
                    cluster.enemyCount--;
                    cluster.radius = 20.0f + (cluster.enemyCount * 8.0f);
                }
                else
                {
                    cluster.active = false;
                    cluster.enemyCount = 0;
                    break;
                }
            }
        }
    }

    // Deactivate cluster if empty
    if (cluster.enemyCount <= 0)
    {
        cluster.active = false;
    }
}

// Update power-ups
void updatePowerUps(PowerUp powerups[], int powerupCount, Player &player, Vacuum &vacuum, float deltaTime)
{
    for (int i = 0; i < powerupCount; i++)
    {
        if (!powerups[i].active)
            continue;

        // Floating animation
        powerups[i].floatTimer += deltaTime;
        powerups[i].y += sin(powerups[i].floatTimer * 3.0f) * 0.5f;

        // Check collision with player
        if (checkCollision(player.x, player.y, player.width, player.height,
                           powerups[i].x, powerups[i].y, powerups[i].width, powerups[i].height))
        {
            // Apply power-up effect based on type
            switch (powerups[i].type)
            {
            case POWERUP_SPEED:
                player.speed = player.baseSpeed * 2.0f;
                powerups[i].timer = 0;
                addPoints(player, 100, "Speed Power-up Collected");
                cout << "Speed doubled for 10 seconds!" << endl;
                break;

            case POWERUP_RANGE:
                vacuum.range = vacuum.baseRange * 1.5f;
                powerups[i].timer = 0;
                addPoints(player, 100, "Range Power-up Collected");
                cout << "Vacuum range increased for 10 seconds!" << endl;
                break;

            case POWERUP_POWER:
                vacuum.suctionForce = vacuum.baseSuctionForce * 1.5f;
                powerups[i].timer = 0;
                addPoints(player, 100, "Power Power-up Collected");
                cout << "Vacuum power increased for 10 seconds!" << endl;
                break;

            case POWERUP_LIFE:
                player.lives++;
                addPoints(player, 200, "Extra Life Collected");
                cout << "Extra life gained!" << endl;
                powerups[i].active = false;
                break;
            }

            // Reset timer for timed power-ups
            if (powerups[i].type != POWERUP_LIFE)
                powerups[i].timer = 0;
            else
                powerups[i].active = false;
        }

        // Handle power-up duration
        if (powerups[i].active && powerups[i].type != POWERUP_LIFE)
        {
            powerups[i].timer += deltaTime;
            if (powerups[i].timer >= powerups[i].duration)
            {
                // Remove power-up effect
                switch (powerups[i].type)
                {
                case POWERUP_SPEED:
                    player.speed = player.baseSpeed;
                    cout << "Speed power-up expired!" << endl;
                    break;

                case POWERUP_RANGE:
                    vacuum.range = vacuum.baseRange;
                    cout << "Range power-up expired!" << endl;
                    break;

                case POWERUP_POWER:
                    vacuum.suctionForce = vacuum.baseSuctionForce;
                    cout << "Power power-up expired!" << endl;
                    break;
                }
                powerups[i].active = false;
            }
        }
    }
}

void handleBossCollisions(Boss &boss, TentacleManager &tm,
                          ThrownEnemy thrownEnemies[], int maxThrown,
                          Player &player, Enemy enemies[], int &enemyCount)
{
    if (!boss.active) return;

    // 1) Player hits boss => instant death
    if (checkCollision(player.x, player.y, player.width, player.height,
                       boss.x, boss.y, boss.width, boss.height))
    {
        player.lives = 0;
        player.isAlive = false;
        cout << "Player touched boss! GAME OVER.\n";
    }

    // 2) Player hits any tentacle => instant death
    for (int i = 0; i < tm.count; i++)
    {
        if (!tm.tentacles[i].active) continue;

        if (checkCollision(player.x, player.y, player.width, player.height,
                           tm.tentacles[i].x, tm.tentacles[i].y,
                           tm.tentacles[i].width, tm.tentacles[i].height))
        {
            player.lives = 0;
            player.isAlive = false;
            cout << "Player impaled by tentacle! GAME OVER.\n";
            break;
        }
    }

    // 3) Thrown enemies hit boss -> damage boss
    for (int i = 0; i < maxThrown; i++)
    {
        if (!thrownEnemies[i].active) continue;

        if (checkCollision(thrownEnemies[i].x, thrownEnemies[i].y,
                           thrownEnemies[i].width, thrownEnemies[i].height,
                           boss.x, boss.y, boss.width, boss.height))
        {
            thrownEnemies[i].active = false;

            boss.health--;
            addPoints(player, 500, "Boss Hit!");

            cout << "Boss hit! HP: " << boss.health << "/" << boss.maxHealth << endl;

            if (boss.health <= 0)
            {
                boss.active = false;
                cout << "BOSS DEFEATED!\n";
                // optionally deactivate all tentacles
                for (int t = 0; t < tm.count; t++)
                    tm.tentacles[t].active = false;
                break;
            }
        }
    }
}

// Draw thrown enemy cluster on screen
void drawThrownEnemyCluster(RenderWindow &window, ThrownEnemyCluster &cluster)
{
    if (!cluster.active || cluster.enemyCount <= 0)
        return;

    // Calculate angle between enemies in cluster
    float angleStep = 360.0f / cluster.enemyCount;

    // Draw each enemy in the cluster
    for (int i = 0; i < cluster.enemyCount; i++)
    {
        if (cluster.enemyTypes[i] == -1)
            continue;

        // Calculate position in circular formation
        float angle = (cluster.rotationAngle + i * angleStep) * 3.14159f / 180.0f;
        float offsetX = cos(angle) * cluster.radius;
        float offsetY = sin(angle) * cluster.radius;

        // Create and draw sprite
        Sprite tempSprite;
        tempSprite.setTexture(cluster.throwTextures[cluster.enemyTypes[i]]);
        tempSprite.setPosition(cluster.x + offsetX - 15, cluster.y + offsetY - 15);
        tempSprite.setScale(0.5f, 0.5f);
        tempSprite.setColor(Color(255, 255, 255, 200));

        window.draw(tempSprite);
    }

    // Draw cluster outline
    CircleShape outline(cluster.radius);
    outline.setFillColor(Color::Transparent);
    outline.setOutlineColor(Color(255, 255, 255, 100));
    outline.setOutlineThickness(2.0f);
    outline.setPosition(cluster.x - cluster.radius, cluster.y - cluster.radius);
    window.draw(outline);
}

// Draw captured enemies orbiting player
void drawCapturedEnemies(RenderWindow &window, Vacuum &vacuum, Player &player)
{
    // Load throw textures (only once)
    static Texture throwTextures[5];
    static bool texturesLoaded = false;

    if (!texturesLoaded)
    {
        throwTextures[TYPE_GHOST].loadFromFile("Assets/ghostThrow.png");
        throwTextures[TYPE_SKELETON].loadFromFile("Assets/skeltonThrow.png");
        throwTextures[TYPE_INVISIBLE].loadFromFile("Assets/invisibleThrow.png");
        throwTextures[TYPE_CHELNOV].loadFromFile("Assets/chelnovThrow.png");
        throwTextures[TYPE_MINION].loadFromFile("Assets/min1.png");
        texturesLoaded = true;
    }

    int displayCount = 0;
    for (int i = 0; i < vacuum.maxCapacity; i++)
    {
        if (vacuum.capturedEnemyTypes[i] != -1)
        {
            int t = vacuum.capturedEnemyTypes[i];
            if (t < 0 || t > TYPE_MINION) continue; // safety

            Sprite throwSprite;
            throwSprite.setTexture(throwTextures[t]);

            float angle = (displayCount * 120.0f) * 3.14159f / 180.0f;
            float radius = 30.0f;
            float offsetX = cos(angle) * radius;
            float offsetY = sin(angle) * radius;

            throwSprite.setPosition(player.x + player.width / 2 + offsetX - 15,
                                    player.y + player.height / 2 + offsetY - 15);
            throwSprite.setScale(0.6f, 0.6f);
            throwSprite.setColor(Color(255, 255, 255, 180));

            window.draw(throwSprite);
            displayCount++;
        }
    }
}


// Clean up level grid memory
void cleanupLevelGrid(LevelGrid &level)
{
    for (int i = 0; i < level.height; i++)
    {
        delete[] level.grid[i];
    }
    delete[] level.grid;
}

