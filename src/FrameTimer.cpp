#include "FrameTimer.hpp"

#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopTimer.hpp>

static constexpr double FRAME_MS = 1000.0 / 60.0;

CFrameTimer::CFrameTimer(std::function<void()> onFire) : m_timer(makeShared<CEventLoopTimer>(std::nullopt, [fn = std::move(onFire)](SP<CEventLoopTimer>, void*) { fn(); }, nullptr)) {
    g_pEventLoopManager->addTimer(m_timer);
}

CFrameTimer::~CFrameTimer() {
    m_timer->cancel();
    g_pEventLoopManager->removeTimer(m_timer);
}

void CFrameTimer::fireIn(double ms) {
    m_timer->updateTimeout(std::chrono::duration_cast<Time::steady_dur>(std::chrono::duration<double, std::milli>(std::max(ms, 0.0))));
}

void CFrameTimer::fireNextFrame() {
    fireIn(FRAME_MS);
}

void CFrameTimer::stop() {
    m_timer->updateTimeout(std::nullopt);
}
