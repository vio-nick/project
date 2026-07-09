#pragma once

#pragma once

#include <QWidget>

#include "viewmodel/GameViewModel.h"

namespace shooter {

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(GameViewModel* viewModel, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    GameViewModel* viewModel_ {nullptr};
};

}  // namespace shooter
