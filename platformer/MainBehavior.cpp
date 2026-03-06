#include "MainBehavior.h"
#include <iostream>
#include <cmath>

void MainBehavior::OnStart() {
    // Server mode: Initialize the world and spawn entities
    if (IsServer()) {
        // Create ground platforms
        ground1 = AddEntity("Assets/mossystones.png", 0.0f, -100.0f, 0.0f, 4.0f, 2.0f, false);
        ground2 = AddEntity("Assets/brick.png", -500.0f, 0.0f, 0.0f, 3.0f, 2.0f, false);
        ground3 = AddEntity("Assets/lanternbridge.png", 500.0f, 0.0f, 0.0f, 2.0f, 2.0f, false);
        ground4 = AddEntity("Assets/mossystones.png", 1000.0f, -100.0f, 0.0f, 3.0f, 2.0f, false);
        ground5 = AddEntity("Assets/brick.png", 2000.0f, 0.0f, 0.0f, 2.0f, 2.0f, false);
        ground6 = AddEntity("Assets/lanternbridge.png", 1500.0f, 0.0f, 0.0f, 4.0f, 2.0f, false);
        groundEntities = {ground1, ground2, ground3, ground4, ground5, ground6};

        // Create animated enemies with trigger colliders
        enemy1 = AddAnimatedEntity("Assets/skullduggery.png", 6, 24.0f, 1500.0f, 100.0f, 0.0f, 2.0f, 2.0f, false);
        SetColliderType(enemy1, ColliderType::TRIGGER);
        enemy2 = AddAnimatedEntity("Assets/bigfella.png", 3, 5.0f, -350.0f, 100.0f, 0.0f, 1.0f, 1.0f, false);
        SetColliderType(enemy2, ColliderType::TRIGGER);
        enemyEntities = {enemy1, enemy2};

        // Initialize enemy1 circular path based on spawn position
        Vec2 enemy1Pos = GetPosition(enemy1);
        enemy1PathCenterX = enemy1Pos.x;
        enemy1PathCenterY = enemy1Pos.y + enemy1PathRadius;

        // Initialize enemy2 horizontal patrol bounds
        Vec2 enemy2Pos = GetPosition(enemy2);
        enemy2RightBound = enemy2Pos.x;

        // Create death zone at bottom of world
        deathZone = AddEntity("Assets/transparent.png", 0.0f, -500.0f, 0.0f, 200.0f, 1.0f, false);
        SetColliderType(deathZone, ColliderType::TRIGGER);

        // Create invisible camera trigger for camera transitions
        cameraTrigger = AddEntity("Assets/transparent.png", 1000.0f, 100.0f, 0.0f, 2.0f, 10.0f, false);
        SetColliderType(cameraTrigger, ColliderType::TRIGGER);

        // Listen-server: Create local player entity for the host (client ID 0)
        if (!IsHeadlessServer()) {
            playerId = AddAnimatedEntity("Assets/battie.png", 8, 24.0f, spawn1.x, spawn1.y, 0.0f, 2.0f, 2.0f, true);
            clientPlayerEntities[0] = playerId;
            RegisterPlayerEntity(0, playerId);
            SnapCameraToPosition(cameraTarget);
            std::cout << "Listen-server: Created local player (host is client ID 0)\n";
        }

        std::cout << "Server: Initialized world\n";
    } else if (IsClient()) {
        // Client mode: Wait for server to replicate entities
        std::cout << "Client: Waiting for world state from server...\n";
    } else {
        // Standalone mode: Create all entities locally
        playerId = AddAnimatedEntity("Assets/battie.png", 8, 24.0f, spawn1.x, spawn1.y, 0.0f, 2.0f, 2.0f, true);

        ground1 = AddEntity("Assets/mossystones.png", 0.0f, -100.0f, 0.0f, 4.0f, 2.0f, false);
        ground2 = AddEntity("Assets/brick.png", -500.0f, 0.0f, 0.0f, 3.0f, 2.0f, false);
        ground3 = AddEntity("Assets/lanternbridge.png", 500.0f, 0.0f, 0.0f, 2.0f, 2.0f, false);
        ground4 = AddEntity("Assets/mossystones.png", 1000.0f, -100.0f, 0.0f, 3.0f, 2.0f, false);
        ground5 = AddEntity("Assets/brick.png", 2000.0f, 0.0f, 0.0f, 2.0f, 2.0f, false);
        ground6 = AddEntity("Assets/lanternbridge.png", 1500.0f, 0.0f, 0.0f, 4.0f, 2.0f, false);
        groundEntities = {ground1, ground2, ground3, ground4, ground5, ground6};

        enemy1 = AddAnimatedEntity("Assets/skullduggery.png", 6, 24.0f, 1500.0f, 100.0f, 0.0f, 2.0f, 2.0f, false);
        SetColliderType(enemy1, ColliderType::TRIGGER);
        enemy2 = AddAnimatedEntity("Assets/bigfella.png", 3, 5.0f, -350.0f, 100.0f, 0.0f, 1.0f, 1.0f, false);
        SetColliderType(enemy2, ColliderType::TRIGGER);
        enemyEntities = {enemy1, enemy2};

        Vec2 enemy1Pos = GetPosition(enemy1);
        enemy1PathCenterX = enemy1Pos.x;
        enemy1PathCenterY = enemy1Pos.y + enemy1PathRadius;

        Vec2 enemy2Pos = GetPosition(enemy2);
        enemy2RightBound = enemy2Pos.x;

        deathZone = AddEntity("Assets/transparent.png", 0.0f, -500.0f, 0.0f, 200.0f, 1.0f, false);
        SetColliderType(deathZone, ColliderType::TRIGGER);

        cameraTrigger = AddEntity("Assets/transparent.png", 1000.0f, 100.0f, 0.0f, 2.0f, 10.0f, false);
        SetColliderType(cameraTrigger, ColliderType::TRIGGER);

        SnapCameraToPosition(cameraTarget);

        std::cout << "Standalone: Game initialized\n";
    }

    previousInputState.clear();

    // Register event handlers using lambda callbacks
    Register(RiverCore::EVENT_TYPE_COLLISION, RiverCore::Event(RiverCore::EVENT_TYPE_COLLISION, [this](RiverCore::EventData d) { OnCollision(d); }));
    Register(RiverCore::EVENT_TYPE_DEATH, RiverCore::Event(RiverCore::EVENT_TYPE_DEATH, [this](RiverCore::EventData d) { OnDeath(d); }));
    Register(RiverCore::EVENT_TYPE_SPAWN, RiverCore::Event(RiverCore::EVENT_TYPE_SPAWN, [this](RiverCore::EventData d) { OnSpawn(d); }));
    Register(RiverCore::EVENT_TYPE_INPUT, RiverCore::Event(RiverCore::EVENT_TYPE_INPUT, [this](RiverCore::EventData d) { OnInput(d); }));
    Register(RiverCore::EVENT_TYPE_START_RECORDING, RiverCore::Event(RiverCore::EVENT_TYPE_START_RECORDING, [this](RiverCore::EventData d) { OnStartRecording(d); }));
    Register(RiverCore::EVENT_TYPE_STOP_RECORDING, RiverCore::Event(RiverCore::EVENT_TYPE_STOP_RECORDING, [this](RiverCore::EventData d) { OnStopRecording(d); }));
    Register(RiverCore::EVENT_TYPE_START_PLAYBACK, RiverCore::Event(RiverCore::EVENT_TYPE_START_PLAYBACK, [this](RiverCore::EventData d) { OnStartPlayback(d); }));
    Register(RiverCore::EVENT_TYPE_STOP_PLAYBACK, RiverCore::Event(RiverCore::EVENT_TYPE_STOP_PLAYBACK, [this](RiverCore::EventData d) { OnStopPlayback(d); }));
    Register(RiverCore::EVENT_TYPE_CLEAR_REPLAY, RiverCore::Event(RiverCore::EVENT_TYPE_CLEAR_REPLAY, [this](RiverCore::EventData d) { OnClearReplay(d); }));

    // Register input chords for dash ability (double-tap detection)
    // NOTE: Dash is only available in standalone mode, not in networked mode
    // Parameters: name, type, keys, maxTimeBetweenPresses, simultaneousWindow
    RegisterInputChord("dashLeft", RiverCore::ChordType::SEQUENCE,
                       {SDL_SCANCODE_A, SDL_SCANCODE_A},
                       0.25f, 0.05f);

    RegisterInputChord("dashRight", RiverCore::ChordType::SEQUENCE,
                       {SDL_SCANCODE_D, SDL_SCANCODE_D},
                       0.25f, 0.05f);
}

