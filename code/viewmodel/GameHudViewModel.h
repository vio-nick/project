#pragma once

#include <QObject>
#include <QString>

#include "common/Types.h"

namespace shooter {

class GameHudViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)

public:
    explicit GameHudViewModel(QObject* parent = nullptr);

    QString windowTitle() const;
    QString statusMessage() const;
    bool paused() const;

    void updateState(GamePhase phase, float elapsedSeconds, int projectileCount);

signals:
    void windowTitleChanged();
    void statusMessageChanged();
    void pausedChanged();

private:
    QString windowTitle_ {"P2 MVVM Movement and Shooting Demo"};
    QString statusMessage_ {};
    bool paused_ {false};
};

}  // namespace shooter
