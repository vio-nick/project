#include "view/GameWidget.h"

#include <algorithm>

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>

#include "viewmodel/GameSceneViewModel.h"

namespace shooter {

namespace {

QRectF fitRectWithAspectRatio(const QRectF& bounds, const QSizeF& contentSize)
{
    if (bounds.isEmpty() || contentSize.isEmpty()) {
        return {};
    }

    const qreal scale = std::min(
        bounds.width() / contentSize.width(),
        bounds.height() / contentSize.height());
    const QSizeF scaledSize(contentSize.width() * scale, contentSize.height() * scale);
    const QPointF topLeft(
        bounds.left() + (bounds.width() - scaledSize.width()) * 0.5,
        bounds.top() + (bounds.height() - scaledSize.height()) * 0.5);
    return QRectF(topLeft, scaledSize);
}

}  // namespace

GameWidget::GameWidget(GameSceneViewModel* sceneViewModel, QWidget* parent)
    : QWidget(parent)
    , sceneViewModel_(sceneViewModel)
{
    setMinimumSize(960, 540);
    setMouseTracking(true);
    syncFromViewModel();

    if (sceneViewModel_ != nullptr) {
        connect(sceneViewModel_, &GameSceneViewModel::sceneChanged, this, [this]() {
            syncFromViewModel();
            update();
        });
        connect(sceneViewModel_, &GameSceneViewModel::arenaSizeChanged, this, [this]() {
            syncFromViewModel();
            update();
        });
    }
}

void GameWidget::syncFromViewModel()
{
    if (sceneViewModel_ == nullptr) {
        scene_ = GameSnapshot {};
        arenaSize_ = {};
        return;
    }

    scene_ = sceneViewModel_->scene();
    arenaSize_ = sceneViewModel_->arenaSize();
}

QRectF GameWidget::arenaViewport() const
{
    return fitRectWithAspectRatio(rect(), arenaSize_);
}

QPointF GameWidget::mapToArena(const QPointF& widgetPosition) const
{
    const QRectF viewport = arenaViewport();
    if (viewport.isEmpty() || arenaSize_.isEmpty()) {
        return widgetPosition;
    }

    const qreal scale = viewport.width() / arenaSize_.width();
    const qreal arenaX = (widgetPosition.x() - viewport.left()) / scale;
    const qreal arenaY = (widgetPosition.y() - viewport.top()) / scale;

    return QPointF(
        std::clamp(arenaX, 0.0, arenaSize_.width()),
        std::clamp(arenaY, 0.0, arenaSize_.height()));
}

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(12, 16, 22));

    const QRectF viewport = arenaViewport();
    if (viewport.isEmpty() || arenaSize_.isEmpty()) {
        return;
    }

    painter.fillRect(viewport, QColor(20, 28, 38));
    painter.save();
    painter.setClipRect(viewport);
    painter.translate(viewport.topLeft());
    painter.scale(viewport.width() / arenaSize_.width(), viewport.height() / arenaSize_.height());

    painter.setPen(QPen(QColor(104, 124, 148), 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(0.0, 0.0, arenaSize_.width(), arenaSize_.height()).adjusted(6.0, 6.0, -6.0, -6.0));

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(148, 196, 255));
    for (const ProjectileSnapshot& projectile : scene_.projectiles) {
        painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
    }

    for (const PlayerSnapshot& player : scene_.players) {
        painter.setBrush(QColor(84, 170, 255));
        painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius, player.radius);

        painter.setPen(QPen(QColor(208, 232, 255), 2.0));
        const QPointF start(player.position.x, player.position.y);
        const QPointF end(
            player.position.x + player.aimDirection.x * 42.0F,
            player.position.y + player.aimDirection.y * 42.0F);
        painter.drawLine(start, end);
        painter.setPen(Qt::NoPen);
    }

    painter.restore();
}

void GameWidget::mouseMoveEvent(QMouseEvent* event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF widgetPosition = event->position();
#else
    const QPointF widgetPosition = event->localPos();
#endif
    emit aimTargetChanged(mapToArena(widgetPosition));
    QWidget::mouseMoveEvent(event);
}

void GameWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPointF widgetPosition = event->position();
#else
        const QPointF widgetPosition = event->localPos();
#endif
        emit aimTargetChanged(mapToArena(widgetPosition));
        emit firingChanged(true);
    }

    QWidget::mousePressEvent(event);
}

void GameWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit firingChanged(false);
    }

    QWidget::mouseReleaseEvent(event);
}

}  // namespace shooter
