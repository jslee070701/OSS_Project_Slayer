// Core 모듈 헤더 포함
#include "core/core.h"

// 스테이지 번호에 해당하는 이름 반환
const char* GetStageName(int stageNumber)
{
    // 스테이지 번호에 따라 이름 반환
    switch (stageNumber)
    {
    case 1:  return "5 Weeks Before Midterms";
    case 2:  return "4 Weeks Before Midterms";
    case 3:  return "3 Weeks Before Midterms";
    case 4:  return "2 Weeks Before Midterms";
    case 5:  return "1 Week Before Midterms";
    case 6:  return "Midterm Exam Day";

    case 7:  return "5 Weeks Before Finals";
    case 8:  return "4 Weeks Before Finals";
    case 9:  return "3 Weeks Before Finals";
    case 10: return "2 Weeks Before Finals";
    case 11: return "1 Week Before Finals";
    case 12: return "Final Exam Day";

    // 유효하지 않은 스테이지 번호 처리
    default:
        return "Invalid Stage";
    }
}

// 다음 스테이지로 진행
bool AdvanceStage(GameProgress& progress)
{
    // 게임이 진행 중이 아니거나 마지막 스테이지에 도달한 경우 진행 중단
    if (progress.gameState != GameState::PLAYING ||
        progress.currentStage >= TOTAL_STAGES)
        return false;

    // 현재 스테이지 증가
    progress.currentStage++;

    return true;
}

// 보스 스테이지 여부 확인
bool IsBossStage(int stageNumber)
{
    // 중간고사 및 기말고사 D-day 확인
    return stageNumber == 6 || stageNumber == 12;
}

// 게임 오버 상태로 변경
void SetGameOver(GameProgress& progress)
{
    // 이미 게임이 종료된 경우 상태 변경 방지
    if (progress.gameState != GameState::PLAYING)
        return;

    progress.gameState = GameState::GAME_OVER;
}

// 게임 클리어 상태로 변경
void SetGameClear(GameProgress& progress)
{
    // 게임이 진행 중이고 마지막 스테이지인 경우에만 클리어 처리
    if (progress.gameState != GameState::PLAYING ||
        progress.currentStage != TOTAL_STAGES)
        return;

    progress.gameState = GameState::GAME_CLEAR;
}

// 게임 종료 여부 확인
bool IsGameFinished(const GameProgress& progress)
{
    // 게임 진행 중이 아니면 종료 상태로 판정
    return progress.gameState != GameState::PLAYING;
}