#pragma once

#include <QObject>
#include <QString>

#include "common/Types.h"

namespace shooter {

class GameSessionViewModel;

class GameHudViewModel : public QObject {
    Q_OBJECT

public:
    GameHudViewModel(
        GameSessionViewModel* sessionViewModel,
        QObject* parent = nullptr);

    const QString* windowTitle() const;
    const QString* statusMessage() const;
    bool paused() const;

signals:
    void windowTitleChanged();
    void statusMessageChanged();
    void pausedChanged();

private:
    void refreshFromSession();

    GameSessionViewModel* sessionViewModel_ {nullptr};
    QString windowTitle_ {"P2 MVVM Movement and Shooting Demo"};
    QString statusMessage_ {};
    bool paused_ {false};
};

}  // namespace shooter
