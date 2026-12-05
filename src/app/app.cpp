#include "app/app.h"

#include "screens/ui_screen.h"

#include "monsters/combat.h"

#include <cmath>

// 리더보드 결과 등록 함수 선언
static void RegisterLeaderboardResult(App& app);

// 펜 자동 공격 설정
static constexpr float PEN_ATTACK_INTERVAL = 1.0f;
static constexpr float PEN_BASE_DAMAGE = 50.0f;
static constexpr float PEN_PROJECTILE_SPEED = 450.0f;
static constexpr float PEN_PROJECTILE_RADIUS = 6.0f;

// 펜 이미지 설정
static constexpr float PEN_SPRITE_OFFSET =-135.0f;
static constexpr float PEN_DRAW_SCALE = 10.0f;

// 활성화된 일반 몬스터 수 계산
static int CountActiveMonsters(const Monster monsters[])
{
    int count = 0;

    for (int i = 0; i < MAX_MONSTERS; ++i)
    {
        if (monsters[i].active)
        {
            count++;
        }
    }

    return count;
}

// 레벨업 후 스테이지 진행 및 보상 처리
static void HandleLevelUp(App& app)
{
    // 일반 스테이지에서만 레벨업으로 다음 스테이지 진행
    if (!IsBossStage(app.progress.currentStage))
    {
        AdvanceStage(app.progress);
    }

    // 레벨업 보상 지급
    passive_items::LevelUpReward reward =
        passive_items::OnLevelUp(
            app.inventory,
            app.player.hp,
            app.player.level
        );

    // 보상 획득 문구 설정
    passive_items::ShowRewardMessage(
        app.rewardMessage,
        reward
    );
}

// 보스 처치 후 스테이지 진행
static void HandleBossDefeat(App& app, const MonsterHitResult& hitResult)
{
    if (!hitResult.isBoss)
        return;

    // 중간고사 보스 처치
    if (
        hitResult.bossType == BOSS_MIDTERM &&
        app.progress.currentStage == 6
    )
    {
        if (AdvanceStage(app.progress))
        {
            app.bossSpawned = false;
            app.spawnTimer = 0.0f;
        }
    }
    // 기말고사 보스 처치
    else if (
        hitResult.bossType == BOSS_FINAL &&
        app.progress.currentStage == 12
    )
    {
        SetGameClear(app.progress);

        if (app.progress.gameState == GameState::GAME_CLEAR)
        {
            // 리더보드에 게임 클리어 결과 등록
            RegisterLeaderboardResult(app);

            app.backToMain = false;
            app.currentScreen = APP_SCREEN_RESULT;
        }
    }
}

// 몬스터 처치 결과 처리
static void HandleDefeatedTarget(
    App& app,
    const MonsterHitResult& hitResult
)
{
    if (!hitResult.killed)
        return;

    // 처치 수 증가
    app.defeatedCount++;

    // 경험치 계산
    float gainedExp = passive_items::CalculateExperience(
        static_cast<float>(hitResult.expReward),
        app.inventory
    );

    int expAmount = static_cast<int>(gainedExp + 0.5f);

    // 경험치 획득 및 레벨업
    if (GainExperience(app.player, expAmount))
    {
        HandleLevelUp(app);
    }

    // 적 사망 위치에 학식 드롭 시도
    passive_items::OnEnemyDefeated(
        app.meals,
        hitResult.position
    );

    // 보스 처치에 따른 스테이지 처리
    HandleBossDefeat(app, hitResult);
}