void MainBehavior::OnUpdate(float deltaTime) {
    // Route to appropriate update function based on network mode
    if (IsServer()) {
        ServerUpdate(deltaTime);
    } else if (IsClient()) {
        ClientUpdate(deltaTime);
    } else {
        StandaloneUpdate(deltaTime);
    }
}

void MainBehavior::OnClientConnected(uint32_t clientID) {
    Vec2 spawnPoint = GetSpawnPointForClient(clientID);

    // Queue spawn event for the new player
    RiverCore::EventData spawnData;
    spawnData.entityID = clientID;  // Store clientID in entityID field for spawn events
    spawnData.position = spawnPoint;
    Queue(RiverCore::EVENT_TYPE_SPAWN, spawnData);

    // Process the spawn event immediately
    Raise();

    std::cout << "Server: Client " << clientID << " connected, queued spawn event\n";
}

void MainBehavior::OnClientDisconnected(uint32_t clientID) {
    auto it = clientPlayerEntities.find(clientID);
    if (it != clientPlayerEntities.end()) {
        uint32_t playerEntityID = it->second;

        // Notify all clients that this player entity is being removed
        BroadcastEntityDespawn(playerEntityID);

        // Clean up server-side state
        entityDashStates.erase(playerEntityID);
        RemoveEntity(playerEntityID);
        clientPlayerEntities.erase(it);

        std::cout << "Server: Client " << clientID << " disconnected, removed player\n";
    }
}

