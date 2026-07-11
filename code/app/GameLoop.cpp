#include "app/GameLoop.h"

namespace shooter {

GameLoop::GameLoop(QObject* parent)
    : QObject(parent)
{
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, [this]() {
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
