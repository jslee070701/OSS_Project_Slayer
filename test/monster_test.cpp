#include "raylib.h"
#include "monsters/monster.h"
#include "monsters/combat.h"
#include "core/core.h"
#include <math.h>
#include <stdio.h>

#define MAX_TEST_PROJECTILES 30

typedef struct {
    bool active;
    Vector2 position;
    Vector2 velocity;
    float radius;
    float damage;
} TestProjectile;

static int CountActiveNormalMonsters(const Monster monsters[]) {
    int count = 0;
    for (int i = 0; i < MAX_MONSTERS; i++) {
        if (monsters[i].active) count++;
    }
    return count;
}

int main(void) {
    const int screenWidth = 1000;
    const int screenHeight = 700;
    InitWindow(screenWidth, screenHeight, "Monster & Boss Stage Integration Test");
    SetTargetFPS(60);

    Monster monsters[MAX_MONSTERS];
    Boss boss;
    InitMonsters(monsters);
    InitBoss(&boss);

    TestProjectile projectiles[MAX_TEST_PROJECTILES] = { 0 };

    Vector2 playerPos = { screenWidth / 2.0f, screenHeight / 2.0f };
    float playerRadius = 18.0f;
    float playerHp = 500.0f;
    float playerSpeed = 200.0f;

    GameProgress progress{};
    bool bossSpawned = false; // App과 동일한 스테이지 내 보스 재생성 방지 플래그
    int totalExp = 0;
    int killCount = 0;
    float spawnTimer = 0.0f;
    char lastEventLog[180] = "Controls: [WASD] Move | [Click] Auto-Aim | [E] Stage+ | [1] Midterm | [2] Final | [K] Hit Boss";

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // 1. 플레이어 이동 (WASD)
        if (IsKeyDown(KEY_W)) playerPos.y -= playerSpeed * dt;
        if (IsKeyDown(KEY_S)) playerPos.y += playerSpeed * dt;
        if (IsKeyDown(KEY_A)) playerPos.x -= playerSpeed * dt;
        if (IsKeyDown(KEY_D)) playerPos.x += playerSpeed * dt;

        // 2. 스테이지 진행 테스트 ([E] 키 -> 6스테이지, 12스테이지 진입 테스트)
        if (IsKeyPressed(KEY_E)) {
            if (AdvanceStage(progress)) {
                bossSpawned = false;
                spawnTimer = 0.0f;
                snprintf(lastEventLog, sizeof(lastEventLog), "[STAGE UP] Stage %d (%s) - BossStage=%s",
                         progress.currentStage, GetStageName(progress.currentStage),
                         IsBossStage(progress.currentStage) ? "TRUE" : "FALSE");
            } else {
                snprintf(lastEventLog, sizeof(lastEventLog), "[STAGE MAX] Already at Stage %d (%s)",
                         progress.currentStage, GetStageName(progress.currentStage));
            }
        }

        // 3. 수동 보스 생성 및 중복 생성 방지 테스트 ([1]: 중간고사, [2]: 기말고사)
        if (IsKeyPressed(KEY_ONE)) {
            bool wasActive = boss.active;
            SpawnMidtermBoss(&boss);
            if (wasActive) {
                snprintf(lastEventLog, sizeof(lastEventLog), "[DUPLICATE BLOCKED] Boss already active! (HP: %.0f)", boss.hp);
            } else {
                bossSpawned = true;
                snprintf(lastEventLog, sizeof(lastEventLog), "[MANUAL SPAWN] Midterm Boss spawned! (HP: %.0f)", boss.hp);
            }
        }
        if (IsKeyPressed(KEY_TWO)) {
            bool wasActive = boss.active;
            SpawnFinalBoss(&boss);
            if (wasActive) {
                snprintf(lastEventLog, sizeof(lastEventLog), "[DUPLICATE BLOCKED] Boss already active! (HP: %.0f)", boss.hp);
            } else {
                bossSpawned = true;
                snprintf(lastEventLog, sizeof(lastEventLog), "[MANUAL SPAWN] Final Boss spawned! (HP: %.0f)", boss.hp);
            }
        }

        // 4. App과 동일한 6/12스테이지 자동 보스 출현 및 일반 몬스터 생성 차단 로직
        if (IsBossStage(progress.currentStage)) {
            spawnTimer = 0.0f; // 보스 스테이지에서는 일반 몬스터 스폰 차단
            if (!bossSpawned) {
                if (progress.currentStage == 6) {
                    SpawnMidtermBoss(&boss);
                    snprintf(lastEventLog, sizeof(lastEventLog), "[STAGE 6 BOSS] Midterm Boss appeared! Normal monster spawn blocked.");
                } else if (progress.currentStage == 12) {
                    SpawnFinalBoss(&boss);
                    snprintf(lastEventLog, sizeof(lastEventLog), "[STAGE 12 BOSS] Final Boss appeared! Normal monster spawn blocked.");
                }
                bossSpawned = boss.active;
            }
        } else {
            // 일반 스테이지에서는 일반 몬스터 3종 주기적 스폰
            spawnTimer += dt;
            if (spawnTimer >= SPAWN_INTERVAL) {
                spawnTimer = 0.0f;
                SpawnRandomMonster(monsters, progress.currentStage);
            }
        }

        // 5. 보스 피격/처치 및 재생성 방지 검증 ([K] 키: 보스에게 1000 대미지)
        if (IsKeyPressed(KEY_K) && boss.active) {
            MonsterHitResult res = DamageBoss(&boss, 1000.0f);
            if (res.killed) {
                totalExp += res.expReward;
                killCount++;
                snprintf(lastEventLog, sizeof(lastEventLog),
                         "[BOSS KILLED] Type=%s, EXP=+%d (Respawn Blocked: bossSpawned=TRUE)",
                         (res.bossType == BOSS_MIDTERM) ? "MIDTERM" : "FINAL", res.expReward);
            } else {
                snprintf(lastEventLog, sizeof(lastEventLog), "[BOSS HIT] Remaining HP: %.0f / %.0f", boss.hp, boss.maxHp);
            }
        }

        // 6. 최단 거리 몬스터 탐색 + 투사체 발사 (마우스 좌클릭)
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 targetPos = GetMousePosition();
            FindNearestMonsterPosition(monsters, &boss, playerPos, &targetPos);

            float dx = targetPos.x - playerPos.x;
            float dy = targetPos.y - playerPos.y;
            float dist = sqrtf(dx * dx + dy * dy);

            if (dist > 0.001f) {
                for (int i = 0; i < MAX_TEST_PROJECTILES; i++) {
                    if (!projectiles[i].active) {
                        projectiles[i].active = true;
                        projectiles[i].position = playerPos;
                        projectiles[i].velocity.x = (dx / dist) * 450.0f;
                        projectiles[i].velocity.y = (dy / dist) * 450.0f;
                        projectiles[i].radius = 6.0f;
                        projectiles[i].damage = 40.0f;
                        break;
                    }
                }
            }
        }

        // 7. 일반 몬스터 및 보스 이동 업데이트
        UpdateMonsters(monsters, playerPos, dt);
        UpdateBoss(&boss, playerPos, dt);

        // 8. 플레이어 vs 일반 몬스터 + 보스 접촉 충돌 피해 처리
        float takenDamage = ResolvePlayerMonsterCombat(monsters, &boss, playerPos, playerRadius);
        if (takenDamage > 0.0f) {
            playerHp -= takenDamage;
            snprintf(lastEventLog, sizeof(lastEventLog), "[PLAYER HIT] Took %.0f damage! (HP: %.0f)", takenDamage, playerHp);
        }

        // 9. 투사체 충돌 판정 및 사망 여부/종류 전달 확인
        for (int i = 0; i < MAX_TEST_PROJECTILES; i++) {
            if (!projectiles[i].active) continue;

            projectiles[i].position.x += projectiles[i].velocity.x * dt;
            projectiles[i].position.y += projectiles[i].velocity.y * dt;

            if (projectiles[i].position.x < -50 || projectiles[i].position.x > screenWidth + 50 ||
                projectiles[i].position.y < -50 || projectiles[i].position.y > screenHeight + 50) {
                projectiles[i].active = false;
                continue;
            }

            MonsterHitResult hitRes = ResolveProjectileMonsterCombat(
                monsters, &boss, projectiles[i].position, projectiles[i].radius, projectiles[i].damage
            );

            if (hitRes.hit) {
                projectiles[i].active = false;
                if (hitRes.killed) {
                    totalExp += hitRes.expReward;
                    killCount++;

                    if (hitRes.isBoss) {
                        snprintf(lastEventLog, sizeof(lastEventLog), "[BOSS KILLED] Type=%s, EXP=+%d (No Respawn)",
                                 (hitRes.bossType == BOSS_MIDTERM) ? "MIDTERM" : "FINAL", hitRes.expReward);
                    } else {
                        const char* typeName = "UNKNOWN";
                        if (hitRes.monsterType == MONSTER_SLEEPY) typeName = "SLEEPY";
                        else if (hitRes.monsterType == MONSTER_POP_QUIZ) typeName = "POP_QUIZ";
                        else if (hitRes.monsterType == MONSTER_TEAM_PROJECT) typeName = "TEAM_PROJECT";

                        snprintf(lastEventLog, sizeof(lastEventLog), "[MONSTER KILLED] Type=%s, EXP=+%d",
                                 typeName, hitRes.expReward);
                    }
                }
            }
        }

        // 10. 화면 렌더링
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawMonsters(monsters);
        DrawBoss(&boss);
        DrawBossHpBar(&boss, screenWidth);

        DrawCircleV(playerPos, playerRadius, BLUE);

        for (int i = 0; i < MAX_TEST_PROJECTILES; i++) {
            if (projectiles[i].active) {
                DrawCircleV(projectiles[i].position, projectiles[i].radius, DARKGREEN);
            }
        }

        DrawText(TextFormat("Stage: %d (%s) | Normal Monsters: %d | Boss Active: %s",
                            progress.currentStage, GetStageName(progress.currentStage),
                            CountActiveNormalMonsters(monsters), boss.active ? "YES" : "NO"),
                 20, 15, 18, BLACK);
        DrawText(TextFormat("Player HP: %.0f | EXP: %d | Kills: %d | BossSpawnedLock: %s",
                            playerHp, totalExp, killCount, bossSpawned ? "TRUE" : "FALSE"),
                 20, 40, 18, DARKGRAY);
        DrawText(lastEventLog, 20, screenHeight - 35, 18, DARKBLUE);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}