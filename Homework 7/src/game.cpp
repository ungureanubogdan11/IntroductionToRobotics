#include "hardware.h"
#include "game.h"

#include <cstdio>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_random.h"
#include <cstdlib>
#include <numeric>
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG = "GAME";

namespace
{

    struct Note
    {
        uint32_t freqHz; // 0 = silence/rest
        uint64_t durationUs;
    };

    constexpr Note sfxMenuMove[] = {
        {660, 40000LL} // Short soft blip
    };

    constexpr Note sfxButtonPress[] = {
        {880, 50000LL},
        {1175, 70000LL} // Crisp confirm chime
    };

    constexpr Note sfxCatch[] = {
        {1047, 50000LL}, // C6
        {1319, 50000LL}, // E6
        {1568, 90000LL}  // G6
    };

    constexpr Note sfxWarning[] = {
        {1500, 80000LL} // Urgent high beep
    };

    const Note *currentSfx = nullptr;
    size_t sfxLength = 0;
    size_t sfxIndex = 0;
    uint64_t sfxNoteStartUs = 0;
    uint64_t lastWarningUs = 0;

    template <size_t N>
    void playSfx(const Note(&notes)[N], uint64_t nowUs)
    {
        currentSfx = notes;
        sfxLength = N;
        sfxIndex = 0;
        sfxNoteStartUs = nowUs;
        buzzerStart(currentSfx[0].freqHz);
    }

    void updateSfx(uint64_t nowUs)
    {
        if (!currentSfx)
            return;

        if (nowUs - sfxNoteStartUs >= currentSfx[sfxIndex].durationUs)
        {
            sfxIndex++;
            if (sfxIndex < sfxLength)
            {
                sfxNoteStartUs = nowUs;
                buzzerStart(currentSfx[sfxIndex].freqHz);
            }
            else
            {
                buzzerStop();
                currentSfx = nullptr;
            }
        }
    }

    constexpr int64_t bannerDuration = 2000000LL; // 2 seconds
    constexpr int64_t countdownStep = 1000000LL;  // 1 second per tick

    enum class NavInput : uint8_t
    {
        None,
        Up,
        Down,
        Select
    };

    GameState state = GameState::Home;
    GameMode selectedMode = GameMode::Timed;
    Difficulty selectedDifficulty = Difficulty::Easy;

    uint8_t cursorIndex = 0; // 0 = first option, 1 = second option
    int64_t stateStartTimeUs = 0;
    int lastRenderedCountdown = -1;
    bool screenNeedsRedraw = true;
    bool printGameState = true;

    struct Pair
    {
        uint8_t first = 1, second = 1;
        bool operator!=(const Pair &other) const
        {
            return first != other.first || second != other.second;
        }
    } netPosition, prevPosition;

    NavInput readMenuInput()
    {
        if (joystickUp())
            return NavInput::Up;
        if (joystickDown())
            return NavInput::Down;
        if (joystickPressed())
            return NavInput::Select;

        return NavInput::None;
    }

    // custom chars
    constexpr uint8_t fireflyChar[] = {
        0x0A,
        0x04,
        0x04,
        0x1F,
        0x15,
        0x0E,
        0x04,
        0x04};

    constexpr uint8_t netChar[] = {
        0x15,
        0x0A,
        0x04,
        0x1D,
        0x17,
        0x04,
        0x0A,
        0x15};

    constexpr uint8_t caughtChar[] = {
        0x1F,
        0x1F,
        0x1F,
        0x1F,
        0x1F,
        0x1F,
        0x1F,
        0x1F};

    // game variables
    uint64_t inputTime;
    uint64_t genTime;
    constexpr uint64_t inputPeriod = 200000LL; // 300ms
    constexpr uint16_t lightThreshold = 500;
    constexpr uint64_t catchDuration = 500000LL; // 500ms
    uint16_t score = 0;
    bool drawScore = true;

    constexpr uint64_t timedGameDuration = 30000000LL; // 30 seconds
    uint64_t fireflyDuration = 5000000LL;              // 5s
    uint64_t genThreshold = 1500000LL;                 // 1.5 s
    uint8_t activeFireflies = 0;
    int lastHudValue = -1;

    constexpr uint64_t longPressDuration = 1000000LL; // 1 second

