#pragma once

#include <QObject>
#include <QString>

#include "common/Types.h"

namespace shooter {

class GameSessionViewModel;

class GameHudViewModel : public QObject {
    Q_OBJECT

public:
    explicit GameHudViewModel(GameSessionViewModel* sessionViewModel, QObject* parent = nullptr);

    const QString* windowTitle() const;
    const QString* statusMessage() const;
    bool paused() const;

signals:
    void statusMessageChanged();
    void pausedChanged();

private slots:
    void refreshFromSession();

private:
    GameSessionViewModel* sessionViewModel_ {nullptr};
    QString windowTitle_ {"Two-Player Cooperative Survival Demo"};
    QString statusMessage_ {};
    bool paused_ {false};
};

}  // namespace shooter
