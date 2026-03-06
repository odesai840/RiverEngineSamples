#include "MainBehavior.h"
#include <iostream>
#include <cstdlib>

void MainBehavior::OnStart() {
    SetGravity(0.0f);
    SetCameraPosition(0.0f, 0.0f);
    srand(static_cast<unsigned>(GetCurrentTime()));

    // Create grid background
    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            bool isDark = (x + y) % 2 == 0;
            uint8_t r = isDark ? 34 : 50;
            uint8_t g = isDark ? 139 : 180;
            uint8_t b = isDark ? 34 : 50;

            uint32_t tile = AddSpritelessEntity(
                static_cast<float>(TILE_SIZE),
                static_cast<float>(TILE_SIZE),
                r, g, b, 255,
                GridToWorldX(x), GridToWorldY(y),
                0.0f, 1.0f, 1.0f, false
            );

            gridTiles[gridTileCount++] = tile;
        }
    }

    // Register input handler
    Register(RiverCore::EVENT_TYPE_INPUT,
             RiverCore::Event(RiverCore::EVENT_TYPE_INPUT,
                              [this](RiverCore::EventData d) { OnInput(d); }));

    InitializeSnake();
    SpawnFood();

    std::cout << "GAME START\n";
    std::cout << "Controls:\n";
    std::cout << "  WASD / Arrow Keys - Change direction\n";
    std::cout << "  ESC - Pause/Resume\n";
    std::cout << "  R - Restart\n\n";
}

void MainBehavior::OnUpdate(float deltaTime) {
    HandleSystemInput();

    if (!gamePaused && gameState == GameState::PLAYING) {
        RiverCore::EventData inputData;
        inputData.inputButtons["up"] = IsKeyPressed(SDL_SCANCODE_W) || IsKeyPressed(SDL_SCANCODE_UP);
        inputData.inputButtons["down"] = IsKeyPressed(SDL_SCANCODE_S) || IsKeyPressed(SDL_SCANCODE_DOWN);
        inputData.inputButtons["left"] = IsKeyPressed(SDL_SCANCODE_A) || IsKeyPressed(SDL_SCANCODE_LEFT);
        inputData.inputButtons["right"] = IsKeyPressed(SDL_SCANCODE_D) || IsKeyPressed(SDL_SCANCODE_RIGHT);
        Queue(RiverCore::EVENT_TYPE_INPUT, inputData);

        moveTimer += deltaTime;
        if (moveTimer >= currentMoveInterval) {
            MoveSnake();
            moveTimer -= currentMoveInterval;
        }
    }

    Raise();
}

void MainBehavior::InitializeSnake() {
    snake.clear();

    const int START_X = GRID_WIDTH / 2;
    const int START_Y = GRID_HEIGHT / 2;
    const int INITIAL_LENGTH = 3;

    for (int i = 0; i < INITIAL_LENGTH; i++) {
        SnakeSegment segment;
        segment.gridX = START_X - i;
        segment.gridY = START_Y;
        segment.direction = Direction::RIGHT;

        const char* spritePath;
        if (i == 0) {
            spritePath = "Assets/head_right.png";
        } else if (i == INITIAL_LENGTH - 1) {
            spritePath = "Assets/tail_right.png";
        } else {
            spritePath = "Assets/body_horizontal.png";
        }

        segment.entityID = AddEntity(
            spritePath,
            GridToWorldX(segment.gridX),
            GridToWorldY(segment.gridY),
            GetRotationForDirection(segment.direction),
            1.0f, 1.0f, false
        );
        SetColliderType(segment.entityID, ColliderType::TRIGGER);
        snake.push_back(segment);
    }

    currentDirection = Direction::RIGHT;
    pendingDirection = Direction::RIGHT;
}

