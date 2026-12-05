#include "screens/ui_screen.h"
#include "core/core.h"

#include <cstring>

// 이름 입력 완료 공통 처리
static void TryCompleteNameInput(
    char* nameBuffer,
    int maxInputLength,
    bool* isInputComplete,
    bool* isTextBoxActive
)
{
    int len = strlen(nameBuffer);

    if (len >= 1 && len < maxInputLength)
    {
        *isInputComplete = true;
        *isTextBoxActive = false;
    }
}

// 1. 이름 입력 화면
void DrawNameInputScreen(char *nameBuffer, int maxInputLength, bool *isInputComplete)
{
    ClearBackground(Color{ 20, 24, 33, 255 });

    DrawText("EXAM SEASON SURVIVORS", GetScreenWidth() / 2 - 210, 80, 28, RED);
    DrawText("[SURVIVAL REGISTRATION FORM]", GetScreenWidth() / 2 - 140, 120, 16, YELLOW);
    DrawText("Enter Lowercase English Name (1-10 chars)", GetScreenWidth() / 2 - 200, 170, 18, LIGHTGRAY);

    Rectangle textBox = { (float)(GetScreenWidth() / 2 - 150), 220, 300, 50 };
    Vector2 mousePos = GetMousePosition();

    static bool isTextBoxActive = false;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(mousePos, textBox))
        {
            isTextBoxActive = true;
        }
        else
        {
            isTextBoxActive = false;
        }
    }

    if (isTextBoxActive)
    {
        int key = GetCharPressed();

        while (key > 0)
        {
            if (key >= 'a' && key <= 'z')
            {
                int currentLen = strlen(nameBuffer);

                if (currentLen < maxInputLength - 1)
                {
                    nameBuffer[currentLen] = (char)key;
                    nameBuffer[currentLen + 1] = '\0';
                }
            }

            key = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE))
        {
            int currentLen = strlen(nameBuffer);

            if (currentLen > 0)
            {
                nameBuffer[currentLen - 1] = '\0';
            }
        }

        // Enter 키를 누르면 이름 입력 완료
        if (IsKeyPressed(KEY_ENTER))
        {
            TryCompleteNameInput(
                nameBuffer,
                maxInputLength,
                isInputComplete,
                &isTextBoxActive
            );
        }
    }

    DrawRectangleRec(textBox, Color{ 40, 44, 52, 255 });

    DrawRectangleLines(
        (int)textBox.x,
        (int)textBox.y,
        (int)textBox.width,
        (int)textBox.height,
        isTextBoxActive ? YELLOW : DARKGRAY
    );

    DrawText(nameBuffer, (int)textBox.x + 15, (int)textBox.y + 15, 22, WHITE);

    Rectangle btnBounds = { (float)(GetScreenWidth() / 2 - 75), 320, 150, 40 };

    bool btnState = CheckCollisionPointRec(mousePos, btnBounds);

    DrawRectangleRec(btnBounds, btnState ? DARKGREEN : Color{ 0, 120, 80, 255 });
    DrawText("Confirm", (int)btnBounds.x + 40, (int)btnBounds.y + 10, 20, WHITE);

    if (btnState && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        TryCompleteNameInput(
            nameBuffer,
            maxInputLength,
            isInputComplete,
            &isTextBoxActive
        );
    }
}

