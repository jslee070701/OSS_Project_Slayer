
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

// 새로운 기록 등록 및 정렬
void AddLeaderboardRecord(
    Leaderboard& leaderboard,
    const char* playerName,
    int clearedStage,
    int monstersDefeated
)
{
    if (playerName == nullptr || playerName[0] == '\0')
    {
        return;
    }

    LeaderboardRecord newRecord{};

    std::strncpy(
        newRecord.playerName,
        playerName,
        sizeof(newRecord.playerName) - 1
    );

    newRecord.clearedStage = clearedStage;
    newRecord.monstersDefeated = monstersDefeated;

    // 기록이 가득 차지 않았다면 추가
    if (leaderboard.count < MAX_LEADERBOARD_RECORDS)
    {
        leaderboard.records[leaderboard.count] = newRecord;
        leaderboard.count++;
    }
    // 가득 찬 경우 기존 최하위 기록보다 좋을 때만 추가
    else
    {
        const LeaderboardRecord& lastRecord =
            leaderboard.records[leaderboard.count - 1];

        if (!CompareRecords(newRecord, lastRecord))
        {
            return;
        }

        leaderboard.records[leaderboard.count - 1] = newRecord;
    }

    // 기존 기록 순서를 유지하는 안정 정렬
    for (int i = 1; i < leaderboard.count; i++)
    {
        LeaderboardRecord key = leaderboard.records[i];
        int j = i - 1;

        while (j >= 0 && CompareRecords(key, leaderboard.records[j]))
        {
            leaderboard.records[j + 1] = leaderboard.records[j];
            j--;
        }

        leaderboard.records[j + 1] = key;
    }
}



    std::fclose(file);
    return true;
}
