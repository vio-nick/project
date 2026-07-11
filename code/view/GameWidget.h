#pragma once

#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QWidget>

#include "common/Commands.h"
#include "common/GameSnapshot.h"

namespace shooter {

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget* parent = nullptr);

    void setScene(const GameSnapshot& scene);
    void setArenaSize(const QSizeF& arenaSize);
    void setAimCommand(AimCommand command);
    void setFiringCommand(FiringCommand command);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRectF arenaViewport() const;
    QPointF mapToArena(const QPointF& widgetPosition) const;

    AimCommand aimCommand_ {};
    FiringCommand firingCommand_ {};
    GameSnapshot scene_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
