#ifndef MAIN_BEHAVIOR_H
#define MAIN_BEHAVIOR_H

#include "GameInterface.h"
#include <vector>

using Vec2 = RiverCore::Vec2;
using ColliderType = RiverCore::ColliderType;

enum class GameState {
    PLAYING,
    PAUSED,
    GAME_OVER,
    WON
};

enum class Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

struct SnakeSegment {
    int gridX;
    int gridY;
    uint32_t entityID;
    Direction direction;
};

class MainBehavior : public RiverCore::GameInterface {
public:
    void OnStart() override;
    void OnUpdate(float deltaTime) override;
    void OnInput(RiverCore::EventData data);

private:
    // Grid configuration
    static const int TILE_SIZE = 40;
    static const int GRID_WIDTH = 48;
    static const int GRID_HEIGHT = 27;
    static constexpr float WORLD_OFFSET_X = -960.0f;
    static constexpr float WORLD_OFFSET_Y = -540.0f;

    // Snake data
    std::vector<SnakeSegment> snake;
    Direction currentDirection = Direction::RIGHT;
    Direction pendingDirection = Direction::RIGHT;
    bool directionChangePending = false;

    // Food
    int foodX = -1;
    int foodY = -1;
    uint32_t foodEntityID = 0;

    // Movement timing
    float moveTimer = 0.0f;
    float baseMoveInterval = 0.2f;
    float currentMoveInterval = 0.2f;

    // Game state
    GameState gameState = GameState::PLAYING;
    int score = 0;
    bool gamePaused = false;
    uint32_t gameOverOverlay = 0;
    uint32_t pausedOverlay = 0;

    // Input debouncing
    bool pauseSwitched = false;
    bool resetSwitched = false;

    // Grid background
    static const int MAX_GRID_TILES = 48 * 27;
    uint32_t gridTiles[MAX_GRID_TILES] = {};
    int gridTileCount = 0;

    // Helper functions
    void InitializeSnake();
    void MoveSnake();
    void SpawnFood();
    bool IsInBounds(int gridX, int gridY);
    bool IsOccupiedBySnake(int gridX, int gridY);
    void HandleSystemInput();
    bool IsOppositeDirection(Direction dir1, Direction dir2);
    void UpdateDifficulty();
    void IncrementScore();
    void GameOver();
    void ResetGame();
    float GridToWorldX(int gridX);
    float GridToWorldY(int gridY);
    float GetRotationForDirection(Direction dir);
    Direction GetDirectionBetween(int fromX, int fromY, int toX, int toY);
    const char* GetHeadSprite(Direction dir);
    const char* GetTailSprite(Direction dir);
    const char* GetBodySprite(Direction from, Direction to);
};

#endif
