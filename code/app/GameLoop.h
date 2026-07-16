#pragma once

#include <QObject>
#include <QTimer>

namespace shooter {

class GameLoop : public QObject {
    Q_OBJECT

public:
    explicit GameLoop(QObject* parent = nullptr);

    void start();
    void stop();

signals:
    void frameAdvanced(float deltaSeconds);

private:
    QTimer timer_ {};
};

}  // namespace shooter