void MainBehavior::ServerUpdate(float deltaTime) {
    UpdateEnemy(deltaTime);

    // Handle local player for listen-server (host is client ID 0)
    // Dash disabled in networked mode
    if (!IsHeadlessServer() && playerId != 0) {
        // Build input data for host player
        RiverCore::EventData inputData;
        inputData.entityID = playerId;
        inputData.inputButtons["moveLeft"] = IsKeyPressed(SDL_SCANCODE_A);
        inputData.inputButtons["moveRight"] = IsKeyPressed(SDL_SCANCODE_D);
        inputData.inputButtons["jump"] = IsKeyPressed(SDL_SCANCODE_W);

        Queue(RiverCore::EVENT_TYPE_INPUT, inputData);

        // Queue collision events for host player
        auto playerCollisions = GetEntityCollisions(playerId);
        for (const auto& collision : playerCollisions) {
            RiverCore::EventData collisionData;
            collisionData.entityID = playerId;
            collisionData.secondaryEntityID = collision.first;
            collisionData.collisionSide = collision.second;
            Queue(RiverCore::EVENT_TYPE_COLLISION, collisionData);
        }
    }

    // Process input for networked clients
    float currentTime = GetCurrentTime();
    for (uint32_t clientID : GetConnectedClients()) {
        if (clientID == 0) continue;  // Skip host (already handled above)

        uint32_t playerEntityID = GetPlayerEntityForClient(clientID);

        if (playerEntityID == 0) {
            continue;  // Player not yet spawned for this client
        }

        // Check if dash lockout expired for this player
        if (entityDashStates.count(playerEntityID) > 0) {
            DashInfo& dashInfo = entityDashStates[playerEntityID];
            if (dashInfo.ShouldEndDash(currentTime)) {
                dashInfo.state = DashState::IDLE;
            }
        }

        // Get input from network and queue input event
        InputState input = GetInputForClient(clientID);
        RiverCore::EventData inputData;
        inputData.entityID = playerEntityID;
        inputData.inputButtons = input.buttons;
        Queue(RiverCore::EVENT_TYPE_INPUT, inputData);

        // Queue collision events for this player
        auto playerCollisions = GetEntityCollisions(playerEntityID);
        for (const auto& collision : playerCollisions) {
            RiverCore::EventData collisionData;
            collisionData.entityID = playerEntityID;
            collisionData.secondaryEntityID = collision.first;
            collisionData.collisionSide = collision.second;
            Queue(RiverCore::EVENT_TYPE_COLLISION, collisionData);
        }
    }

    // Update camera for host player (listen-server only)
    if (!IsHeadlessServer() && playerId != 0) {
        Vec2 currentCameraPos = GetCameraPosition();
        float newCameraX = currentCameraPos.x + (cameraTarget.x - currentCameraPos.x) * cameraSmoothing * deltaTime;
        SetCameraPosition(newCameraX, 0.0f);
    }

    // Process all queued events this frame
    Raise();
}