// 게임 시작 시 상태 초기화
static void ResetGame(App& app)
{
    app.player = CreatePlayer({
        app.screenWidth / 2.0f,
        app.screenHeight / 2.0f
    });

    // Core 모듈의 게임 진행 상태 초기화
    app.progress = GameProgress{};

   app.defeatedCount = 0;
   app.isResultSaved = false;
   
   app.spawnTimer = 0.0f;
   app.attackTimer = 0.0f;

    // 보스 관련 상태 초기화
    app.boss = Boss{};
    InitBoss(&app.boss);
    app.bossSpawned = false;

    // 패시브 아이템 관련 데이터 초기화
    app.inventory = passive_items::Inventory{};
    app.meals = passive_items::MealDropSystem{};
    app.rewardMessage = passive_items::RewardMessage{};

    // 투사체 초기화
    for (int i = 0; i < MAX_PROJECTILES; ++i)
    {
        app.projectiles[i] = AppProjectile{};
    }

    // 일반 몬스터 초기화
    InitMonsters(app.monsters);
}

// 게임 결과를 리더보드에 등록
static void RegisterLeaderboardResult(App& app)
{
    // 이미 저장된 결과라면 중복 등록 방지
    if (app.isResultSaved)
    {
        return;
    }

    AddLeaderboardRecord(
        app.leaderboard,
        app.playerName,
        app.progress.currentStage,
        app.defeatedCount
    );

    // 리더보드 파일에 저장
    SaveLeaderboard(app.leaderboard);

    app.isResultSaved = true;
}

// App 초기화
void InitApp(App& app, int screenWidth, int screenHeight)
{
    app = App{};

    app.screenWidth = screenWidth;
    app.screenHeight = screenHeight;
    app.currentScreen = APP_SCREEN_NAME_INPUT;
    app.playerName[0] = '\0';
    app.isInputComplete = false;
    app.selectedMenu = 0;
    app.backToMain = false;

    ResetGame(app);

    // 기존 리더보드 기록 불러오기
    InitLeaderboard(app.leaderboard);
    LoadLeaderboard(app.leaderboard);
}

// 메인 메뉴 선택 처리
static void UpdateMainMenu(App& app)
{
    if (app.selectedMenu == 1)
    {
        ResetGame(app);
        app.currentScreen = APP_SCREEN_GAME;
        app.selectedMenu = 0;
    }
    else if (app.selectedMenu == 2)
    {
        app.currentScreen = APP_SCREEN_LEADERBOARD;
        app.backToMain = false;
        app.selectedMenu = 0;
    }
    else if (app.selectedMenu == 3)
    {
        app.shouldExit = true;
        app.selectedMenu = 0;
    }
}

// 펜 자동 투사체 생성
static void SpawnProjectile(App& app, float deltaTime)
{
    // 자동 공격 시간 누적
    app.attackTimer += deltaTime;

    // 공격 간격이 지나지 않았다면 대기
    if (app.attackTimer < PEN_ATTACK_INTERVAL)
        return;

    // 이번 공격 주기 초기화
    app.attackTimer = 0.0f;

    // 가장 가까운 몬스터 또는 보스 위치 탐색
    Vector2 targetPosition{ 0.0f, 0.0f };

    bool hasTarget = FindNearestMonsterPosition(
        app.monsters,
        &app.boss,
        app.player.position,
        &targetPosition
    );

    // 공격 대상이 없으면 발사하지 않음
    if (!hasTarget)
        return;

    // 플레이어에서 대상까지의 방향 계산
    float dx = targetPosition.x - app.player.position.x;
    float dy = targetPosition.y - app.player.position.y;

    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance <= 0.001f)
        return;

    // 사용 가능한 투사체 슬롯 탐색
    for (int i = 0; i < MAX_PROJECTILES; ++i)
    {
        if (!app.projectiles[i].active)
        {
            // 형광펜 효과를 포함한 최종 공격력 계산
            float damage = passive_items::CalculateDamage(
                PEN_BASE_DAMAGE,
                app.inventory
            );

            // 투사체 생성
            app.projectiles[i].position = app.player.position;

            app.projectiles[i].velocity = {
                (dx / distance) * PEN_PROJECTILE_SPEED,
                (dy / distance) * PEN_PROJECTILE_SPEED
            };

            app.projectiles[i].radius = PEN_PROJECTILE_RADIUS;
            app.projectiles[i].damage = damage;
            app.projectiles[i].active = true;

            break;
        }
    }
}

