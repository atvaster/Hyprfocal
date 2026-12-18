#pragma once

#include <functional>

#include <hyprland/src/helpers/memory/Memory.hpp>

class CEventLoopTimer;

class CFrameTimer {
public:
    explicit CFrameTimer(std::function<void()> onFire);
    ~CFrameTimer();

    CFrameTimer(const CFrameTimer&) = delete;
    CFrameTimer& operator=(const CFrameTimer&) = delete;

    void fireIn(double ms);
    void fireNextFrame();
    void stop();

private:
    SP<CEventLoopTimer> m_timer;
};
