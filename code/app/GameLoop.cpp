#include "app/GameLoop.h"

namespace shooter {

GameLoop::GameLoop(QObject* parent)
    : QObject(parent)
{
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, [this]() {
        // 游戏循环通过信号通信时间推进，避免定时器直接依赖 Model 或 ViewModel。
        emit frameAdvanced(0.016F);
    });
}

void GameLoop::start()
{
    timer_.start();
}

void GameLoop::stop()
{
    timer_.stop();
}

}  // namespace shooter