// 2. 메인 화면
void DrawMainScreen(int *selectedMenu, const char *playerName)
{
    ClearBackground(Color{ 25, 30, 40, 255 });

    DrawText(
        TextFormat("Player: %s", playerName[0] != '\0' ? playerName : "None"),
        20,
        20,
        18,
        GOLD
    );

    DrawText("EXAM SEASON SURVIVORS", GetScreenWidth() / 2 - 210, 120, 30, RAYWHITE);

    Rectangle startBtn = { (float)(GetScreenWidth() / 2 - 110), 220, 220, 50 };
    Rectangle rankBtn = { (float)(GetScreenWidth() / 2 - 110), 290, 220, 50 };
    Rectangle exitBtn = { (float)(GetScreenWidth() / 2 - 110), 360, 220, 50 };

    Vector2 mousePos = GetMousePosition();

    bool startHover = CheckCollisionPointRec(mousePos, startBtn);

    DrawRectangleRec(
        startBtn,
        startHover ? Color{ 0, 160, 80, 255 } : Color{ 0, 120, 60, 255 }
    );

    DrawText("Start Survival", (int)startBtn.x + 35, (int)startBtn.y + 15, 18, WHITE);

    if (startHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        *selectedMenu = 1;
    }

    bool rankHover = CheckCollisionPointRec(mousePos, rankBtn);

    DrawRectangleRec(
        rankBtn,
        rankHover ? Color{ 200, 130, 0, 255 } : Color{ 180, 100, 0, 255 }
    );

    DrawText("Leaderboard", (int)rankBtn.x + 45, (int)rankBtn.y + 15, 18, WHITE);

    if (rankHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        *selectedMenu = 2;
    }

    bool exitHover = CheckCollisionPointRec(mousePos, exitBtn);

    DrawRectangleRec(
        exitBtn,
        exitHover ? Color{ 180, 40, 40, 255 } : Color{ 140, 30, 30, 255 }
    );

    DrawText("Give Up (Exit)", (int)exitBtn.x + 48, (int)exitBtn.y + 15, 18, WHITE);

    if (exitHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        *selectedMenu = 3;
    }
}

// 3. 리더보드 화면
void DrawLeaderboardScreen(
    bool *backToMain,
    const Leaderboard& leaderboard
)
{
    ClearBackground(Color{ 20, 24, 33, 255 });

    DrawText(
        "HALL OF SURVIVORS",
        GetScreenWidth() / 2 - 130,
        50,
        26,
        GOLD
    );

    // 테이블 제목
    DrawRectangle(100, 110, 1080, 40, Color{ 35, 40, 50, 255 });

    DrawText("Rank", 130, 122, 16, LIGHTGRAY);
    DrawText("Player Name", 260, 122, 16, LIGHTGRAY);
    DrawText("Reached Stage", 560, 122, 16, LIGHTGRAY);
    DrawText("Monsters Defeated", 860, 122, 16, LIGHTGRAY);

    // 리더보드 기록 표시
    if (leaderboard.count == 0)
    {
        DrawText(
            "No records yet.",
            GetScreenWidth() / 2 - 75,
            220,
            20,
            LIGHTGRAY
        );
    }
    else
    {
        for (int i = 0; i < leaderboard.count; i++)
        {
            const LeaderboardRecord& record = leaderboard.records[i];

            int rowY = 160 + i * 38;

            DrawRectangle(
                100,
                rowY,
                1080,
                35,
                Color{ 30, 35, 45, 255 }
            );

            Color rankColor = (i == 0) ? YELLOW : LIGHTGRAY;

            DrawText(
                TextFormat("%d", i + 1),
                130,
                rowY + 9,
                16,
                rankColor
            );

            DrawText(
                record.playerName,
                260,
                rowY + 9,
                16,
                WHITE
            );

            DrawText(
                TextFormat("Stage %d", record.clearedStage),
                560,
                rowY + 9,
                16,
                GREEN
            );

            DrawText(
                TextFormat("%d", record.monstersDefeated),
                860,
                rowY + 9,
                16,
                WHITE
            );
        }
    }

    // 뒤로 가기 버튼
    Rectangle backBtn = {
        (float)(GetScreenWidth() / 2 - 75),
        590,
        150,
        40
    };

    Vector2 mousePos = GetMousePosition();

    bool btnHover = CheckCollisionPointRec(mousePos, backBtn);

    DrawRectangleRec(
        backBtn,
        btnHover ? DARKGRAY : Color{ 60, 65, 75, 255 }
    );

    DrawText(
        "Back",
        (int)backBtn.x + 55,
        (int)backBtn.y + 10,
        20,
        WHITE
    );

    if (btnHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        *backToMain = true;
    }
}