    // score and long press variables
    uint16_t timedHighScore = 0;
    uint16_t endlessHighScore = 0;

    bool selectHeld = false;
    uint64_t selectPressStartUs = 0;
    bool waitForRelease = false;

    NavInput lastInput = NavInput::None;

    struct Firefly
    {
        uint64_t time;
        bool draw;
        bool caught;
        uint64_t time_caught;
    } gameMap[2][14];

    Pair getPosition(Pair last)
    {

        float distance = 0.0f;
        if (measureDistanceCm(distance))
        {
            uint16_t rev_pos = static_cast<int>(distance) - 2;
            if (rev_pos > 10)
                rev_pos = 10;
            last.first = 11 - rev_pos;
        }

        ESP_LOGI(TAG, "DISTANCE: %f", distance);

        uint16_t reading;
        if ((reading = readLight()) >= lightThreshold)
            last.second = 0;
        else
            last.second = 1;

        ESP_LOGI(TAG, "LIGHT: %d", reading);

        return last;
    }

    void enterState(GameState nextState)
    {
        state = nextState;
        stateStartTimeUs = esp_timer_get_time();
        cursorIndex = 0;
        lastRenderedCountdown = -1;
        screenNeedsRedraw = true;
        printGameState = true;
        selectHeld = false;
        waitForRelease = true;
        lcdClear();
    }

    void drawHomeScreen()
    {
        lcdSetCursor(0, 0);
        lcdPrint("FIREFLY CATCHER");
        lcdSetCursor(0, 1);
        lcdPrint("PRESS TO START");
    }

    void drawModeBanner()
    {
        lcdSetCursor(0, 0);
        lcdPrint("SELECT GAMEMODE");
    }

    void drawTwoOptionMenu(const char *opt0, const char *opt1, uint8_t selected)
    {
        char line0[17];
        char line1[17];

        // Formats as: "-> easy         " and "   hard         " on 16x2 LCD
        std::snprintf(line0, sizeof(line0), "%s %-12s", (selected == 0) ? "->" : "  ", opt0);
        std::snprintf(line1, sizeof(line1), "%s %-12s", (selected == 1) ? "->" : "  ", opt1);

        lcdSetCursor(0, 0);
        lcdPrint(line0);
        lcdSetCursor(0, 1);
        lcdPrint(line1);
    }

    void drawDifficultyBanner()
    {
        lcdSetCursor(0, 0);
        lcdPrint("SELECT");
        lcdSetCursor(0, 1);
        lcdPrint("DIFFICULTY");
    }

    void drawCountdown(int secondsLeft)
    {
        char line1[17];
        lcdSetCursor(0, 0);
        lcdPrint("GET READY...");
        std::snprintf(line1, sizeof(line1), "STARTING IN %d", secondsLeft);
        lcdSetCursor(0, 1);
        lcdPrint(line1);
    }

    void drawGameOver()
    {
        lcdSetCursor(0, 0);
        lcdPrint("GAME OVER");
        lcdSetCursor(0, 1);
        lcdPrint("PRESS TO GO HOME");
    }

    void initNvsAndLoadScores()
    {
        esp_err_t err = nvs_flash_init();
        if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
        {
            ESP_ERROR_CHECK(nvs_flash_erase());
            err = nvs_flash_init();
        }
        ESP_ERROR_CHECK(err);

        nvs_handle_t handle;
        if (nvs_open("game_scores", NVS_READONLY, &handle) == ESP_OK)
        {
            nvs_get_u16(handle, "timed_hi", &timedHighScore);
            nvs_get_u16(handle, "endless_hi", &endlessHighScore);
            nvs_close(handle);
        }
        ESP_LOGI(TAG, "Loaded high scores - Timed: %u, Endless: %u", timedHighScore, endlessHighScore);
    }

    void saveHighScore(const char *key, uint16_t value)
    {
        nvs_handle_t handle;
        if (nvs_open("game_scores", NVS_READWRITE, &handle) == ESP_OK)
        {
            nvs_set_u16(handle, key, value);
            nvs_commit(handle);
            nvs_close(handle);
        }
    }

