#pragma once

#include <QList>
#include <QPoint>
#include <QRect>

enum class Mode { Circle, Band, AreasOnly };

struct State {
    Mode mode = Mode::Circle;
    int radius = 140;
    int bandHeight = 90;
    int dim = 160;
    bool editing = false;
    QPoint cursor;
    QList<QRect> areas;
    QRect draft;
};