// 4. 게임 화면
void DrawGameScreen(
    const char *playerName,
    int playerExp,
    int requiredExperience,
    int currentStage
)
{
    // 맵 배경 이미지는 처음 한 번만 로드
    static Texture2D mapTexture =
        LoadTexture("assets/background/campus_background.png");

    ClearBackground(DARKGRAY);

    // 비율을 유지한 채 화면을 가득 채우도록 가운데 기준으로 자르기
    const float texRatio = (float)mapTexture.width / (float)mapTexture.height;
    const float winRatio = (float)GetScreenWidth() / (float)GetScreenHeight();

    Rectangle mapSource = {
        0.0f,
        0.0f,
        (float)mapTexture.width,
        (float)mapTexture.height
    };

    if (texRatio > winRatio)
    {
        // 이미지가 더 넓음: 좌우를 잘라냄
        mapSource.width = mapTexture.height * winRatio;
        mapSource.x = (mapTexture.width - mapSource.width) / 2.0f;
    }
    else
    {
        // 이미지가 더 높음: 위아래를 잘라냄
        mapSource.height = mapTexture.width / winRatio;
        mapSource.y = (mapTexture.height - mapSource.height) / 2.0f;
    }

    DrawTexturePro(
        mapTexture,
        mapSource,
        { 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() },
        { 0.0f, 0.0f },
        0.0f,
        WHITE
    );

    // 현재 경험치 범위 제한
    int displayedExp = playerExp;

    if (displayedExp < 0)
    {
        displayedExp = 0;
    }

    // 필요 경험치를 기준으로 경험치 비율 계산
    float expRatio = 0.0f;

    if (requiredExperience > 0)
    {
        if (displayedExp > requiredExperience)
        {
            displayedExp = requiredExperience;
        }

        expRatio = (float)displayedExp / requiredExperience;
    }

    // 플레이어 이름
    DrawText(
        TextFormat(
            "Player: %s",
            playerName[0] != '\0' ? playerName : "Player1"
        ),
        20,
        20,
        18,
        WHITE
    );

    // EXP 표시
    DrawText(
        "EXP",
        GetScreenWidth() / 2 - 280,
        20,
        16,
        WHITE
    );

    // EXP 바 배경
    DrawRectangle(
        GetScreenWidth() / 2 - 250,
        20,
        500,
        20,
        LIGHTGRAY
    );

    // 현재 경험치에 비례하여 초록색 바 표시
    int expBarWidth = (int)(500.0f * expRatio);

    DrawRectangle(
        GetScreenWidth() / 2 - 250,
        20,
        expBarWidth,
        20,
        GREEN
    );

    // 현재 경험치와 다음 레벨업 필요 경험치 표시
    DrawText(
        TextFormat("EXP: %d / %d", playerExp, requiredExperience),
        GetScreenWidth() / 2 + 260,
        20,
        16,
        WHITE
    );

    // Core 모듈에서 스테이지 이름 가져오기
    DrawText(
        TextFormat("Stage: %s", GetStageName(currentStage)),
        GetScreenWidth() / 2 - 120,
        50,
        16,
        YELLOW
    );
}

// 5. 결과 화면
void DrawResultScreen(
    bool isClear,
    bool *backToMain,
    const char *playerName,
    const char *clearedStage,
    int monstersDefeated
)
{
    ClearBackground(Color{ 20, 24, 33, 255 });

    if (isClear)
    {
        DrawText("GAME CLEAR", GetScreenWidth() / 2 - 120, 140, 40, GREEN);
    }
    else
    {
        DrawText("GAME OVER", GetScreenWidth() / 2 - 110, 140, 40, RED);
    }

    DrawRectangle(
        GetScreenWidth() / 2 - 220,
        210,
        440,
        160,
        Color{ 30, 35, 45, 255 }
    );

    DrawRectangleLines(
        GetScreenWidth() / 2 - 220,
        210,
        440,
        160,
        DARKGRAY
    );

    DrawText(
        TextFormat(
            "Player Name: %s",
            playerName[0] != '\0' ? playerName : "Player1"
        ),
        GetScreenWidth() / 2 - 190,
        235,
        18,
        WHITE
    );

    DrawText(
        TextFormat("Cleared Stage: %s", clearedStage),
        GetScreenWidth() / 2 - 190,
        270,
        18,
        LIGHTGRAY
    );

    DrawText(
        TextFormat("Monsters Defeated: %d", monstersDefeated),
        GetScreenWidth() / 2 - 190,
        305,
        18,
        YELLOW
    );

    Rectangle backBtn = { (float)(GetScreenWidth() / 2 - 75), 410, 150, 40 };

    Vector2 mousePos = GetMousePosition();

    bool btnHover = CheckCollisionPointRec(mousePos, backBtn);

    DrawRectangleRec(
        backBtn,
        btnHover ? DARKBLUE : Color{ 30, 100, 200, 255 }
    );

    DrawText("Main Menu", (int)backBtn.x + 30, (int)backBtn.y + 10, 18, WHITE);

    if (btnHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        *backToMain = true;
    }
}