void MainBehavior::MoveSnake() {
    if (directionChangePending) {
        currentDirection = pendingDirection;
        directionChangePending = false;
    }

    int oldHeadX = snake[0].gridX;
    int oldHeadY = snake[0].gridY;

    int newHeadX = oldHeadX;
    int newHeadY = oldHeadY;

    switch (currentDirection) {
        case Direction::UP:    newHeadY++; break;
        case Direction::DOWN:  newHeadY--; break;
        case Direction::LEFT:  newHeadX--; break;
        case Direction::RIGHT: newHeadX++; break;
    }

    if (!IsInBounds(newHeadX, newHeadY)) {
        GameOver();
        return;
    }

    if (IsOccupiedBySnake(newHeadX, newHeadY)) {
        GameOver();
        return;
    }

    bool ateFood = (newHeadX == foodX && newHeadY == foodY);

    // Store all old positions and directions
    std::vector<int> oldX, oldY;
    std::vector<Direction> oldDir;
    for (const auto& segment : snake) {
        oldX.push_back(segment.gridX);
        oldY.push_back(segment.gridY);
        oldDir.push_back(segment.direction);
    }

    // Move head to new position
    snake[0].gridX = newHeadX;
    snake[0].gridY = newHeadY;
    snake[0].direction = currentDirection;

    // Move body segments to new position
    for (size_t i = 1; i < snake.size(); i++) {
        snake[i].gridX = oldX[i - 1];
        snake[i].gridY = oldY[i - 1];
        snake[i].direction = oldDir[i - 1];
    }

    // Update all visual positions
    for (const auto& segment : snake) {
        SetPosition(segment.entityID, GridToWorldX(segment.gridX), GridToWorldY(segment.gridY));
    }

    // Update head sprite if direction changed
    if (oldDir[0] != currentDirection) {
        RemoveEntity(snake[0].entityID);
        snake[0].entityID = AddEntity(
            GetHeadSprite(currentDirection),
            GridToWorldX(snake[0].gridX),
            GridToWorldY(snake[0].gridY),
            0.0f, 1.0f, 1.0f, false
        );
        SetColliderType(snake[0].entityID, ColliderType::TRIGGER);
    }

    // Update body sprites
    for (size_t i = 1; i < snake.size() - 1; i++) {
        Direction dirToHead = GetDirectionBetween(snake[i].gridX, snake[i].gridY,
                                                  snake[i-1].gridX, snake[i-1].gridY);
        Direction dirToTail = GetDirectionBetween(snake[i].gridX, snake[i].gridY,
                                                  snake[i+1].gridX, snake[i+1].gridY);

        const char* newSprite = GetBodySprite(dirToHead, dirToTail);

        RemoveEntity(snake[i].entityID);
        snake[i].entityID = AddEntity(
            newSprite,
            GridToWorldX(snake[i].gridX),
            GridToWorldY(snake[i].gridY),
            0.0f, 1.0f, 1.0f, false
        );
        SetColliderType(snake[i].entityID, ColliderType::TRIGGER);
    }

    // Update tail sprite
    if (snake.size() > 1) {
        Direction tailDir = GetDirectionBetween(snake[snake.size()-2].gridX, snake[snake.size()-2].gridY,
                                                snake[snake.size()-1].gridX, snake[snake.size()-1].gridY);
        RemoveEntity(snake.back().entityID);
        snake.back().entityID = AddEntity(
            GetTailSprite(tailDir),
            GridToWorldX(snake.back().gridX),
            GridToWorldY(snake.back().gridY),
            0.0f, 1.0f, 1.0f, false
        );
        SetColliderType(snake.back().entityID, ColliderType::TRIGGER);
    }

    if (ateFood) {
        SnakeSegment newTail;
        newTail.gridX = oldX.back();
        newTail.gridY = oldY.back();
        newTail.direction = oldDir.back();

        Direction newTailDir = GetDirectionBetween(snake.back().gridX, snake.back().gridY,
                                                   newTail.gridX, newTail.gridY);
        newTail.entityID = AddEntity(
            GetTailSprite(newTailDir),
            GridToWorldX(newTail.gridX),
            GridToWorldY(newTail.gridY),
            0.0f, 1.0f, 1.0f, false
        );
        SetColliderType(newTail.entityID, ColliderType::TRIGGER);
        snake.push_back(newTail);

        // Convert old tail to a body segment
        size_t oldTailIndex = snake.size() - 2;
        if (snake.size() > 2) {
            Direction dirToHead = GetDirectionBetween(snake[oldTailIndex].gridX, snake[oldTailIndex].gridY,
                                                      snake[oldTailIndex - 1].gridX, snake[oldTailIndex - 1].gridY);
            Direction dirToTail = GetDirectionBetween(snake[oldTailIndex].gridX, snake[oldTailIndex].gridY,
                                                      snake[oldTailIndex + 1].gridX, snake[oldTailIndex + 1].gridY);

            RemoveEntity(snake[oldTailIndex].entityID);
            snake[oldTailIndex].entityID = AddEntity(
                GetBodySprite(dirToHead, dirToTail),
                GridToWorldX(snake[oldTailIndex].gridX),
                GridToWorldY(snake[oldTailIndex].gridY),
                0.0f, 1.0f, 1.0f, false
            );
            SetColliderType(snake[oldTailIndex].entityID, ColliderType::TRIGGER);
        }

        RemoveEntity(foodEntityID);
        SpawnFood();
        IncrementScore();
        UpdateDifficulty();
    }
}

