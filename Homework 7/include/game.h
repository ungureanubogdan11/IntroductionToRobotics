#pragma once

#include <cstdint>

enum class GameMode : uint8_t
{
    Timed,
    Endless
};

enum class Difficulty : uint8_t
{
    Easy,
    Hard
};

enum class GameState
{
    Home,
    ModeBanner,
    SelectMode,
    HighScores,
    DifficultyBanner,
    SelectDifficulty,
    Countdown,
    InGame,
    GameOver
};

void initGame();
void updateGame();