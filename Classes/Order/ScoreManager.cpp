#include "ScoreManager.h"

namespace {
    constexpr int kTimeoutPenalty = 20;
    constexpr int kBurntPenalty = 10;
}

void ScoreManager::reset() {
    *this = ScoreManager{};
}

int ScoreManager::recordDelivery(int points, int tip) {
    const int gained = points + tip;
    score_ += gained;
    totalTips_ += tip;
    ++deliveredCount_;
    return gained;
}

int ScoreManager::recordTimeout(int count) {
    expiredCount_ += count;
    const int deduction = deduct(kTimeoutPenalty * count);
    timeoutPointsLost_ += deduction;
    return deduction;
}

int ScoreManager::recordBurntFood() {
    const int deduction = deduct(kBurntPenalty);
    burntPointsLost_ += deduction;
    return deduction;
}

int ScoreManager::deduct(int requestedPoints) {
    const int deduction = requestedPoints < score_ ? requestedPoints : score_;
    score_ -= deduction;
    return deduction;
}