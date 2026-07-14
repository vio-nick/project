#include "view/GameWidget.h"

#include <algorithm>
#include <utility>

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>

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

void drawHealthBar(QPainter& painter, const QPointF& center, float radius, int health, int maxHealth)
{
    if (maxHealth <= 0) {
        return;
    }

    const qreal width = radius * 2.0;
    const QRectF bounds(center.x() - radius, center.y() - radius - 9.0, width, 4.0);
    const qreal ratio = std::clamp(static_cast<qreal>(health) / maxHealth, 0.0, 1.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(52, 35, 40));
    painter.drawRect(bounds);
    painter.setBrush(QColor(86, 218, 122));
    painter.drawRect(QRectF(bounds.left(), bounds.top(), bounds.width() * ratio, bounds.height()));
}

}  // namespace

GameWidget::GameWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(960, 540);
    setMouseTracking(true);
}

void GameWidget::setSceneAccessor(SceneAccessor accessor)
{
    sceneAccessor_ = std::move(accessor);
}

void GameWidget::setArenaSizeAccessor(ArenaSizeAccessor accessor)
{
    arenaSizeAccessor_ = std::move(accessor);
}

void GameWidget::refreshScene()
{
    update();
}

void GameWidget::refreshArenaSize()
{
    update();
}

QRectF GameWidget::arenaViewport() const
{
    if (!arenaSizeAccessor_) {
        return {};
    }

    const QSizeF* arenaSize = arenaSizeAccessor_();
    if (arenaSize == nullptr) {
        return {};
    }

    return fitRectWithAspectRatio(rect(), *arenaSize);
}

QPointF GameWidget::mapToArena(const QPointF& widgetPosition) const
{
    const QRectF viewport = arenaViewport();
    if (!arenaSizeAccessor_ || viewport.isEmpty()) {
        return widgetPosition;
    }

    const QSizeF* arenaSize = arenaSizeAccessor_();
    if (arenaSize == nullptr || arenaSize->isEmpty()) {
        return widgetPosition;
    }

    const qreal scale = viewport.width() / arenaSize->width();
    const qreal arenaX = (widgetPosition.x() - viewport.left()) / scale;
    const qreal arenaY = (widgetPosition.y() - viewport.top()) / scale;

    return QPointF(
        std::clamp(arenaX, 0.0, arenaSize->width()),
        std::clamp(arenaY, 0.0, arenaSize->height()));
}

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(12, 16, 22));

    if (!sceneAccessor_ || !arenaSizeAccessor_) {
        return;
    }

    const GameSnapshot* scene = sceneAccessor_();
    const QSizeF* arenaSize = arenaSizeAccessor_();
    const QRectF viewport = arenaViewport();
    if (scene == nullptr || arenaSize == nullptr || viewport.isEmpty() || arenaSize->isEmpty()) {
        return;
    }

    painter.fillRect(viewport, QColor(20, 28, 38));
    painter.save();
    painter.setClipRect(viewport);
    painter.translate(viewport.topLeft());
    painter.scale(viewport.width() / arenaSize->width(), viewport.height() / arenaSize->height());

    painter.setPen(QPen(QColor(104, 124, 148), 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(0.0, 0.0, arenaSize->width(), arenaSize->height()).adjusted(6.0, 6.0, -6.0, -6.0));

    for (const ProjectileSnapshot& projectile : scene->projectiles) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(projectile.faction == ProjectileFaction::player ? QColor(148, 196, 255) : QColor(255, 114, 98));
        painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
    }

    for (const EnemySnapshot& enemy : scene->enemies) {
        const QColor color = enemy.type == EnemyType::chaser ? QColor(225, 133, 83) : QColor(191, 109, 225);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius, enemy.radius);
        drawHealthBar(painter, QPointF(enemy.position.x, enemy.position.y), enemy.radius, enemy.health, enemy.maxHealth);
    }

    for (const PlayerSnapshot& player : scene->players) {
        painter.setBrush(QColor(84, 170, 255));
        painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius, player.radius);

        painter.setPen(QPen(QColor(208, 232, 255), 2.0));
        const QPointF start(player.position.x, player.position.y);
        const QPointF end(
            player.position.x + player.aimDirection.x * 42.0F,
            player.position.y + player.aimDirection.y * 42.0F);
        painter.drawLine(start, end);
        painter.setPen(Qt::NoPen);
        drawHealthBar(painter, start, player.radius, player.health, player.maxHealth);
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
