#ifndef MAIN_BEHAVIOR_H
#define MAIN_BEHAVIOR_H

#include "GameInterface.h"

using Vec2 = RiverCore::Vec2;
using ColliderType = RiverCore::ColliderType;

enum class GameState {
    PLAYING,
    WON,
    LOST
};

// Pool allocator data structure for all game objects
struct GameObjectPoolData {
    enum Type { ENEMY, BULLET } type;
    uint32_t entityID;
    bool active;

    // Union for type-specific data
    union {
        struct {
            int row;
            int col;
            int pointValue;
        } enemyData;

        struct {
            bool isPlayerBullet;
        } bulletData;
    };
};

class MainBehavior : public RiverCore::GameInterface {
public:
    // Called once when the game starts
    void OnStart() override;

    // Called every frame to update game state
    void OnUpdate(float deltaTime) override;

private:
    // Player
    uint32_t playerTurret = 0;
    float playerSpeed = 10.0f;
    float playerBoundaryLeft = -900.0f;
    float playerBoundaryRight = 900.0f;
    float lastShotTime = 0.0f;
    float shootCooldown = 0.3f;

    // Enemy formation
    float formationSpeed = 100.0f;
    bool formationMovingRight = true;
    float formationBoundaryLeft = -900.0f;
    float formationBoundaryRight = 900.0f;

    // Pool allocator tracking
    static const int MAX_GAME_OBJECTS = 200;  // Generous pool size
    int allocatedSlots[MAX_GAME_OBJECTS];     // Slot IDs we've allocated
    int allocatedSlotCount = 0;
    float playerBulletSpeed = 500.0f;
    float enemyBulletSpeed = 300.0f;
    float enemyShootTimer = 0.0f;
    float enemyShootInterval = 2.0f;
    float playerBulletWidth = 8.0f;
    float playerBulletHeight = 20.0f;
    float enemyBulletWidth = 8.0f;
    float enemyBulletHeight = 20.0f;

    // Game state
    GameState gameState = GameState::PLAYING;
    int score = 0;
    uint32_t gameOverOverlay = 0;
    uint32_t pausedOverlay = 0;

    // Debug controls
    bool scaleModeSwitched = false;
    bool debugSwitched = false;
    bool pauseSwitched = false;
    bool gamePaused = false;

    // Initialization values
    float playerInitX = 0.0f;
    float playerInitY = -500.0f;
    float playerScaleX = 1.5f;
    float playerScaleY = 1.5f;
    float enemyStartX = -300.0f;
    float enemyStartY = 500.0f;
    float enemySpacingX = 100.0f;
    float enemySpacingY = 90.0f;
    float enemyScaleX = 2.0f;
    float enemyScaleY = 2.0f;

    // Helper functions
    void UpdateEnemyFormation(float deltaTime);
    void UpdateBullets(float deltaTime);
    void SpawnEnemyBullet();
    void CheckBulletCollisions();
    void CheckPlayerCollisions();
    void ResetGame();
    void DestroyPoolObject(int slotID);

    // Event handlers
    void OnCollision(RiverCore::EventData data);
    void OnInput(RiverCore::EventData data);
};

#endif
