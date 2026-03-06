#include "MainBehavior.h"
#include <iostream>
#include <algorithm>
#include <map>

void MainBehavior::OnStart() {
    // Disable gravity
    SetGravity(0.0f);

    // Create player turret at bottom center
    playerTurret = AddEntity("Assets/player.png", playerInitX, playerInitY, 0.0f, playerScaleX, playerScaleY, false);
    SetColliderType(playerTurret, ColliderType::TRIGGER);

    // Create enemy formation
    const char* enemySprites[] = {
        "Assets/redenemy.png",
        "Assets/greenenemy.png",
        "Assets/yellowenemy.png"
    };
    int pointValues[] = {30, 20, 10};

    // Allocate enemy data in pool
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 11; col++) {
            float x = enemyStartX + col * enemySpacingX;
            float y = enemyStartY - row * enemySpacingY;

            // Allocate slot from pool
            int slotID = Alloc();
            if (slotID == -1) {
                std::cerr << "ERROR: Pool allocator full! Cannot create enemy.\n";
                continue;
            }

            // Get pointer to slot memory
            void* ptr = GetPointer(slotID);
            GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(ptr);

            // Create enemy sprite entity
            uint32_t enemyID = AddEntity(enemySprites[row], x, y, 0.0f, enemyScaleX, enemyScaleY, false);
            SetColliderType(enemyID, ColliderType::TRIGGER);

            // Initialize enemy data in pool
            obj->type = GameObjectPoolData::ENEMY;
            obj->entityID = enemyID;
            obj->active = true;
            obj->enemyData.row = row;
            obj->enemyData.col = col;
            obj->enemyData.pointValue = pointValues[row];

            // Track this slot
            allocatedSlots[allocatedSlotCount++] = slotID;
        }
    }

    // Register input event handler
    Register(RiverCore::EVENT_TYPE_INPUT,
        RiverCore::Event(RiverCore::EVENT_TYPE_INPUT,
            [this](RiverCore::EventData d) { OnInput(d); }));

    // Center camera
    SetCameraPosition(0.0f, 0.0f);
    
    std::cout << "GAME START\n";
    std::cout << "Controls:\n";
    std::cout << "  A/D - Move left/right\n";
    std::cout << "  SPACE - Shoot\n";
    std::cout << "  ESC - Pause\n";
    std::cout << "  F1 - Toggle scaling mode\n";
    std::cout << "  F2 - Toggle debug collisions\n\n";
}

void MainBehavior::OnUpdate(float deltaTime) {
    // Handle debug controls
    bool switchScaleMode = IsKeyPressed(SDL_SCANCODE_F1);
    if (switchScaleMode && !scaleModeSwitched) {
        ToggleScalingMode();
    }
    scaleModeSwitched = switchScaleMode;

    bool switchDebug = IsKeyPressed(SDL_SCANCODE_F2);
    if (switchDebug && !debugSwitched) {
        ToggleDebugCollisions();
    }
    debugSwitched = switchDebug;

    bool switchPause = IsKeyPressed(SDL_SCANCODE_ESCAPE);
    if (switchPause && !pauseSwitched) {
        gamePaused = !gamePaused;
        SetPaused(!IsPaused());
        if (gamePaused) {
            pausedOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 255, 255, 255, 100,
                    0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
        } else if (pausedOverlay != 0) {
            RemoveEntity(pausedOverlay);
            pausedOverlay = 0;
        }
    }
    pauseSwitched = switchPause;

    // Handle game over screen and restart
    if (gameState != GameState::PLAYING) {
        // Create overlay if not already created
        if (gameOverOverlay == 0) {
            if (gameState == GameState::WON) {
                // Green semi-transparent overlay
                gameOverOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 0, 255, 0, 100,
                    0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
                std::cout << "YOU WIN!\n";
                std::cout << "Current Score: " << score << "\n";
                std::cout << "Press R to continue\n\n";
            } else if (gameState == GameState::LOST) {
                // Red semi-transparent overlay
                gameOverOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 255, 0, 0, 100,
                    0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
                std::cout << "GAME OVER\n";
                std::cout << "Final Score: " << score << "\n";
                std::cout << "Press R to Restart\n\n";
            }
        }

        // Check for restart key
        if (IsKeyPressed(SDL_SCANCODE_R)) {
            ResetGame();
        }
        return;
    }

    if (!gamePaused) {
        // Handle player input
        RiverCore::EventData inputData;
        inputData.entityID = playerTurret;
        inputData.inputButtons["moveLeft"] = IsKeyPressed(SDL_SCANCODE_A);
        inputData.inputButtons["moveRight"] = IsKeyPressed(SDL_SCANCODE_D);
        inputData.inputButtons["shoot"] = IsKeyPressed(SDL_SCANCODE_SPACE);
        Queue(RiverCore::EVENT_TYPE_INPUT, inputData);

        // Update enemy formation
        UpdateEnemyFormation(deltaTime);

        // Update all bullets
        UpdateBullets(deltaTime);

        // Enemy shooting logic
        enemyShootTimer += deltaTime;
        if (enemyShootTimer >= enemyShootInterval) {
            SpawnEnemyBullet();
            enemyShootTimer = 0.0f;
        }

        // Check collisions
        CheckBulletCollisions();
        CheckPlayerCollisions();
        
        // Check win condition
        if (GetUsed() == 0) {
            gameState = GameState::WON;
        }

        // Check if enemies reached bottom
        for (int i=0; i<allocatedSlotCount; i++) {
            GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
            if (obj->type == GameObjectPoolData::ENEMY) {
                Vec2 pos = GetPosition(obj->entityID);
                if (pos.y < -400.0f) {
                    gameState = GameState::LOST;
                    return;
                }
            }
        }
    }

    // Process events
    Raise();
}