// 투사체 업데이트 및 몬스터 공격
static void UpdateProjectiles(App& app, float deltaTime)
{
    for (int i = 0; i < MAX_PROJECTILES; ++i)
    {
        AppProjectile& projectile = app.projectiles[i];

        if (!projectile.active)
            continue;

        projectile.position.x += projectile.velocity.x * deltaTime;
        projectile.position.y += projectile.velocity.y * deltaTime;

        // 화면 밖으로 나간 투사체 제거
        if (
            projectile.position.x < 0 ||
            projectile.position.x > app.screenWidth ||
            projectile.position.y < 0 ||
            projectile.position.y > app.screenHeight
        )
        {
            projectile.active = false;
            continue;
        }

        // 일반 몬스터 및 보스 충돌 처리
        MonsterHitResult hitResult = ResolveProjectileMonsterCombat(
            app.monsters,
            &app.boss,
            projectile.position,
            projectile.radius,
            projectile.damage
        );

        if (hitResult.hit)
        {
            projectile.active = false;

            if (hitResult.killed)
            {
                HandleDefeatedTarget(app, hitResult);

                // GAME CLEAR가 발생하면 투사체 업데이트 종료
                if (app.currentScreen != APP_SCREEN_GAME)
                    return;
            }
        }
    }
}

// 디버그: 플레이어 레벨업
#ifdef _DEBUG

static void DebugLevelUp(App& app)
{
    int requiredExp =
        app.player.requiredExperience - app.player.experience;

    if (requiredExp <= 0)
        return;

    // 다음 레벨에 필요한 경험치를 획득
    if (GainExperience(app.player, requiredExp))
    {
        HandleLevelUp(app);
    }
}

// 디버그: 모든 활성 몬스터 및 보스 처치
static void DebugKillAllMonsters(App& app)
{
    // 일반 몬스터 처치
    for (int i = 0; i < MAX_MONSTERS; ++i)
    {
        if (!app.monsters[i].active)
            continue;

        MonsterHitResult result = DamageMonster(
            &app.monsters[i],
            app.monsters[i].hp
        );

        HandleDefeatedTarget(app, result);

        // 최종 보스 처치로 게임이 종료되면 중단
        if (app.currentScreen != APP_SCREEN_GAME)
            break;
    }

    // 결과 화면으로 이동하지 않은 경우 보스도 처치
    if (
        app.currentScreen == APP_SCREEN_GAME &&
        app.boss.active
    )
    {
        MonsterHitResult result = DamageBoss(
            &app.boss,
            app.boss.hp
        );

        HandleDefeatedTarget(app, result);
    }

    // 남아 있는 투사체 제거
    for (int i = 0; i < MAX_PROJECTILES; ++i)
    {
        app.projectiles[i].active = false;
    }
}

// 디버그 키 입력
static void UpdateDebugControls(App& app)
{
    // F1: 플레이어 레벨업
    if (IsKeyPressed(KEY_F1))
    {
        DebugLevelUp(app);
    }

    // F2: 모든 몬스터 처치
    if (IsKeyPressed(KEY_F2))
    {
        DebugKillAllMonsters(app);
    }
}

#endif

