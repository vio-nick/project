#pragma once

#include <QSizeF>
#include <QString>

#include "common/GameSnapshot.h"

namespace shooter {

using SceneProperty = const GameSnapshot*;
using ArenaSizeProperty = const QSizeF*;
using TextProperty = const QString*;

}  // namespace shooter
