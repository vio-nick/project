#pragma once

#include <QSizeF>
#include <QString>

#include "common/GameSnapshot.h"

namespace shooter {

// 属性绑定保存 ViewModel 提供的只读数据地址；数据变更时由信号槽触发 View 重新读取。
using SceneProperty = const GameSnapshot*;
using ArenaSizeProperty = const QSizeF*;
using TextProperty = const QString*;

}  // namespace shooter