// 게임 진행 업데이트
static void UpdateGame(App& app, float deltaTime)
{
    // 보상 문구 표시 시간 갱신
    passive_items::UpdateRewardMessage(
        app.rewardMessage,
        deltaTime
    );

    // 플레이어 이동 및 커피 효과 적용
    UpdatePlayer(
        app.player,
        deltaTime,
        app.screenWidth,
        app.screenHeight,
        passive_items::GetSpeedMultiplier(app.inventory)
    );

    // 현재 스테이지에 따른 몬스터 생성 처리
    if (IsBossStage(app.progress.currentStage))
    {
        // 보스 스테이지에서는 일반 몬스터 생성 중단
        app.spawnTimer = 0.0f;

        // 해당 스테이지의 보스가 아직 생성되지 않은 경우
        if (!app.bossSpawned)
        {
            if (app.progress.currentStage == 6)
            {
                SpawnMidtermBoss(&app.boss);
            }
            else if (app.progress.currentStage == 12)
            {
                SpawnFinalBoss(&app.boss);
            }

            // 실제 보스가 활성화된 경우 생성 완료 처리
            app.bossSpawned = app.boss.active;
        }
    }
    else
    {
        // 일반 스테이지에서는 기존 방식으로 몬스터 생성
        app.spawnTimer += deltaTime;

        if (app.spawnTimer >= SPAWN_INTERVAL)
        {
            SpawnRandomMonster(
                app.monsters,
                app.progress.currentStage
            );

            app.spawnTimer -= SPAWN_INTERVAL;
        }
    }

    // 일반 몬스터 이동
    UpdateMonsters(
        app.monsters,
        app.player.position,
        deltaTime
    );

    // 보스 이동
    UpdateBoss(
        &app.boss,
        app.player.position,
        deltaTime
    );

    // 플레이어 충돌 반지름은 기존 반지름의 80% 적용
    float playerCollisionRadius = app.player.radius * 0.8f;

    // 플레이어와 일반 몬스터 및 보스의 충돌
    float damageTaken = ResolvePlayerMonsterCombat(
        app.monsters,
        &app.boss,
        app.player.position,
        playerCollisionRadius
    );

    // 체력 감소 및 사망 처리
    DamagePlayer(app.player, damageTaken);

    // 플레이어 사망 시 게임 오버 처리
    if (!app.player.isAlive)
    {
        SetGameOver(app.progress);

        // 리더보드에 게임 결과 등록
        RegisterLeaderboardResult(app);

        app.backToMain = false;
        app.currentScreen = APP_SCREEN_RESULT;

        return;
    }

    // Debug 빌드에서만 디버그 키 사용
#ifdef _DEBUG
    UpdateDebugControls(app);

    // 디버그 키로 GAME CLEAR가 발생한 경우
    if (app.currentScreen != APP_SCREEN_GAME)
        return;
#endif

    // 펜 자동 공격
    SpawnProjectile(app, deltaTime);

    // 투사체 이동 및 공격
    UpdateProjectiles(app, deltaTime);

    // 게임 클리어 또는 결과 화면으로 이동한 경우
    if (app.currentScreen != APP_SCREEN_GAME)
    {
        return;
    }

    // 학식 획득 및 HP 회복
    passive_items::CollectMeals(
        app.meals,
        app.player.position,
        app.player.radius,
        app.player.hp
    );
}

// App 업데이트
void UpdateApp(
    App& app,
    float deltaTime,
    int screenWidth,
    int screenHeight
)
{
    (void)screenWidth;
    (void)screenHeight;

    switch (app.currentScreen)
    {
        case APP_SCREEN_NAME_INPUT:
            if (app.isInputComplete)
            {
                app.currentScreen = APP_SCREEN_MAIN_MENU;
                app.selectedMenu = 0;
            }
            break;

        case APP_SCREEN_MAIN_MENU:
            UpdateMainMenu(app);
            break;

        case APP_SCREEN_LEADERBOARD:
            if (app.backToMain)
            {
                app.backToMain = false;
                app.currentScreen = APP_SCREEN_MAIN_MENU;
            }
            break;

        case APP_SCREEN_GAME:
            UpdateGame(app, deltaTime);
            break;

        case APP_SCREEN_RESULT:
            if (app.backToMain)
            {
                app.backToMain = false;
                app.currentScreen = APP_SCREEN_MAIN_MENU;
            }
            break;
    }
}