    void checkAndSaveHighScore()
    {
        if (selectedMode == GameMode::Timed && score > timedHighScore)
        {
            timedHighScore = score;
            saveHighScore("timed_hi", timedHighScore);
            ESP_LOGI(TAG, "New Timed high score: %u", timedHighScore);
        }
        else if (selectedMode == GameMode::Endless && score > endlessHighScore)
        {
            endlessHighScore = score;
            saveHighScore("endless_hi", endlessHighScore);
            ESP_LOGI(TAG, "New Endless high score: %u", endlessHighScore);
        }
    }

    void drawHighScores()
    {
        char line0[17];
        char line1[17];
        std::snprintf(line0, sizeof(line0), "TIMED HI:  %5u", timedHighScore);
        std::snprintf(line1, sizeof(line1), "ENDLESS HI:%5u", endlessHighScore);

        lcdSetCursor(0, 0);
        lcdPrint(line0);
        lcdSetCursor(0, 1);
        lcdPrint(line1);
    }

} // namespace

void initGame()
{
    srand(esp_random());
    lcdCreateChar(0, fireflyChar);
    lcdCreateChar(1, netChar);
    lcdCreateChar(2, caughtChar);
    selectedMode = GameMode::Timed;
    selectedDifficulty = Difficulty::Easy;
    initNvsAndLoadScores();
    enterState(GameState::Home);
}

