#include "monsters/monster.h"
#include <math.h>
#include <float.h>

// 몬스터 이미지 크기 설정
// 이미지 높이 = 충돌 반지름 * 2 * 배율 (충돌 범위는 그대로, 보이는 크기만 변경)
static const float SLEEPY_DRAW_SCALE = 2.2f;
static const float POP_QUIZ_DRAW_SCALE = 2.2f;
static const float TEAM_PROJECT_DRAW_SCALE = 2.2f;
static const float BOSS_DRAW_SCALE = 2.2f;

// 이미지를 중심 기준으로 비율 유지하여 출력
static void DrawMonsterSprite(const Texture2D& texture, Vector2 position, float collisionRadius, float drawScale) {
    const float drawHeight = collisionRadius * 2.0f * drawScale;
    const float drawWidth = drawHeight * ((float)texture.width / (float)texture.height);

    DrawTexturePro(
        texture,
        { 0.0f, 0.0f, (float)texture.width, (float)texture.height },
        { position.x, position.y, drawWidth, drawHeight },
        { drawWidth / 2.0f, drawHeight / 2.0f },
        0.0f,
        WHITE
    );
}

// 화면 밖 4방향 무작위 스폰 좌표 생성
static Vector2 GetRandomSpawnPosition(void) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    int side = GetRandomValue(0, 3);
    Vector2 pos = { 0.0f, 0.0f };


    switch (side) {
        case 0: // 상단
            pos.x = (float)GetRandomValue(0, screenWidth);
            pos.y = -SPAWN_PADDING;
            break;
        case 1: // 하단
            pos.x = (float)GetRandomValue(0, screenWidth);
            pos.y = (float)screenHeight + SPAWN_PADDING;
            break;
        case 2: // 좌측
            pos.x = -SPAWN_PADDING;
            pos.y = (float)GetRandomValue(0, screenHeight);
            break;
        case 3: // 우측
            pos.x = (float)screenWidth + SPAWN_PADDING;
            pos.y = (float)GetRandomValue(0, screenHeight);
            break;
    }
    return pos;
}


static int FindInactiveMonsterSlot(const Monster monsters[]) {
    for (int i = 0; i < MAX_MONSTERS; i++) {
        if (!monsters[i].active) return i;
    }
    return -1;
}


void InitMonsters(Monster monsters[]) {
    for (int i = 0; i < MAX_MONSTERS; i++) {
        monsters[i].active = false;
    }
}


// 졸음이
void SpawnSleepy(Monster monsters[], int currentStage) {
    int idx = FindInactiveMonsterSlot(monsters);
    if (idx == -1) return;


    float bonusHp = (currentStage > 1) ? (float)((currentStage - 1) * STAGE_HP_INCREMENT) : 0.0f;
    float bonusSpeed = (currentStage > 1) ? (float)(currentStage - 1) * STAGE_SPEED_INCREMENT : 0.0f;


    monsters[idx].active = true;
    monsters[idx].type = MONSTER_SLEEPY;
    monsters[idx].position = GetRandomSpawnPosition();
    monsters[idx].maxHp = 40.0f + bonusHp;
    monsters[idx].hp = monsters[idx].maxHp;
    monsters[idx].speed = 80.0f + bonusSpeed;
    monsters[idx].attack = 10.0f;
    monsters[idx].expReward = 10;
    monsters[idx].collisionRadius = SLEEPY_RADIUS;
    monsters[idx].attackCooldown = 0.0f;
}


// 쪽지시험
void SpawnPopQuiz(Monster monsters[], int currentStage) {
    int idx = FindInactiveMonsterSlot(monsters);
    if (idx == -1) return;


    float bonusHp = (currentStage > 1) ? (float)((currentStage - 1) * STAGE_HP_INCREMENT) : 0.0f;
    float bonusSpeed = (currentStage > 1) ? (float)(currentStage - 1) * STAGE_SPEED_INCREMENT : 0.0f;


    monsters[idx].active = true;
    monsters[idx].type = MONSTER_POP_QUIZ;
    monsters[idx].position = GetRandomSpawnPosition();
    monsters[idx].maxHp = 30.0f + bonusHp;
    monsters[idx].hp = monsters[idx].maxHp;
    monsters[idx].speed = 120.0f + bonusSpeed;
    monsters[idx].attack = 10.0f;
    monsters[idx].expReward = 15;
    monsters[idx].collisionRadius = 13.0f;
    monsters[idx].attackCooldown = 0.0f;
}