// 게임 오브젝트 출력
static void DrawGameObjects(const App& app)
{
    // 펜 이미지는 처음 한 번만 로드
    static Texture2D penTexture = LoadTexture("assets/items/pen.png");

    // 학식 출력
    passive_items::DrawMeals(app.meals);

    // 일반 몬스터 출력
    DrawMonsters(app.monsters);

    // 보스 출력 및 HP 바
    DrawBoss(&app.boss);
    DrawBossHpBar(&app.boss, app.screenWidth);

    // 투사체 출력 (펜 이미지, 이동 방향으로 회전)
    for (int i = 0; i < MAX_PROJECTILES; ++i)
    {
        const AppProjectile& projectile = app.projectiles[i];

        if (!projectile.active)
            continue;

        const float angle =
            std::atan2(projectile.velocity.y, projectile.velocity.x) * RAD2DEG;

        const float penHeight = projectile.radius * PEN_DRAW_SCALE;
        const float penWidth = penHeight *
            ((float)penTexture.width / (float)penTexture.height);

        DrawTexturePro(
            penTexture,
            { 0.0f, 0.0f, (float)penTexture.width, (float)penTexture.height },
            { projectile.position.x, projectile.position.y, penWidth, penHeight },
            { penWidth / 2.0f, penHeight / 2.0f },
            angle + PEN_SPRITE_OFFSET,
            WHITE
        );
    }

    // 플레이어 출력
    DrawPlayer(app.player);

    // 플레이어 HP 바
    float hpRatio = 0.0f;

    if (app.player.maxHp > 0.0f)
    {
        hpRatio = app.player.hp / app.player.maxHp;
    }

    if (hpRatio < 0.0f) hpRatio = 0.0f;
    if (hpRatio > 1.0f) hpRatio = 1.0f;

    float hpBarWidth = 50.0f;
    float hpBarHeight = 6.0f;

    DrawRectangle(
        (int)(app.player.position.x - hpBarWidth / 2),
        (int)(app.player.position.y + app.player.radius + 6),
        (int)hpBarWidth,
        (int)hpBarHeight,
        WHITE
    );

    DrawRectangle(
        (int)(app.player.position.x - hpBarWidth / 2),
        (int)(app.player.position.y + app.player.radius + 6),
        (int)(hpBarWidth * hpRatio),
        (int)hpBarHeight,
        RED
    );

    // 게임 정보 출력
    DrawText(
        TextFormat(
            "HP: %.0f | Stage: %d | Killed: %d",
            app.player.hp,
            app.progress.currentStage,
            app.defeatedCount
        ),
        20,
        80,
        18,
        WHITE
    );

    DrawText(
        TextFormat(
            "Active Monsters: %d",
            CountActiveMonsters(app.monsters)
        ),
        20,
        105,
        18,
        YELLOW
    );
}

// App 화면 출력
void DrawApp(App& app)
{
    switch (app.currentScreen)
    {
        case APP_SCREEN_NAME_INPUT:
            DrawNameInputScreen(
                app.playerName,
                11,
                &app.isInputComplete
            );
            break;

        case APP_SCREEN_MAIN_MENU:
            DrawMainScreen(
                &app.selectedMenu,
                app.playerName
            );
            break;

        case APP_SCREEN_LEADERBOARD:
            DrawLeaderboardScreen(
                &app.backToMain,
                app.leaderboard
            );
            break;

        case APP_SCREEN_GAME:
            // UI 함수에서 배경을 먼저 출력
            DrawGameScreen(
                app.playerName,
                app.player.experience,
                app.player.requiredExperience,
                app.progress.currentStage
            );

            // 게임 오브젝트 출력
            DrawGameObjects(app);

            // 보상 획득 문구 출력
            passive_items::DrawRewardMessage(
                app.rewardMessage,
                app.screenWidth,
                app.screenHeight
            );

            break;

        case APP_SCREEN_RESULT:
        {
            // Core 모듈의 게임 상태를 결과 화면에 전달
            bool isClear =
                app.progress.gameState == GameState::GAME_CLEAR;

            DrawResultScreen(
                isClear,
                &app.backToMain,
                app.playerName,
                TextFormat(
                    "Stage %d",
                    app.progress.currentStage
                ),
                app.defeatedCount
            );

            break;
        }
    }
}

// App 종료 및 정리
void ShutdownApp(App& app)
{
    (void)app;
}