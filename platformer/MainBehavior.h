#ifndef MAIN_BEHAVIOR_H
#define MAIN_BEHAVIOR_H

#include "GameInterface.h"
#include <unordered_map>
#include <vector>
#include <algorithm>

using Vec2 = RiverCore::Vec2;
using ColliderType = RiverCore::ColliderType;
using InputState = RiverCore::InputState;

class MainBehavior : public RiverCore::GameInterface {
public:
    // Called once when the game starts
    void OnStart() override;

    // Called every frame to update game state
    void OnUpdate(float deltaTime) override;

    // Called when a client connects to the server
    void OnClientConnected(uint32_t clientID) override;

    // Called when a client disconnects from the server
    void OnClientDisconnected(uint32_t clientID) override;

private:
    // Ground platform entity IDs
    uint32_t ground1 = 0;
    uint32_t ground2 = 0;
    uint32_t ground3 = 0;
    uint32_t ground4 = 0;
    uint32_t ground5 = 0;
    uint32_t ground6 = 0;

    // List of all ground entities for collision detection
    std::vector<uint32_t> groundEntities;

    // Enemy entity IDs
    uint32_t enemy1 = 0;
    uint32_t enemy2 = 0;

    // List of all enemy entities for collision detection
    std::vector<uint32_t> enemyEntities;

    // Death zone trigger at bottom of world
    uint32_t deathZone = 0;

    // Invisible trigger that controls camera transitions
    uint32_t cameraTrigger = 0;

    // Current target position for camera smoothing
    Vec2 cameraTarget = {0.0f, 0.0f};

    // Local player entity ID (standalone and listen-server host)
    uint32_t playerId = 0;

    // Maps client IDs to their player entity IDs (server mode only)
    std::unordered_map<uint32_t, uint32_t> clientPlayerEntities;

    // Horizontal movement speed in units per second
    float moveSpeed = 200.0f;

    // Vertical velocity applied when jumping
    float jumpVelocity = 600.0f;

    // Horizontal impulse applied when dashing
    float dashForce = 2000.0f;

    // Dash state machine states
    enum class DashState {
        IDLE,
        ACTIVE
    };

    // Tracks dash state for a single entity
    struct DashInfo {
        DashState state = DashState::IDLE;
        float startTime = 0.0f;
        float duration = 0.15f;

        // Returns true if dash lockout is still active
        bool IsActive(float currentTime) const {
            if (state != DashState::ACTIVE) return false;
            return (currentTime - startTime) < duration;
        }

        // Returns true if dash lockout just expired this frame
        bool ShouldEndDash(float currentTime) const {
            if (state != DashState::ACTIVE) return false;
            return (currentTime - startTime) >= duration;
        }
    };

    // Dash state per entity (supports multiplayer)
    std::unordered_map<uint32_t, DashInfo> entityDashStates;

    // Spawn point locations for players
    Vec2 spawn1 = {0.0f, 100.0f};
    Vec2 spawn2 = {-150.0f, 100.0f};
    Vec2 spawn3 = {150.0f, 100.0f};

    // Enemy1 circular path progress
    float enemy1PathProgress = 0.0f;

    // Enemy1 movement speed
    float enemy1Speed = 100.0f;

    // Enemy1 circular path center X coordinate
    float enemy1PathCenterX = 0.0f;

    // Enemy1 circular path center Y coordinate
    float enemy1PathCenterY = 0.0f;

    // Enemy1 circular path radius
    float enemy1PathRadius = 100.0f;

    // Enemy2 horizontal movement speed
    float enemy2Speed = 100.0f;

    // Enemy2 leftmost boundary position
    float enemy2LeftBound = -650.0f;

    // Enemy2 rightmost boundary position
    float enemy2RightBound = 0.0f;

    // Enemy2 current movement direction
    bool enemy2MovingLeft = true;

    // Camera smoothing interpolation factor
    float cameraSmoothing = 5.0f;

    // Prevents key repeat for scaling mode toggle (F1)
    bool scaleModeSwitched = false;

    // Prevents key repeat for debug collision toggle (F2)
    bool debugSwitched = false;

    // Current pause state of the game
    bool gamePaused = false;

    // Previous frame's input state for change detection
    std::unordered_map<std::string, bool> previousInputState;

    // Prevents key repeat for pause toggle (ESC)
    bool pauseSwitched = false;

    // Prevents key repeat for time scale increase (UP)
    bool speedUpSwitched = false;

    // Prevents key repeat for time scale decrease (DOWN)
    bool speedDownSwitched = false;

    // Prevents key repeat for replay recording start (F5)
    bool startRecordingSwitched = false;

    // Prevents key repeat for replay recording stop (F6)
    bool stopRecordingSwitched = false;

    // Prevents key repeat for replay playback start (F7)
    bool startPlaybackSwitched = false;

    // Prevents key repeat for replay playback stop (F8)
    bool stopPlaybackSwitched = false;

    // Prevents key repeat for replay clear (F9)
    bool clearReplaySwitched = false;

    // Update function for standalone mode
    void StandaloneUpdate(float deltaTime);

    // Update function for server mode (headless and listen-server)
    void ServerUpdate(float deltaTime);

    // Update function for client mode
    void ClientUpdate(float deltaTime);

    // Checks if player entity is touching ground and resets Y velocity
    bool CheckOnGround(uint32_t playerEntityID);

    // Updates all enemy movement patterns
    void UpdateEnemy(float deltaTime);

    // Returns appropriate spawn point based on client ID
    Vec2 GetSpawnPointForClient(uint32_t clientID);

    // Handles collision events (enemies, death zones, triggers)
    void OnCollision(RiverCore::EventData data);

    // Handles player death and respawn
    void OnDeath(RiverCore::EventData data);

    // Handles new player entity spawn in server mode
    void OnSpawn(RiverCore::EventData data);

    // Processes player input and applies movement/dash
    void OnInput(RiverCore::EventData data);

    // Starts replay recording system
    void OnStartRecording(RiverCore::EventData data);

    // Stops replay recording system
    void OnStopRecording(RiverCore::EventData data);

    // Starts replay playback system
    void OnStartPlayback(RiverCore::EventData data);

    // Stops replay playback system
    void OnStopPlayback(RiverCore::EventData data);

    // Clears replay data from memory
    void OnClearReplay(RiverCore::EventData data);
};

#endif