void MainBehavior::SpawnFood() {
    int maxAttempts = 1000;

    do {
        foodX = rand() % GRID_WIDTH;
        foodY = rand() % GRID_HEIGHT;
        maxAttempts--;
    } while (IsOccupiedBySnake(foodX, foodY) && maxAttempts > 0);

    if (maxAttempts == 0) {
        gameState = GameState::WON;
        std::cout << "\nPERFECT GAME\n";
        std::cout << "You filled the entire grid!\n";
        std::cout << "Final Score: " << score << "\n\n";
        return;
    }

    foodEntityID = AddEntity(
        "Assets/apple.png",
        GridToWorldX(foodX), GridToWorldY(foodY),
        0.0f, 1.0f, 1.0f, false
    );
    SetColliderType(foodEntityID, ColliderType::TRIGGER);
}

bool MainBehavior::IsInBounds(int gridX, int gridY) {
    return gridX >= 0 && gridX < GRID_WIDTH && gridY >= 0 && gridY < GRID_HEIGHT;
}

bool MainBehavior::IsOccupiedBySnake(int gridX, int gridY) {
    for (const auto& segment : snake) {
        if (segment.gridX == gridX && segment.gridY == gridY) {
            return true;
        }
    }
    return false;
}

void MainBehavior::OnInput(RiverCore::EventData data) {
    bool up = data.inputButtons["up"];
    bool down = data.inputButtons["down"];
    bool left = data.inputButtons["left"];
    bool right = data.inputButtons["right"];

    Direction newDirection = pendingDirection;

    if (up) newDirection = Direction::UP;
    if (down) newDirection = Direction::DOWN;
    if (left) newDirection = Direction::LEFT;
    if (right) newDirection = Direction::RIGHT;

    if (!IsOppositeDirection(newDirection, currentDirection)) {
        pendingDirection = newDirection;
        directionChangePending = true;
    }
}

void MainBehavior::HandleSystemInput() {
    bool pausePressed = IsKeyPressed(SDL_SCANCODE_ESCAPE);
    if (pausePressed && !pauseSwitched && gameState == GameState::PLAYING) {
        gamePaused = !gamePaused;
        SetPaused(gamePaused);

        if (gamePaused) {
            pausedOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 255, 255, 255, 100,
                                                0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
            std::cout << "PAUSED\n";
        } else {
            if (pausedOverlay != 0) {
                RemoveEntity(pausedOverlay);
                pausedOverlay = 0;
            }
            std::cout << "RESUMED\n";
        }
    }
    pauseSwitched = pausePressed;

    if (gameState == GameState::GAME_OVER || gameState == GameState::WON) {
        if (gameOverOverlay == 0) {
            if (gameState == GameState::WON) {
                gameOverOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 0, 255, 0, 100,
                                                      0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
            } else {
                gameOverOverlay = AddSpritelessEntity(1920.0f, 1080.0f, 255, 0, 0, 100,
                                                      0.0f, 0.0f, 0.0f, 1.0f, 1.0f, false);
            }
        }

        bool resetPressed = IsKeyPressed(SDL_SCANCODE_R);
        if (resetPressed && !resetSwitched) {
            ResetGame();
        }
        resetSwitched = resetPressed;
    }
}

bool MainBehavior::IsOppositeDirection(Direction dir1, Direction dir2) {
    return (dir1 == Direction::UP && dir2 == Direction::DOWN) ||
        (dir1 == Direction::DOWN && dir2 == Direction::UP) ||
        (dir1 == Direction::LEFT && dir2 == Direction::RIGHT) ||
        (dir1 == Direction::RIGHT && dir2 == Direction::LEFT);
}

void MainBehavior::UpdateDifficulty() {
    float speedMultiplier = 1.0f + ((snake.size() - 3) / 3) * 0.05f;
    currentMoveInterval = baseMoveInterval / speedMultiplier;
    if (currentMoveInterval < 0.05f) {
        currentMoveInterval = 0.05f;
    }
}

void MainBehavior::IncrementScore() {
    score += 10;
    std::cout << "Food eaten! Score: " << score << " | Length: " << snake.size() << "\n";
}

