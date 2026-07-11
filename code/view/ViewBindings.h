#pragma once

#include <functional>

#include <QSizeF>
#include <QString>

#include "common/GameSnapshot.h"
#include "common/Types.h"

namespace shooter {

using SceneAccessor = std::function<const GameSnapshot*()>;
using ArenaSizeAccessor = std::function<const QSizeF*()>;
using TextAccessor = std::function<const QString*()>;
using PlayerInputCommand = std::function<void(const PlayerInput*)>;
using ActionCommand = std::function<void()>;

}  // namespace shooter
