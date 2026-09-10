#pragma once

#include <QColor>
#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QSet>
#include <QString>
#include <QVector>

struct DwgEntity
{
    enum class Type {
        Line,
        Point,
        Polyline,
        Circle,
        Arc,
        Ellipse,
        Solid,
        Text,
        Insert,
        Hatch
    };

    Type type = Type::Line;
    QVector<QPointF> points;
    QVector<QVector<QPointF>> paths;
    QPointF position;
    QPointF axis;
    QString text;
    QString blockName;
    QString layer;
    QColor color;
    qreal radius = 0.0;
    qreal startAngle = 0.0;
    qreal endAngle = 360.0;
    qreal rotation = 0.0;
    qreal textHeight = 1.0;
    qreal scaleX = 1.0;
    qreal scaleY = 1.0;
    int horizontalAlignment = 0;
    int verticalAlignment = 0;
    bool closed = false;
    bool filled = false;
};

struct DwgBlock
{
    QPointF basePoint;
    QVector<DwgEntity> entities;
};

struct DwgTextHit
{
    QString text;
    QPointF position;
    qreal height = 1.0;
    qreal rotation = 0.0;
};

struct DwgScene
{
    QVector<DwgEntity> entities;
    QHash<QString, DwgBlock> blocks;
    QHash<QString, QColor> layerColors;
    QSet<QString> hiddenBlocks;
    QVector<DwgTextHit> texts;
    QRectF bounds;
    int displayedEntityCount = 0;
    int unsupportedEntityCount = 0;
};

struct DwgSceneLoadResult
{
    DwgScene scene;
    QString error;
};

namespace DwgSceneReader {

DwgSceneLoadResult readDxf(const QString &path);

} // namespace DwgSceneReader
