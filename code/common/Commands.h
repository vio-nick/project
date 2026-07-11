#pragma once

#include <functional>

#include "common/Types.h"

namespace shooter {

using MoveCommand = std::function<void(MoveIntent, bool)>;
using AimCommand = std::function<void(Vec2)>;
using FiringCommand = std::function<void(bool)>;
using ActionCommand = std::function<void()>;

}  // namespace shooter
