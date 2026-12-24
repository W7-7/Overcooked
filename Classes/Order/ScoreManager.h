#pragma once

class ScoreManager {
public:
    void reset();
    int recordDelivery(int points, int tip);
    int recordTimeout(int count);
    int recordBurntFood();

    int score() const { return score_; }
    int deliveredCount() const { return deliveredCount_; }
    int expiredCount() const { return expiredCount_; }
    int totalTips() const { return totalTips_; }
    int timeoutPointsLost() const { return timeoutPointsLost_; }
    int burntPointsLost() const { return burntPointsLost_; }

private:
    int deduct(int requestedPoints);

    int score_ = 0;
    int deliveredCount_ = 0;
    int expiredCount_ = 0;
    int totalTips_ = 0;
    int timeoutPointsLost_ = 0;
    int burntPointsLost_ = 0;
};