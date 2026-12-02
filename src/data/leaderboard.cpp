#include "data/leaderboard.h"


#include <algorithm>
#include <cstdio>
#include <cstring>


// 크로스 플랫폼 파일 열기 (Windows: fopen_s, 그 외: fopen)
static FILE* OpenFile(const char* name, const char* mode)
{
#ifdef _MSC_VER
    FILE* f = nullptr;
    if (fopen_s(&f, name, mode) != 0)
    {
        return nullptr;
    }
    return f;
#else
    return std::fopen(name, mode);
#endif
}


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


// 파일에 기록 저장
bool SaveLeaderboard(
    const Leaderboard& leaderboard,
    const char* fileName
)
{
    FILE* file = OpenFile(fileName, "w");


    if (file == nullptr)
    {
        return false;
    }


    for (int i = 0; i < leaderboard.count; i++)
    {
        const LeaderboardRecord& record = leaderboard.records[i];


        std::fprintf(
            file,
            "%s,%d,%d\n",
            record.playerName,
            record.clearedStage,
            record.monstersDefeated
        );
    }


    std::fclose(file);
    return true;
}


// 파일에서 기록 불러오기
bool LoadLeaderboard(
    Leaderboard& leaderboard,
    const char* fileName
)
{
    InitLeaderboard(leaderboard);


    FILE* file = OpenFile(fileName, "r");


    if (file == nullptr)
    {
        return false;
    }


    char playerName[16];
    int clearedStage;
    int monstersDefeated;


    while (
        leaderboard.count < MAX_LEADERBOARD_RECORDS &&
        std::fscanf(
            file,
            "%15[^,],%d,%d\n",
            playerName,
            &clearedStage,
            &monstersDefeated
        ) == 3
    )
    {
        AddLeaderboardRecord(
            leaderboard,
            playerName,
            clearedStage,
            monstersDefeated
        );
    }


    std::fclose(file);
    return true;
}