// 팀프로젝트
void SpawnTeamProject(Monster monsters[], int currentStage) {
    int idx = FindInactiveMonsterSlot(monsters);
    if (idx == -1) return;


    float bonusHp = (currentStage > 1) ? (float)((currentStage - 1) * STAGE_HP_INCREMENT) : 0.0f;
    float bonusSpeed = (currentStage > 1) ? (float)(currentStage - 1) * STAGE_SPEED_INCREMENT : 0.0f;


    monsters[idx].active = true;
    monsters[idx].type = MONSTER_TEAM_PROJECT;
    monsters[idx].position = GetRandomSpawnPosition();
    monsters[idx].maxHp = 100.0f + bonusHp;
    monsters[idx].hp = monsters[idx].maxHp;
    monsters[idx].speed = 60.0f + bonusSpeed;
    monsters[idx].attack = 20.0f;
    monsters[idx].expReward = 40;
    monsters[idx].collisionRadius = 22.0f;
    monsters[idx].attackCooldown = 0.0f;
}


void SpawnRandomMonster(Monster monsters[], int currentStage) {
    int roll = GetRandomValue(1, 100);
    if (roll <= 50) {
        SpawnSleepy(monsters, currentStage);
    } else if (roll <= 80) {
        SpawnPopQuiz(monsters, currentStage);
    } else {
        SpawnTeamProject(monsters, currentStage);
    }
}


void UpdateMonsters(Monster monsters[], Vector2 targetPos, float deltaTime) {
    for (int i = 0; i < MAX_MONSTERS; i++) {
        if (!monsters[i].active) continue;


        if (monsters[i].attackCooldown > 0.0f) {
            monsters[i].attackCooldown -= deltaTime;
        }


        float dx = targetPos.x - monsters[i].position.x;
        float dy = targetPos.y - monsters[i].position.y;
        float dist = sqrtf(dx * dx + dy * dy);


        if (dist > 0.001f) {
            monsters[i].position.x += (dx / dist) * monsters[i].speed * deltaTime;
            monsters[i].position.y += (dy / dist) * monsters[i].speed * deltaTime;
        }
    }
}


void DrawMonsters(const Monster monsters[]) {
    // 몬스터 이미지는 처음 한 번만 로드
    static Texture2D sleepyTexture = LoadTexture("assets/monsters/sleepy.png");
    static Texture2D popQuizTexture = LoadTexture("assets/monsters/pop_quiz.png");
    static Texture2D teamProjectTexture = LoadTexture("assets/monsters/team_project.png");

    for (int i = 0; i < MAX_MONSTERS; i++) {
        if (!monsters[i].active) continue;

        if (monsters[i].type == MONSTER_SLEEPY) {
            DrawMonsterSprite(sleepyTexture, monsters[i].position, monsters[i].collisionRadius, SLEEPY_DRAW_SCALE);
        } else if (monsters[i].type == MONSTER_POP_QUIZ) {
            DrawMonsterSprite(popQuizTexture, monsters[i].position, monsters[i].collisionRadius, POP_QUIZ_DRAW_SCALE);
        } else if (monsters[i].type == MONSTER_TEAM_PROJECT) {
            DrawMonsterSprite(teamProjectTexture, monsters[i].position, monsters[i].collisionRadius, TEAM_PROJECT_DRAW_SCALE);
        } else {
            DrawCircleV(monsters[i].position, monsters[i].collisionRadius, GRAY);
        }
    }
}


MonsterHitResult DamageMonster(Monster* monster, float damage) {
    MonsterHitResult result = { false, false, 0, { 0.0f, 0.0f }, false, MONSTER_SLEEPY, BOSS_MIDTERM };
    if (monster == NULL || !monster->active) return result;


    result.hit = true;
    result.position = monster->position;
    result.isBoss = false;
    result.monsterType = monster->type; // 2) 피격된 일반 몬스터 종류 저장 (추가)


    monster->hp -= damage;


    if (monster->hp <= 0.0f) {
        monster->hp = 0.0f;
        monster->active = false;
        result.killed = true;
        result.expReward = monster->expReward;
    }


    return result;
}


// 보스 구현


void InitBoss(Boss* boss) {
    if (boss == NULL) return;
    boss->active = false;
}
// 보스 중간고사
void SpawnMidtermBoss(Boss* boss) {
   if (boss == NULL || boss->active) return; 


    boss->active = true;
    boss->type = BOSS_MIDTERM;
    boss->position = GetRandomSpawnPosition();
    boss->maxHp = 1000.0f;
    boss->hp = boss->maxHp;
    boss->speed = 80.0f;
    boss->attack = 50.0f;
    boss->expReward = 300;
    boss->collisionRadius = SLEEPY_RADIUS * 2.0f; // 30.0f
    boss->attackCooldown = 0.0f;
}
// 보스 기말고사
void SpawnFinalBoss(Boss* boss) {
    if (boss == NULL || boss->active) return;


    boss->active = true;
    boss->type = BOSS_FINAL;
    boss->position = GetRandomSpawnPosition();
    boss->maxHp = 1500.0f;
    boss->hp = boss->maxHp;
    boss->speed = 80.0f;
    boss->attack = 50.0f;
    boss->expReward = 1000;
    boss->collisionRadius = SLEEPY_RADIUS * 3.0f; // 45.0f
    boss->attackCooldown = 0.0f;
}