void MainBehavior::GameOver() {
    gameState = GameState::GAME_OVER;
    SetPaused(true);

    std::cout << "\nGAME OVER\n";
    std::cout << "Final Score: " << score << "\n";
    std::cout << "Final Length: " << snake.size() << "\n";
    std::cout << "Press R to Restart\n\n";
}

void MainBehavior::ResetGame() {
    if (gameOverOverlay != 0) {
        RemoveEntity(gameOverOverlay);
        gameOverOverlay = 0;
    }
    if (pausedOverlay != 0) {
        RemoveEntity(pausedOverlay);
        pausedOverlay = 0;
    }

    // Destroy all snake entities
    for (const auto& segment : snake) {
        RemoveEntity(segment.entityID);
    }
    snake.clear();

    if (foodEntityID != 0) {
        RemoveEntity(foodEntityID);
        foodEntityID = 0;
    }

    score = 0;
    moveTimer = 0.0f;
    currentMoveInterval = baseMoveInterval;
    currentDirection = Direction::RIGHT;
    pendingDirection = Direction::RIGHT;
    directionChangePending = false;
    gameState = GameState::PLAYING;
    gamePaused = false;

    InitializeSnake();
    SpawnFood();

    SetPaused(false);
    std::cout << "GAME RESET\n\n";
}

float MainBehavior::GridToWorldX(int gridX) {
    return WORLD_OFFSET_X + (gridX * TILE_SIZE) + (TILE_SIZE / 2.0f);
}

float MainBehavior::GridToWorldY(int gridY) {
    return WORLD_OFFSET_Y + (gridY * TILE_SIZE) + (TILE_SIZE / 2.0f);
}

float MainBehavior::GetRotationForDirection(Direction dir) {
    switch (dir) {
        case Direction::RIGHT: return 0.0f;
        case Direction::DOWN:  return 90.0f;
        case Direction::LEFT:  return 180.0f;
        case Direction::UP:    return 270.0f;
    }
    return 0.0f;
}

Direction MainBehavior::GetDirectionBetween(int fromX, int fromY, int toX, int toY) {
    int dx = toX - fromX;
    int dy = toY - fromY;

    if (dx > 0) return Direction::RIGHT;
    if (dx < 0) return Direction::LEFT;
    if (dy > 0) return Direction::UP;
    if (dy < 0) return Direction::DOWN;

    return Direction::RIGHT;
}

const char* MainBehavior::GetHeadSprite(Direction dir) {
    switch (dir) {
        case Direction::UP:    return "Assets/head_up.png";
        case Direction::DOWN:  return "Assets/head_down.png";
        case Direction::LEFT:  return "Assets/head_left.png";
        case Direction::RIGHT: return "Assets/head_right.png";
    }
    return "Assets/head_right.png";
}

const char* MainBehavior::GetTailSprite(Direction dir) {
    switch (dir) {
        case Direction::UP:    return "Assets/tail_up.png";
        case Direction::DOWN:  return "Assets/tail_down.png";
        case Direction::LEFT:  return "Assets/tail_left.png";
        case Direction::RIGHT: return "Assets/tail_right.png";
    }
    return "Assets/tail_right.png";
}

const char* MainBehavior::GetBodySprite(Direction from, Direction to) {
    // Straight pieces
    if (IsOppositeDirection(from, to)) {
        if (from == Direction::LEFT || from == Direction::RIGHT ||
            to == Direction::LEFT || to == Direction::RIGHT) {
            return "Assets/body_horizontal.png";
        } else {
            return "Assets/body_vertical.png";
        }
    }

    // Corner pieces
    if ((from == Direction::RIGHT && to == Direction::UP) ||
        (from == Direction::UP && to == Direction::RIGHT)) {
        return "Assets/body_topright.png";
    }
    
    if ((from == Direction::LEFT && to == Direction::UP) ||
        (from == Direction::UP && to == Direction::LEFT)) {
        return "Assets/body_topleft.png";
    }
    
    if ((from == Direction::RIGHT && to == Direction::DOWN) ||
        (from == Direction::DOWN && to == Direction::RIGHT)) {
        return "Assets/body_bottomright.png";
    }
    
    if ((from == Direction::LEFT && to == Direction::DOWN) ||
        (from == Direction::DOWN && to == Direction::LEFT)) {
        return "Assets/body_bottomleft.png";
    }

    return "Assets/body_horizontal.png";
}