void MainBehavior::ClientUpdate(float deltaTime) {
    // Collect local input to send to server (dash disabled in networked mode)
    std::unordered_map<std::string, bool> buttons;
    buttons["moveLeft"] = IsKeyPressed(SDL_SCANCODE_A);
    buttons["moveRight"] = IsKeyPressed(SDL_SCANCODE_D);
    buttons["jump"] = IsKeyPressed(SDL_SCANCODE_W);

    // Send input to server
    SendInputToServer(buttons);

    // Handle client-side only debug features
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
    }
    pauseSwitched = switchPause;

    bool speedUp = IsKeyPressed(SDL_SCANCODE_UP);
    if (speedUp && !speedUpSwitched) {
        IncreaseTimeScale();
    }
    speedUpSwitched = speedUp;

    bool speedDown = IsKeyPressed(SDL_SCANCODE_DOWN);
    if (speedDown && !speedDownSwitched) {
        DecreaseTimeScale();
    }
    speedDownSwitched = speedDown;

    // Get our local player entity (received from server)
    uint32_t playerEntity = GetLocalPlayerEntity();

    // One-time camera setup when we first receive our player entity
    if (playerEntity != 0 && playerId == 0) {
        playerId = playerEntity;
        SnapCameraToPosition(cameraTarget);
    }

    // Update camera to follow our player
    if (playerId != 0) {
        Vec2 playerPos = GetPosition(playerId);

        // Update camera target based on player position
        if (playerPos.x > 1000.0f) {
            cameraTarget = {2000.0f, 0.0f};
        } else {
            cameraTarget = {0.0f, 0.0f};
        }

        // Smooth camera movement
        Vec2 currentCameraPos = GetCameraPosition();
        float newCameraX = currentCameraPos.x + (cameraTarget.x - currentCameraPos.x) * cameraSmoothing * deltaTime;
        SetCameraPosition(newCameraX, 0.0f);
    }
}

