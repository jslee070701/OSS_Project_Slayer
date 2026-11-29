
#include "data/leaderboard.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

// 리더보드 초기화
void InitLeaderboard(Leaderboard& leaderboard)
{
    leaderboard.count = 0;

    for (int i = 0; i < MAX_LEADERBOARD_RECORDS; i++)
    {
        leaderboard.records[i] = {};
    }
}

// 기록 정렬
static bool CompareRecords(
    const LeaderboardRecord& a,
    const LeaderboardRecord& b
)
{
    // 도달 스테이지가 높은 기록 우선
    if (a.clearedStage != b.clearedStage)
    {
        return a.clearedStage > b.clearedStage;
    }

    // 처치한 몬스터 수가 많은 기록 우선
    if (a.monstersDefeated != b.monstersDefeated)
    {
        return a.monstersDefeated > b.monstersDefeated;
    }

    // 두 조건이 같으면 기존 기록 우선
    return false;
}



    std::fclose(file);
    return true;
}