void updateGame()
{
    const uint64_t nowUs = esp_timer_get_time();
    updateSfx(nowUs);
    const uint64_t elapsedUs = nowUs - stateStartTimeUs;
    const NavInput input = readMenuInput();

    switch (state)
    {
    case GameState::Home:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: HOME");
            printGameState = false;
        }
        if (screenNeedsRedraw)
        {
            drawHomeScreen();
            screenNeedsRedraw = false;
        }
        if (input == NavInput::Select)
        {
            playSfx(sfxButtonPress, nowUs);
            enterState(GameState::ModeBanner);
        }
        break;
    }

    case GameState::ModeBanner:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: MODE BANNER");
            printGameState = false;
        }
        if (screenNeedsRedraw)
        {
            drawModeBanner();
            screenNeedsRedraw = false;
        }
        if (elapsedUs >= bannerDuration)
        {
            enterState(GameState::SelectMode);
        }
        break;
    }

    case GameState::SelectMode:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: SELECT MODE");
            printGameState = false;
        }

        if (input == NavInput::Up && cursorIndex > 0)
        {
            cursorIndex--;
            screenNeedsRedraw = true;
            playSfx(sfxMenuMove, nowUs);
        }
        else if (input == NavInput::Down && cursorIndex < 1)
        {
            cursorIndex++;
            screenNeedsRedraw = true;
            playSfx(sfxMenuMove, nowUs);
        }

        if (screenNeedsRedraw)
        {
            drawTwoOptionMenu("timed", "endless", cursorIndex);
            screenNeedsRedraw = false;
        }

        // handle short press vs. 1s long press
        bool pressed = joystickPressed();
        if (waitForRelease)
        {
            if (!pressed)
                waitForRelease = false;
            break;
        }

        if (pressed)
        {
            if (!selectHeld)
            {
                selectHeld = true;
                selectPressStartUs = nowUs;
            }
            else if (nowUs - selectPressStartUs >= longPressDuration)
            {
                playSfx(sfxButtonPress, nowUs);
                enterState(GameState::HighScores);
                break;
            }
        }
        else if (selectHeld)
        {
            // Released before 1 second -> normal selection
            selectHeld = false;
            selectedMode = (cursorIndex == 0) ? GameMode::Timed : GameMode::Endless;
            playSfx(sfxButtonPress, nowUs);
            enterState(GameState::DifficultyBanner);
        }
        break;
    }

    case GameState::HighScores:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: HIGH SCORES");
            printGameState = false;
        }
        if (screenNeedsRedraw)
        {
            drawHighScores();
            screenNeedsRedraw = false;
        }

        bool pressed = joystickPressed();
        if (waitForRelease)
        {
            if (!pressed)
                waitForRelease = false;
            break;
        }

        if (pressed)
        {
            playSfx(sfxButtonPress, nowUs);
            enterState(GameState::SelectMode);
        }
        break;
    }

    case GameState::DifficultyBanner:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: DIFFICULTY BANNER");
            printGameState = false;
        }
        if (screenNeedsRedraw)
        {
            drawDifficultyBanner();
            screenNeedsRedraw = false;
        }
        if (elapsedUs >= bannerDuration)
        {
            enterState(GameState::SelectDifficulty);
        }
        break;
    }

    case GameState::SelectDifficulty:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: SELECT DIFFICULTY");
            printGameState = false;
        }
        if (input == NavInput::Up && cursorIndex > 0)
        {
            cursorIndex--;
            playSfx(sfxMenuMove, nowUs);
            screenNeedsRedraw = true;
        }
        else if (input == NavInput::Down && cursorIndex < 1)
        {
            cursorIndex++;
            playSfx(sfxMenuMove, nowUs);
            screenNeedsRedraw = true;
        }

        if (screenNeedsRedraw)
        {
            drawTwoOptionMenu("easy", "hard", cursorIndex);
            screenNeedsRedraw = false;
        }

        if (input == NavInput::Select)
        {
            selectedDifficulty = (cursorIndex == 0) ? Difficulty::Easy : Difficulty::Hard;
            playSfx(sfxButtonPress, nowUs);
            enterState(GameState::Countdown);
        }
        break;
    }

    case GameState::Countdown:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: COUNTDOWN");
            printGameState = false;
        }
        int secondsElapsed = static_cast<int>(elapsedUs / countdownStep);
        int secondsLeft = 3 - secondsElapsed;

        if (secondsLeft <= 0)
        {
            screenNeedsRedraw = true;
            inputTime = nowUs;
            genTime = nowUs;
            score = 0;
            lastHudValue = -1;
            drawScore = true;
            activeFireflies = 0;
            netPosition = {1, 1};
            prevPosition = {1, 1};

            if (selectedMode == GameMode::Timed)
            {
                genThreshold = 1000000LL;                                                           // 1s
                fireflyDuration = (selectedDifficulty == Difficulty::Hard) ? 3500000LL : 5000000LL; // 3.5s vs 5s
            }
            else if (selectedMode == GameMode::Endless)
            {
                genThreshold = (selectedDifficulty == Difficulty::Hard) ? 900000LL : 1300000LL; // 0.9s vs 1.3s
            }

            for (int i = 0; i <= 1; ++i)
            {
                for (int j = 1; j <= 10; ++j)
                {
                    gameMap[i][j] = {0, false, false, 0};
                }
            }

            enterState(GameState::InGame);
            break;
        }

        if (secondsLeft != lastRenderedCountdown || screenNeedsRedraw)
        {
            lastRenderedCountdown = secondsLeft;
            screenNeedsRedraw = false;
            playSfx(sfxWarning, nowUs);
            drawCountdown(secondsLeft);
        }
        break;
    }

    case GameState::InGame:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: IN GAME");
            printGameState = false;
        }
        // gameplay loop using selectedMode and selectedDifficulty

        // generate new fireflies at random positions (row = 0-1, column = 1-10) frequently
        if (nowUs - genTime >= genThreshold && activeFireflies < 20)
        {
            uint8_t col = rand() % 10 + 1;
            uint8_t row = rand() % 2;
            while (gameMap[row][col].draw)
            {
                col = rand() % 10 + 1;
                row = rand() % 2;
            }
            gameMap[row][col] = {nowUs, true, false, 0};
            activeFireflies++;
            lcdSetCursor(col, row);
            if (netPosition.first == col && netPosition.second == row)
                lcdData(2);
            else
                lcdData(0);
            ESP_LOGI(TAG, "New firefly at position(row, col): %d, %d", row, col);
            genTime = nowUs;
        }

        // check remaining time for fireflies
        if (selectedMode == GameMode::Timed)
        {
            for (int row = 0; row <= 1; ++row)
            {
                for (int col = 1; col < 11; ++col)
                {
                    if (gameMap[row][col].draw && nowUs - gameMap[row][col].time >= fireflyDuration)
                    {
                        gameMap[row][col] = {0, false, false, 0};
                        activeFireflies--;
                        lcdSetCursor(col, row);
                        if (netPosition.first == col && netPosition.second == row)
                            lcdData(1);
                        else
                            lcdPrint(" ");
                        ESP_LOGI(TAG, "Firefly at position %d, %d, escaped!", row, col);
                    }
                }
            }
        }

        // take input frequently and draw the net accordingly
        if (nowUs - inputTime >= inputPeriod)
        {
            prevPosition = netPosition;
            netPosition = getPosition(netPosition);
            inputTime = nowUs;

            // restore the previous tile if the net moved
            if (netPosition != prevPosition)
            {
                auto prevFirefly = &gameMap[prevPosition.second][prevPosition.first];
                lcdSetCursor(prevPosition.first, prevPosition.second);
                if (prevFirefly->draw)
                {
                    prevFirefly->caught = false;
                    prevFirefly->time_caught = 0;
                    lcdData(0); // leave just the firefly behind
                }
                else
                {
                    lcdPrint(" "); // clear the empty tile
                }
            }

            // evaluate and draw the current tile
            auto firefly = &gameMap[netPosition.second][netPosition.first];
            lcdSetCursor(netPosition.first, netPosition.second);

            // catch logic
            if (firefly->draw)
            {
                lcdData(2);
                if (firefly->caught == false)
                {
                    firefly->caught = true;
                    firefly->time_caught = nowUs;
                }
                else
                {
                    if (nowUs - firefly->time_caught >= catchDuration)
                    {
                        Firefly aux = {0, false, false, 0};
                        *firefly = aux;
                        lcdSetCursor(netPosition.first, netPosition.second);
                        lcdData(1);
                        score++;
                        playSfx(sfxCatch, nowUs);
                        activeFireflies--;
                        drawScore = true;
                        ESP_LOGI(TAG, "Caught firefly at position: %d, %d", netPosition.second, netPosition.first);
                    }
                }
            }
            else
            {
                lcdData(1); // Draw the empty net on the new tile
            }
            ESP_LOGI(TAG, "Net position: %d, %d;", netPosition.first, netPosition.second);
        }

        // prints score if needed
        if (drawScore)
        {
            lcdSetCursor(14, 0);
            char buf[10];
            sprintf(buf, "%d", score);
            lcdPrint(buf);
            drawScore = false;
        }

        // prints time remaining / firefly count
        int hudValue = 0;
        if (selectedMode == GameMode::Timed)
        {
            int64_t remainingUs = static_cast<int64_t>(timedGameDuration) - static_cast<int64_t>(elapsedUs);
            hudValue = (remainingUs > 0) ? static_cast<int>((remainingUs + 999999LL) / 1000000LL) : 0;
        }
        else if (selectedMode == GameMode::Endless)
        {
            hudValue = activeFireflies;
        }

        if (hudValue != lastHudValue)
        {
            if (selectedMode == GameMode::Timed && hudValue <= 3 && hudValue > 0)
            {
                playSfx(sfxWarning, nowUs);
            }
            lastHudValue = hudValue;
            lcdSetCursor(14, 1);
            char buf[4];
            std::snprintf(buf, sizeof(buf), "%2d", hudValue);
            lcdPrint(buf);
        }

        if (selectedMode == GameMode::Endless && activeFireflies >= 17 && !currentSfx)
        {
            if (nowUs - lastWarningUs >= 600000LL)
            {
                lastWarningUs = nowUs;
                playSfx(sfxWarning, nowUs);
            }
        }

        // checks for if the game is over

        if (selectedMode == GameMode::Timed)
        {
            if (elapsedUs >= timedGameDuration)
            {
                checkAndSaveHighScore();
                enterState(GameState::GameOver);
                break;
            }
        }
        else if (selectedMode == GameMode::Endless)
        {
            if (activeFireflies >= 20)
            {
                checkAndSaveHighScore();
                enterState(GameState::GameOver);
                break;
            }
        }

        break;
    }

    case GameState::GameOver:
    {
        if (printGameState)
        {
            ESP_LOGI(TAG, "GAME STATE: GAME OVER");
            printGameState = false;
        }
        if (screenNeedsRedraw)
        {
            drawGameOver();
            screenNeedsRedraw = false;
        }
        if (input != NavInput::Select && lastInput == NavInput::Select)
        {
            playSfx(sfxButtonPress, nowUs);
            enterState(GameState::Home);
        }
        lastInput = input;
        break;
    }
    }
}