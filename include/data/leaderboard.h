
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

// 최대 리더보드 기록 수
constexpr int MAX_LEADERBOARD_RECORDS = 10;

// 리더보드 기록
struct LeaderboardRecord
{
    char playerName[16];
    int clearedStage;
    int monstersDefeated;
};

// 리더보드 데이터
struct Leaderboard
{
    LeaderboardRecord records[MAX_LEADERBOARD_RECORDS];
    int count;
};

// 리더보드 초기화
void InitLeaderboard(Leaderboard& leaderboard);

// 파일에서 기록 불러오기
bool LoadLeaderboard(
    Leaderboard& leaderboard,
    const char* fileName = "leaderboard.csv"
);

// 기록을 파일에 저장하기
bool SaveLeaderboard(
    const Leaderboard& leaderboard,
    const char* fileName = "leaderboard.csv"
);

// 새로운 기록 등록 및 정렬
void AddLeaderboardRecord(
    Leaderboard& leaderboard,
    const char* playerName,
    int clearedStage,
    int monstersDefeated
);

#endif