void UpdateBoss(Boss* boss, Vector2 targetPos, float deltaTime) {
    if (boss == NULL || !boss->active) return;


    if (boss->attackCooldown > 0.0f) {
        boss->attackCooldown -= deltaTime;
    }


    float dx = targetPos.x - boss->position.x;
    float dy = targetPos.y - boss->position.y;
    float dist = sqrtf(dx * dx + dy * dy);


    if (dist > 0.001f) {
        boss->position.x += (dx / dist) * boss->speed * deltaTime;
        boss->position.y += (dy / dist) * boss->speed * deltaTime;
    }
}


void DrawBoss(const Boss* boss) {
    if (boss == NULL || !boss->active) return;

    // 보스 이미지는 처음 한 번만 로드
    static Texture2D midtermBossTexture = LoadTexture("assets/monsters/midterm_boss.png");
    static Texture2D finalBossTexture = LoadTexture("assets/monsters/final_boss.png");

    const Texture2D& bossTexture =
        (boss->type == BOSS_MIDTERM) ? midtermBossTexture : finalBossTexture;

    DrawMonsterSprite(bossTexture, boss->position, boss->collisionRadius, BOSS_DRAW_SCALE);
}


// 화면 상단 중앙 보스 HP 바 렌더링
void DrawBossHpBar(const Boss* boss, int screenWidth) {
    if (boss == NULL || !boss->active) return;


    int barWidth = 460;
    int barHeight = 22;
    int barX = (screenWidth - barWidth) / 2;
    int barY = 95; // 상단 HUD 아래 여백


    float ratio = (boss->maxHp > 0.0f) ? (boss->hp / boss->maxHp) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;


    const char* title = (boss->type == BOSS_MIDTERM) ? "BOSS: MIDTERM EXAM" : "BOSS: FINAL EXAM";


    DrawText(title, barX, barY - 22, 18, RED);
    DrawRectangle(barX, barY, barWidth, barHeight, DARKGRAY);
    DrawRectangle(barX, barY, (int)(barWidth * ratio), barHeight, RED);
    DrawRectangleLines(barX, barY, barWidth, barHeight, WHITE);


    DrawText(TextFormat("%.0f / %.0f", boss->hp, boss->maxHp), barX + barWidth / 2 - 45, barY + 3, 16, WHITE);
}


MonsterHitResult DamageBoss(Boss* boss, float damage) {
    MonsterHitResult result = { false, false, 0, { 0.0f, 0.0f }, true, MONSTER_SLEEPY, BOSS_MIDTERM };
    if (boss == NULL || !boss->active) return result;
    
    result.hit = true;
    result.position = boss->position;
    result.isBoss = true;
    result.bossType = boss->type;


    boss->hp -= damage;
    if (boss->hp <= 0.0f) {
        boss->hp = 0.0f;
        boss->active = false;
        result.killed = true;
        result.expReward = boss->expReward;
    }


    return result;
}


// 최단 거리 몬스터 탐색


bool FindNearestMonsterPosition(const Monster monsters[], const Boss* boss, Vector2 origin, Vector2* outTargetPos) {
    if (outTargetPos == NULL) return false;


    float minDistSq = FLT_MAX;
    bool found = false;


    // 일반 몬스터 25마리 탐색
    if (monsters != NULL) {
        for (int i = 0; i < MAX_MONSTERS; i++) {
            if (!monsters[i].active) continue;


            float dx = monsters[i].position.x - origin.x;
            float dy = monsters[i].position.y - origin.y;
            float distSq = dx * dx + dy * dy;


            if (distSq < minDistSq) {
                minDistSq = distSq;
                *outTargetPos = monsters[i].position;
                found = true;
            }
        }
    }


    // 보스도 활성화되어 있으면 거리 비교에 포함
    if (boss != NULL && boss->active) {
        float dx = boss->position.x - origin.x;
        float dy = boss->position.y - origin.y;
        float distSq = dx * dx + dy * dy;


        if (distSq < minDistSq) {
            minDistSq = distSq;
            *outTargetPos = boss->position;
            found = true;
        }
    }


    return found;
}