#pragma once

#pragma once

#include <array>

#include <QMainWindow>
#include <QTimer>

#include "view/GameWidget.h"
#include "viewmodel/GameViewModel.h"

namespace shooter {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void handleMovementKey(int key, bool pressed);
    void handleActionKey(int key, bool pressed);

    GameViewModel viewModel_ {};
    GameWidget* gameWidget_ {nullptr};
    QTimer timer_ {};
};

}  // namespace shooter