void MainBehavior::StandaloneUpdate(float deltaTime) {
    // Handle debug toggle keys (F1, F2, ESC, etc.)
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
    }
    pauseSwitched = switchPause;

    bool speedUp = IsKeyPressed(SDL_SCANCODE_UP);
    if (speedUp && !speedUpSwitched) {
        IncreaseTimeScale();
    }
    speedUpSwitched = speedUp;

    bool speedDown = IsKeyPressed(SDL_SCANCODE_DOWN);
    if (speedDown && !speedDownSwitched) {
        DecreaseTimeScale();
    }
    speedDownSwitched = speedDown;

    // Replay system controls (F5-F9)
    bool startRecording = IsKeyPressed(SDL_SCANCODE_F5);
    if (startRecording && !startRecordingSwitched) {
        RiverCore::EventData recordData;
        Queue(RiverCore::EVENT_TYPE_START_RECORDING, recordData);
    }
    startRecordingSwitched = startRecording;

    bool stopRecording = IsKeyPressed(SDL_SCANCODE_F6);
    if (stopRecording && !stopRecordingSwitched) {
        Queue(RiverCore::EVENT_TYPE_STOP_RECORDING);
    }
    stopRecordingSwitched = stopRecording;

    bool startPlayback = IsKeyPressed(SDL_SCANCODE_F7);
    if (startPlayback && !startPlaybackSwitched) {
        Queue(RiverCore::EVENT_TYPE_START_PLAYBACK);
    }
    startPlaybackSwitched = startPlayback;

    bool stopPlayback = IsKeyPressed(SDL_SCANCODE_F8);
    if (stopPlayback && !stopPlaybackSwitched) {
        Queue(RiverCore::EVENT_TYPE_STOP_PLAYBACK);
    }
    stopPlaybackSwitched = stopPlayback;

    bool clearReplay = IsKeyPressed(SDL_SCANCODE_F9);
    if (clearReplay && !clearReplaySwitched) {
        Queue(RiverCore::EVENT_TYPE_CLEAR_REPLAY);
    }
    clearReplaySwitched = clearReplay;

    if (!gamePaused) {
        // Only collect input if not playing a replay
        if (!IsReplayPlaying()) {
            // Collect currently pressed keys for chord detection
            std::set<SDL_Scancode> pressedKeys;
            if (IsKeyPressed(SDL_SCANCODE_A)) pressedKeys.insert(SDL_SCANCODE_A);
            if (IsKeyPressed(SDL_SCANCODE_S)) pressedKeys.insert(SDL_SCANCODE_S);
            if (IsKeyPressed(SDL_SCANCODE_D)) pressedKeys.insert(SDL_SCANCODE_D);
            if (IsKeyPressed(SDL_SCANCODE_W)) pressedKeys.insert(SDL_SCANCODE_W);

            // Update chord detector with current frame's input
            UpdateInputChords(pressedKeys, GetCurrentTime());

            // Build current input state
            std::unordered_map<std::string, bool> currentInput;
            currentInput["moveLeft"] = IsKeyPressed(SDL_SCANCODE_A);
            currentInput["moveRight"] = IsKeyPressed(SDL_SCANCODE_D);
            currentInput["jump"] = IsKeyPressed(SDL_SCANCODE_W);
            currentInput["crouch"] = IsKeyPressed(SDL_SCANCODE_S);

            // Add detected dash chords to input state
            if (IsChordDetected("dashLeft")) currentInput["dashLeft"] = true;
            if (IsChordDetected("dashRight")) currentInput["dashRight"] = true;

            // Check if dash lockout period just ended
            float currentTime = GetCurrentTime();
            bool dashJustEnded = false;

            if (entityDashStates.count(playerId) > 0) {
                DashInfo& dashInfo = entityDashStates[playerId];

                if (dashInfo.ShouldEndDash(currentTime)) {
                    dashInfo.state = DashState::IDLE;
                    dashJustEnded = true;
                }
            }

            // Queue input event if input changed or dash ended (forces velocity reset)
            if (currentInput != previousInputState || dashJustEnded) {
                RiverCore::EventData inputData;
                inputData.entityID = playerId;
                inputData.inputButtons = currentInput;
                Queue(RiverCore::EVENT_TYPE_INPUT, inputData);

                previousInputState = currentInput;
            }
        }

        UpdateEnemy(deltaTime);

        // Queue collision events for player
        auto playerCollisions = GetEntityCollisions(playerId);
        for (const auto& collision : playerCollisions) {
            RiverCore::EventData collisionData;
            collisionData.entityID = playerId;
            collisionData.secondaryEntityID = collision.first;
            collisionData.collisionSide = collision.second;
            Queue(RiverCore::EVENT_TYPE_COLLISION, collisionData);
        }

        // Smooth camera movement
        Vec2 currentCameraPos = GetCameraPosition();
        float newCameraX = currentCameraPos.x + (cameraTarget.x - currentCameraPos.x) * cameraSmoothing * deltaTime;
        SetCameraPosition(newCameraX, 0.0f);
    }

    // Process all queued events this frame
    Raise();
}

