#pragma once

#include <functional>

#include <QSizeF>
#include <QString>

#include "common/GameSnapshot.h"

namespace shooter {

using SceneAccessor = std::function<const GameSnapshot*()>;
using ArenaSizeAccessor = std::function<const QSizeF*()>;
using TextAccessor = std::function<const QString*()>;

}  // namespace shooter