void MainBehavior::OnInput(RiverCore::EventData data) {
    Vec2 playerPos = GetPosition(playerTurret);

    bool moveLeft = data.inputButtons["moveLeft"];
    bool moveRight = data.inputButtons["moveRight"];
    bool shoot = data.inputButtons["shoot"];

    // Horizontal movement with boundary checking
    if (moveLeft) {
        playerPos.x -= playerSpeed * (1.0f / 60.0f);
        if (playerPos.x < playerBoundaryLeft) {
            playerPos.x = playerBoundaryLeft;
        }
    }
    if (moveRight) {
        playerPos.x += playerSpeed * (1.0f / 60.0f);
        if (playerPos.x > playerBoundaryRight) {
            playerPos.x = playerBoundaryRight;
        }
    }

    SetPosition(playerTurret, playerPos.x, playerPos.y);

    // Shooting with cooldown
    if (shoot) {
        float currentTime = GetCurrentTime();
        if (currentTime - lastShotTime >= shootCooldown) {
            // Allocate slot for player bullet
            int slotID = Alloc();
            if (slotID != -1) {
                // Get pointer and initialize
                GameObjectPoolData* bullet = static_cast<GameObjectPoolData*>(GetPointer(slotID));
                bullet->type = GameObjectPoolData::BULLET;
                bullet->entityID = AddSpritelessEntity(playerBulletWidth, playerBulletHeight, 255, 255, 255, 255,
                    playerPos.x, playerPos.y + 30.0f, 0.0f, 1.0f, 1.0f, false);
                SetColliderType(bullet->entityID, ColliderType::TRIGGER);
                bullet->active = true;
                bullet->bulletData.isPlayerBullet = true;

                // Track slot
                allocatedSlots[allocatedSlotCount++] = slotID;
            }
            lastShotTime = currentTime;
        }
    }
}

void MainBehavior::UpdateEnemyFormation(float deltaTime) {
    // Count active enemies
    int enemyCount = 0;
    for (int i = 0; i < allocatedSlotCount; i++) {
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
        if (obj->active && obj->type == GameObjectPoolData::ENEMY) {
            enemyCount++;
        }
    }

    if (enemyCount == 0) return;

    // Speed increases as enemies die
    float speedMultiplier = 1.0f + (1.0f - enemyCount / 33.0f);
    float currentSpeed = formationSpeed * speedMultiplier;

    // Find rightmost and leftmost enemies
    float rightmost = -9999.0f;
    float leftmost = 9999.0f;

    for (int i = 0; i < allocatedSlotCount; i++) {
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
        if (!obj->active || obj->type != GameObjectPoolData::ENEMY) continue;

        Vec2 pos = GetPosition(obj->entityID);
        if (pos.x > rightmost) rightmost = pos.x;
        if (pos.x < leftmost) leftmost = pos.x;
    }

    // Check if formation hit boundary
    bool shouldMoveDown = false;

    if (formationMovingRight && rightmost >= formationBoundaryRight) {
        formationMovingRight = false;
        shouldMoveDown = true;
    } else if (!formationMovingRight && leftmost <= formationBoundaryLeft) {
        formationMovingRight = true;
        shouldMoveDown = true;
    }

    // Move all enemies
    float dx = formationMovingRight ? currentSpeed * deltaTime : -currentSpeed * deltaTime;
    float dy = shouldMoveDown ? -40.0f : 0.0f;

    for (int i = 0; i < allocatedSlotCount; i++) {
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
        if (!obj->active || obj->type != GameObjectPoolData::ENEMY) continue;

        Vec2 pos = GetPosition(obj->entityID);
        SetPosition(obj->entityID, pos.x + dx, pos.y + dy);
    }
}