bool MainBehavior::CheckOnGround(uint32_t playerEntityID) {
    auto collisions = GetEntityCollisions(playerEntityID);
    for (const auto& collision : collisions) {
        // Check if colliding with ground from bottom (side 2)
        if (std::find(groundEntities.begin(), groundEntities.end(), collision.first) != groundEntities.end()
            && collision.second == 2) {
            // Stop downward velocity when landing
            Vec2 vel = GetVelocity(playerEntityID);
            if (vel.y < 0) {
                SetVelocity(playerEntityID, vel.x, 0.0f);
            }
            return true;
        }
    }
    return false;
}

void MainBehavior::UpdateEnemy(float deltaTime) {
    // Enemy1: Move in a circular path
    enemy1PathProgress += enemy1Speed * deltaTime;
    float newEnemy1X = enemy1PathCenterX + enemy1PathRadius * std::cos(enemy1PathProgress * 0.01f);
    float newEnemy1Y = enemy1PathCenterY + enemy1PathRadius * std::sin(enemy1PathProgress * 0.01f);
    UpdateEntityPosition(enemy1, newEnemy1X, newEnemy1Y);

    // Enemy2: Move horizontally back and forth
    Vec2 enemy2Pos = GetPosition(enemy2);
    float newEnemy2X = enemy2Pos.x;

    if (enemy2MovingLeft) {
        newEnemy2X -= enemy2Speed * deltaTime;
        if (newEnemy2X <= enemy2LeftBound) {
            newEnemy2X = enemy2LeftBound;
            enemy2MovingLeft = false;
        }
    } else {
        newEnemy2X += enemy2Speed * deltaTime;
        if (newEnemy2X >= enemy2RightBound) {
            newEnemy2X = enemy2RightBound;
            enemy2MovingLeft = true;
        }
    }

    UpdateEntityPosition(enemy2, newEnemy2X, enemy2Pos.y);
}

Vec2 MainBehavior::GetSpawnPointForClient(uint32_t clientID) {
    // Distribute clients across three spawn points
    switch (clientID % 3) {
        case 0: return spawn1;
        case 1: return spawn2;
        case 2: return spawn3;
        default: return spawn1;
    }
}

void MainBehavior::OnCollision(RiverCore::EventData data) {
    uint32_t entityID = data.entityID;
    uint32_t collidedWith = data.secondaryEntityID;

    // Check if player hit an enemy or death zone
    if (std::find(enemyEntities.begin(), enemyEntities.end(), collidedWith) != enemyEntities.end()
        || collidedWith == deathZone) {
        RiverCore::EventData deathData;
        deathData.entityID = entityID;
        Queue(RiverCore::EVENT_TYPE_DEATH, deathData);
    }

    // Check if player crossed camera trigger zone
    if (collidedWith == cameraTrigger) {
        Vec2 playerPos = GetPosition(entityID);
        if (playerPos.x > 1000.0f) {
            cameraTarget = {2000.0f, 0.0f};
        } else {
            cameraTarget = {0.0f, 0.0f};
        }
    }
}

void MainBehavior::OnDeath(RiverCore::EventData data) {
    uint32_t entityID = data.entityID;

    // Determine respawn point based on network mode
    Vec2 respawnPoint;
    if (IsServer()) {
        // Find which client owns this entity
        uint32_t ownerClientID = 0;
        for (const auto& pair : clientPlayerEntities) {
            if (pair.second == entityID) {
                ownerClientID = pair.first;
                break;
            }
        }
        respawnPoint = GetSpawnPointForClient(ownerClientID);
    } else {
        // Standalone mode: always use spawn1
        respawnPoint = spawn1;
    }

    // Reset dash state and velocity to prevent momentum carrying over
    if (entityDashStates.count(entityID) > 0) {
        entityDashStates[entityID].state = DashState::IDLE;
    }

    SetVelocity(entityID, 0.0f, 0.0f);
    SetPosition(entityID, respawnPoint.x, respawnPoint.y);
    cameraTarget = {0.0f, 0.0f};
}

