#pragma once

class RoundManager {
public:
    void reset() { state_ = State::Waiting; }
    void start() { state_ = State::Running; }
    void finish() { state_ = State::Finished; }

    void togglePause() {
        if (state_ == State::Running) {
            state_ = State::Paused;
        } else if (state_ == State::Paused) {
            state_ = State::Running;
        }
    }

    bool hasStarted() const { return state_ != State::Waiting; }
    bool isPaused() const { return state_ == State::Paused; }
    bool isFinished() const { return state_ == State::Finished; }

private:
    enum class State { Waiting, Running, Paused, Finished };
    State state_ = State::Waiting;
};