void MainBehavior::UpdateBullets(float deltaTime) {
    // Iterate backwards to safely destroy bullets
    for (int i = allocatedSlotCount - 1; i >= 0; i--) {
        int slotID = allocatedSlots[i];
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(slotID));

        if (!obj->active || obj->type != GameObjectPoolData::BULLET) continue;

        Vec2 pos = GetPosition(obj->entityID);

        // Update position based on bullet type
        if (obj->bulletData.isPlayerBullet) {
            pos.y += playerBulletSpeed * deltaTime;
            if (pos.y > 500.0f) {
                DestroyPoolObject(slotID);
                continue;
            }
        } else {
            pos.y -= enemyBulletSpeed * deltaTime;
            if (pos.y < -500.0f) {
                DestroyPoolObject(slotID);
                continue;
            }
        }

        SetPosition(obj->entityID, pos.x, pos.y);
    }
}

void MainBehavior::SpawnEnemyBullet() {
    // Find bottom-most enemy in each column
    std::map<int, int> bottomEnemySlots;

    for (int i = 0; i < allocatedSlotCount; i++) {
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
        if (!obj->active || obj->type != GameObjectPoolData::ENEMY) continue;

        int col = obj->enemyData.col;
        if (bottomEnemySlots.find(col) == bottomEnemySlots.end()) {
            bottomEnemySlots[col] = allocatedSlots[i];
        } else {
            Vec2 pos1 = GetPosition(obj->entityID);
            GameObjectPoolData* existing = static_cast<GameObjectPoolData*>(GetPointer(bottomEnemySlots[col]));
            Vec2 pos2 = GetPosition(existing->entityID);
            if (pos1.y < pos2.y) {
                bottomEnemySlots[col] = allocatedSlots[i];
            }
        }
    }

    // Randomly select one bottom enemy to shoot
    if (!bottomEnemySlots.empty()) {
        int randomIndex = rand() % bottomEnemySlots.size();
        auto it = bottomEnemySlots.begin();
        std::advance(it, randomIndex);

        GameObjectPoolData* shootingEnemy = static_cast<GameObjectPoolData*>(GetPointer(it->second));
        Vec2 enemyPos = GetPosition(shootingEnemy->entityID);

        // Allocate slot for enemy bullet
        int slotID = Alloc();
        if (slotID != -1) {
            GameObjectPoolData* bullet = static_cast<GameObjectPoolData*>(GetPointer(slotID));
            bullet->type = GameObjectPoolData::BULLET;
            bullet->entityID = AddSpritelessEntity(enemyBulletWidth, enemyBulletHeight, 255, 0, 0, 255,
                enemyPos.x, enemyPos.y - 30.0f, 0.0f, 1.0f, 1.0f, false);
            SetColliderType(bullet->entityID, ColliderType::TRIGGER);
            bullet->active = true;
            bullet->bulletData.isPlayerBullet = false;

            allocatedSlots[allocatedSlotCount++] = slotID;
        }
    }
}