void MainBehavior::OnSpawn(RiverCore::EventData data) {
    // For spawn events, entityID field contains the clientID
    uint32_t clientID = data.entityID;
    Vec2 spawnPosition = data.position;

    // Create the player entity
    uint32_t playerEntityID = AddAnimatedEntity("Assets/battie.png", 8, 24.0f,
                                                 spawnPosition.x, spawnPosition.y,
                                                 0.0f, 2.0f, 2.0f, true);

    // Register the entity with the client
    clientPlayerEntities[clientID] = playerEntityID;
    RegisterPlayerEntity(clientID, playerEntityID);

    // Broadcast to all clients that this entity exists
    BroadcastEntitySpawn(playerEntityID, clientID);

    std::cout << "OnSpawn: Created player entity " << playerEntityID
              << " for client " << clientID
              << " at position (" << spawnPosition.x << ", " << spawnPosition.y << ")\n";
}

void MainBehavior::OnInput(RiverCore::EventData data) {
    uint32_t entityID = data.entityID;
    auto& buttons = data.inputButtons;

    Vec2 playerVel = GetVelocity(entityID);
    float targetVelX = 0.0f;

    float currentTime = GetCurrentTime();

    // Initialize dash state for this entity if needed
    if (entityDashStates.count(entityID) == 0) {
        entityDashStates[entityID] = DashInfo();
    }
    DashInfo& dashInfo = entityDashStates[entityID];

    bool dashLeft = buttons.count("dashLeft") && buttons.at("dashLeft");
    bool dashRight = buttons.count("dashRight") && buttons.at("dashRight");

    // Dash System: Apply impulse only once when transitioning to ACTIVE state
    if ((dashLeft || dashRight) && dashInfo.state == DashState::IDLE) {
        if (dashLeft) {
            ApplyImpulse(entityID, -dashForce, 0.0f);
            if (GetFlipX(entityID)) {
                ToggleFlipX(entityID);
            }
        }
        if (dashRight) {
            ApplyImpulse(entityID, dashForce, 0.0f);
            if (!GetFlipX(entityID)) {
                ToggleFlipX(entityID);
            }
        }

        dashInfo.state = DashState::ACTIVE;
        dashInfo.startTime = currentTime;
        return;
    }

    // During dash lockout, block normal movement
    if (dashInfo.IsActive(currentTime)) {
        return;
    }

    dashInfo.state = DashState::IDLE;

    // Handle normal movement input
    bool moveLeft = buttons.count("moveLeft") && buttons.at("moveLeft");
    bool moveRight = buttons.count("moveRight") && buttons.at("moveRight");
    bool jump = buttons.count("jump") && buttons.at("jump");
    bool crouch = buttons.count("crouch") && buttons.at("crouch");

    if (moveLeft) {
        targetVelX = -moveSpeed;
        if (GetFlipX(entityID)) {
            ToggleFlipX(entityID);
        }
    }
    if (moveRight) {
        targetVelX = moveSpeed;
        if (!GetFlipX(entityID)) {
            ToggleFlipX(entityID);
        }
    }

    // Crouch reduces movement speed
    if (crouch && !IsChordActive("dashLeft") && !IsChordActive("dashRight")) {
        targetVelX *= 0.5f;
    }

    SetVelocity(entityID, targetVelX, playerVel.y);

    // Jump if on ground
    if (jump && CheckOnGround(entityID)) {
        SetVelocity(entityID, targetVelX, jumpVelocity);
    }
}

void MainBehavior::OnStartRecording(RiverCore::EventData data) {
    float keyframeInterval = static_cast<float>(data.keyframeInterval);
    StartReplayRecording(keyframeInterval);
    std::cout << "Started replay recording (keyframe interval: " << keyframeInterval << " seconds)\n";
}

void MainBehavior::OnStopRecording(RiverCore::EventData data) {
    StopReplayRecording();
    std::cout << "Stopped replay recording\n";
}

void MainBehavior::OnStartPlayback(RiverCore::EventData data) {
    StartReplayPlayback();
    std::cout << "Started replay playback\n";
}

void MainBehavior::OnStopPlayback(RiverCore::EventData data) {
    StopReplayPlayback();
    std::cout << "Stopped replay playback\n";
}

void MainBehavior::OnClearReplay(RiverCore::EventData data) {
    ClearReplay();
    std::cout << "Cleared replay from memory\n";
}