void MainBehavior::CheckBulletCollisions() {
    // Check player bullets hitting enemies
    for (int i = allocatedSlotCount - 1; i >= 0; i--) {
        int bulletSlotID = allocatedSlots[i];
        GameObjectPoolData* bullet = static_cast<GameObjectPoolData*>(GetPointer(bulletSlotID));
        if (!bullet->active || bullet->type != GameObjectPoolData::BULLET || !bullet->bulletData.isPlayerBullet) continue;

        auto collisions = GetEntityCollisions(bullet->entityID);

        for (const auto& [otherID, side] : collisions) {
            // Check if hit an enemy
            for (int j = allocatedSlotCount - 1; j >= 0; j--) {
                int enemySlotID = allocatedSlots[j];
                GameObjectPoolData* enemy = static_cast<GameObjectPoolData*>(GetPointer(enemySlotID));
                if (!enemy->active || enemy->type != GameObjectPoolData::ENEMY) continue;

                if (enemy->entityID == otherID) {
                    score += enemy->enemyData.pointValue;
                    std::cout << "Hit! +" << enemy->enemyData.pointValue
                              << " points (Score: " << score << ")\n";

                    DestroyPoolObject(bulletSlotID);
                    DestroyPoolObject(enemySlotID);
                    goto next_player_bullet;
                }
            }
        }
        next_player_bullet:;
    }
}

void MainBehavior::CheckPlayerCollisions() {
    auto collisions = GetEntityCollisions(playerTurret);

    for (const auto& [otherID, side] : collisions) {
        // Check all pool objects for collision
        for (int i = 0; i < allocatedSlotCount; i++) {
            GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(allocatedSlots[i]));
            if (!obj->active) continue;

            if (obj->entityID == otherID) {
                // Hit by enemy bullet or enemy ship
                if ((obj->type == GameObjectPoolData::BULLET && !obj->bulletData.isPlayerBullet) ||
                    obj->type == GameObjectPoolData::ENEMY) {
                    gameState = GameState::LOST;
                    return;
                }
            }
        }
    }
}

void MainBehavior::ResetGame() {
    // Remove game over overlay
    if (gameOverOverlay != 0) {
        RemoveEntity(gameOverOverlay);
        gameOverOverlay = 0;
    }

    // Free all pool objects
    for (int i = 0; i < allocatedSlotCount; i++) {
        int slotID = allocatedSlots[i];
        GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(slotID));

        RemoveEntity(obj->entityID);
        FreeSlot(slotID);
    }
    allocatedSlotCount = 0;

    // Reset player position
    SetPosition(playerTurret, playerInitX, playerInitY);

    // Reset game state
    if (gameState == GameState::LOST){
        score = 0;
    }
    gameState = GameState::PLAYING;
    lastShotTime = 0.0f;
    enemyShootTimer = 0.0f;

    // Recreate enemy formation
    const char* enemySprites[] = {
        "Assets/redenemy.png",
        "Assets/greenenemy.png",
        "Assets/yellowenemy.png"
    };
    int pointValues[] = {30, 20, 10};

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 11; col++) {
            float x = enemyStartX + col * enemySpacingX;
            float y = enemyStartY - row * enemySpacingY;

            // Allocate slot from pool
            int slotID = Alloc();
            if (slotID == -1) {
                std::cerr << "ERROR: Pool allocator full during reset!\n";
                continue;
            }

            // Get pointer to slot memory
            void* ptr = GetPointer(slotID);
            GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(ptr);

            // Create enemy sprite entity
            uint32_t enemyID = AddEntity(enemySprites[row], x, y, 0.0f, enemyScaleX, enemyScaleY, false);
            SetColliderType(enemyID, ColliderType::TRIGGER);

            // Initialize enemy data in pool
            obj->type = GameObjectPoolData::ENEMY;
            obj->entityID = enemyID;
            obj->active = true;
            obj->enemyData.row = row;
            obj->enemyData.col = col;
            obj->enemyData.pointValue = pointValues[row];

            // Track this slot
            allocatedSlots[allocatedSlotCount++] = slotID;
        }
    }

    std::cout << "GAME RESET\n\n";
}

void MainBehavior::DestroyPoolObject(int slotID) {
    // Get object data
    GameObjectPoolData* obj = static_cast<GameObjectPoolData*>(GetPointer(slotID));
    if (!obj) return;

    // Remove entity sprite
    RemoveEntity(obj->entityID);

    // Mark inactive
    obj->active = false;

    // Free pool slot
    FreeSlot(slotID);

    // Remove from tracking array
    for (int i = 0; i < allocatedSlotCount; i++) {
        if (allocatedSlots[i] == slotID) {
            allocatedSlots[i] = allocatedSlots[allocatedSlotCount - 1];
            allocatedSlotCount--;
            break;
        }
    }
}
