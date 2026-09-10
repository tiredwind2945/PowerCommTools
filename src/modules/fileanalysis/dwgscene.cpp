#include "dwgscene.h"

#include <QFile>
#include <QRegularExpression>
#include <QStringList>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

constexpr double pi = 3.14159265358979323846;

struct Pair
{
    int code = -1;
    QByteArray value;
};

using Pairs = QVector<Pair>;

QString decodeText(const QByteArray &bytes)
{
    QString text = QString::fromUtf8(bytes);
    if (text.contains(QChar::ReplacementCharacter))
        text = QString::fromLocal8Bit(bytes);
    return text.trimmed();
}

QByteArray firstValue(const Pairs &pairs, int code)
{
    for (const Pair &pair : pairs) {
        if (pair.code == code)
            return pair.value.trimmed();
    }
    return {};
}

double number(const Pairs &pairs, int code, double fallback = 0.0)
{
    bool ok = false;
    const double value = firstValue(pairs, code).toDouble(&ok);
    return ok && std::isfinite(value) ? value : fallback;
}

int integer(const Pairs &pairs, int code, int fallback = 0)
{
    bool ok = false;
    const int value = firstValue(pairs, code).toInt(&ok);
    return ok ? value : fallback;
}

QString textValue(const Pairs &pairs, int code)
{
    return decodeText(firstValue(pairs, code));
}

QPointF point(const Pairs &pairs, int xCode, int yCode)
{
    return {number(pairs, xCode), number(pairs, yCode)};
}

QString cleanCadText(QString text)
{
    text.replace(QStringLiteral("\\P"), QStringLiteral(" "));
    text.replace(QStringLiteral("\\~"), QStringLiteral(" "));
    text.replace(QStringLiteral("%%d"), QStringLiteral("°"), Qt::CaseInsensitive);
    text.replace(QStringLiteral("%%p"), QStringLiteral("±"), Qt::CaseInsensitive);
    text.replace(QStringLiteral("%%c"), QStringLiteral("⌀"), Qt::CaseInsensitive);
    text.remove(QRegularExpression(QStringLiteral(R"(\\[A-Za-z][^;{}]*;)") ));
    text.remove(QLatin1Char('{'));
    text.remove(QLatin1Char('}'));
    return text.simplified();
}

QColor acadColor(int index)
{
    static const QColor basic[] = {
        QColor(), QColor("#ff4d5a"), QColor("#f4d35e"), QColor("#52d273"),
        QColor("#55d7e5"), QColor("#5b8cff"), QColor("#d765ff"), QColor("#e7edf8"),
        QColor("#8f9bb2"), QColor("#c9d3e6")
    };
    const int normalized = std::abs(index);
    if (normalized >= 1 && normalized <= 9)
        return basic[normalized];
    return {};
}

QVector<QPointF> xyPoints(const Pairs &pairs, int xCode = 10, int yCode = 20)
{
    QVector<QPointF> result;
    std::optional<double> x;
    for (const Pair &pair : pairs) {
        if (pair.code == xCode) {
            bool ok = false;
            const double value = pair.value.toDouble(&ok);
            if (ok && std::isfinite(value))
                x = value;
        } else if (pair.code == yCode && x.has_value()) {
            bool ok = false;
            const double y = pair.value.toDouble(&ok);
            if (ok && std::isfinite(y))
                result.append({*x, y});
            x.reset();
        }
    }
    return result;
}

QVector<QVector<QPointF>> hatchPaths(const Pairs &pairs)
{
    QVector<QVector<QPointF>> paths;
    QVector<QPointF> current;
    std::optional<double> x;
    bool inPath = false;
    for (const Pair &pair : pairs) {
        if (pair.code == 92) {
            if (current.size() >= 2)
                paths.append(current);
            current.clear();
            x.reset();
            inPath = true;
        } else if (inPath && (pair.code == 10 || pair.code == 11)) {
            bool ok = false;
            const double value = pair.value.toDouble(&ok);
            if (ok && std::isfinite(value))
                x = value;
        } else if (inPath && (pair.code == 20 || pair.code == 21) && x.has_value()) {
            bool ok = false;
            const double y = pair.value.toDouble(&ok);
            if (ok && std::isfinite(y))
                current.append({*x, y});
            x.reset();
        } else if (inPath && pair.code == 75) {
            break;
        }
    }
    if (current.size() >= 2)
        paths.append(current);
    return paths;
}

std::optional<QPointF> headerPoint(const Pairs &pairs, const QByteArray &variable)
{
    for (int index = 0; index < pairs.size(); ++index) {
        if (pairs.at(index).code != 9 || pairs.at(index).value.trimmed() != variable)
            continue;
        std::optional<double> x;
        std::optional<double> y;
        for (int valueIndex = index + 1; valueIndex < pairs.size(); ++valueIndex) {
            const Pair &pair = pairs.at(valueIndex);
            if (pair.code == 9)
                break;
            bool ok = false;
            const double value = pair.value.toDouble(&ok);
            if (!ok || !std::isfinite(value))
                continue;
            if (pair.code == 10)
                x = value;
            else if (pair.code == 20)
                y = value;
        }
        if (x.has_value() && y.has_value())
            return QPointF(*x, *y);
    }
    return std::nullopt;
}

std::optional<DwgEntity> makeEntity(const QString &type, const Pairs &pairs)
{
    if (integer(pairs, 67) == 1)
        return std::nullopt;

    DwgEntity entity;
    entity.layer = textValue(pairs, 8);
    entity.color = acadColor(integer(pairs, 62, 256));

    if (type == QLatin1String("LINE")) {
        entity.type = DwgEntity::Type::Line;
        entity.points = {point(pairs, 10, 20), point(pairs, 11, 21)};
    } else if (type == QLatin1String("POINT")) {
        entity.type = DwgEntity::Type::Point;
        entity.position = point(pairs, 10, 20);
    } else if (type == QLatin1String("LWPOLYLINE") || type == QLatin1String("SPLINE")
               || type == QLatin1String("LEADER") || type == QLatin1String("MLINE")) {
        entity.type = DwgEntity::Type::Polyline;
        const bool multiline = type == QLatin1String("MLINE");
        entity.points = xyPoints(pairs, multiline ? 11 : 10, multiline ? 21 : 20);
        entity.closed = integer(pairs, 70) & 1;
    } else if (type == QLatin1String("CIRCLE")) {
        entity.type = DwgEntity::Type::Circle;
        entity.position = point(pairs, 10, 20);
        entity.radius = number(pairs, 40);
    } else if (type == QLatin1String("ARC")) {
        entity.type = DwgEntity::Type::Arc;
        entity.position = point(pairs, 10, 20);
        entity.radius = number(pairs, 40);
        entity.startAngle = number(pairs, 50);
        entity.endAngle = number(pairs, 51);
    } else if (type == QLatin1String("ELLIPSE")) {
        entity.type = DwgEntity::Type::Ellipse;
        entity.position = point(pairs, 10, 20);
        entity.axis = point(pairs, 11, 21);
        entity.scaleY = number(pairs, 40, 1.0);
        entity.startAngle = number(pairs, 41) * 180.0 / pi;
        entity.endAngle = number(pairs, 42, 2.0 * pi) * 180.0 / pi;
    } else if (type == QLatin1String("SOLID") || type == QLatin1String("TRACE")
               || type == QLatin1String("3DFACE")) {
        entity.type = DwgEntity::Type::Solid;
        for (int code = 10; code <= 13; ++code)
            entity.points.append(point(pairs, code, code + 10));
        entity.filled = true;
        entity.closed = true;
    } else if (type == QLatin1String("TEXT") || type == QLatin1String("ATTRIB")
               || type == QLatin1String("ATTDEF") || type == QLatin1String("MTEXT")) {
        entity.type = DwgEntity::Type::Text;
        entity.position = point(pairs, 10, 20);
        entity.textHeight = std::max(0.01, number(pairs, 40, 1.0));
        entity.rotation = number(pairs, 50);
        if (type == QLatin1String("MTEXT")) {
            const int attachment = std::clamp(integer(pairs, 71, 1), 1, 9);
            entity.horizontalAlignment = (attachment - 1) % 3;
            entity.verticalAlignment = 3 - (attachment - 1) / 3;
        } else {
            entity.horizontalAlignment = integer(pairs, 72);
            entity.verticalAlignment = integer(pairs, 73);
            if (entity.horizontalAlignment != 0 || entity.verticalAlignment != 0)
                entity.position = point(pairs, 11, 21);
        }
        QByteArray raw;
        if (type == QLatin1String("MTEXT")) {
            for (const Pair &pair : pairs) {
                if (pair.code == 3 || pair.code == 1)
                    raw += pair.value;
            }
        } else {
            raw = firstValue(pairs, 1);
        }
        entity.text = cleanCadText(decodeText(raw));
        if (entity.text.isEmpty())
            return std::nullopt;
    } else if (type == QLatin1String("INSERT") || type == QLatin1String("DIMENSION")) {
        entity.type = DwgEntity::Type::Insert;
        entity.position = type == QLatin1String("DIMENSION") ? QPointF() : point(pairs, 10, 20);
        entity.blockName = textValue(pairs, 2);
        entity.scaleX = number(pairs, 41, 1.0);
        entity.scaleY = number(pairs, 42, 1.0);
        entity.rotation = number(pairs, 50);
    } else if (type == QLatin1String("HATCH")) {
        entity.type = DwgEntity::Type::Hatch;
        entity.paths = hatchPaths(pairs);
        entity.filled = integer(pairs, 70) == 1;
        if (entity.paths.isEmpty())
            return std::nullopt;
    } else {
        return std::nullopt;
    }
    return entity;
}

QTransform insertTransform(const DwgEntity &entity, const DwgBlock &block)
{
    QTransform transform;
    transform.translate(entity.position.x(), entity.position.y());
    transform.rotate(entity.rotation);
    transform.scale(entity.scaleX, entity.scaleY);
    transform.translate(-block.basePoint.x(), -block.basePoint.y());
    return transform;
}

qreal transformScale(const QTransform &transform)
{
    return std::max(std::hypot(transform.m11(), transform.m12()),
                    std::hypot(transform.m21(), transform.m22()));
}

bool isOutlierLine(const DwgEntity &entity)
{
    return entity.type == DwgEntity::Type::Line && entity.points.size() >= 2
        && QLineF(entity.points.at(0), entity.points.at(1)).length() > 1000000.0;
}

void addPoint(QRectF &bounds, bool &hasBounds, const QPointF &point,
              const QRectF *limit = nullptr)
{
    if (!std::isfinite(point.x()) || !std::isfinite(point.y()))
        return;
    if (limit && !limit->contains(point))
        return;
    if (!hasBounds) {
        bounds = QRectF(point, QSizeF(0.0, 0.0));
        hasBounds = true;
    } else {
        bounds.setCoords(std::min(bounds.left(), point.x()),
                         std::min(bounds.top(), point.y()),
                         std::max(bounds.right(), point.x()),
                         std::max(bounds.bottom(), point.y()));
    }
}

void collectEntity(const DwgEntity &entity, const DwgScene &scene, const QTransform &transform,
                   QRectF &bounds, bool &hasBounds, QVector<DwgTextHit> &texts,
                   int &displayedEntityCount, int depth, const QRectF *limit = nullptr,
                   bool collectMetadata = true)
{
    if (depth > 16)
        return;
    if (isOutlierLine(entity))
        return;
    if (entity.type == DwgEntity::Type::Insert) {
        if (scene.hiddenBlocks.contains(entity.blockName))
            return;
        const auto block = scene.blocks.constFind(entity.blockName);
        if (block == scene.blocks.cend())
            return;
        const QTransform nested = insertTransform(entity, block.value()) * transform;
        for (const DwgEntity &child : block->entities)
            collectEntity(child, scene, nested, bounds, hasBounds, texts,
                          displayedEntityCount, depth + 1, limit, collectMetadata);
        return;
    }

    if (collectMetadata)
        ++displayedEntityCount;

    for (const QPointF &value : entity.points)
        addPoint(bounds, hasBounds, transform.map(value), limit);
    for (const auto &path : entity.paths) {
        for (const QPointF &value : path)
            addPoint(bounds, hasBounds, transform.map(value), limit);
    }
    if (entity.type == DwgEntity::Type::Point) {
        addPoint(bounds, hasBounds, transform.map(entity.position), limit);
    } else if (entity.type == DwgEntity::Type::Circle || entity.type == DwgEntity::Type::Arc) {
        const QPointF center = transform.map(entity.position);
        const qreal radius = entity.radius * transformScale(transform);
        addPoint(bounds, hasBounds, center - QPointF(radius, radius), limit);
        addPoint(bounds, hasBounds, center + QPointF(radius, radius), limit);
    } else if (entity.type == DwgEntity::Type::Ellipse) {
        const qreal major = std::hypot(entity.axis.x(), entity.axis.y());
        const qreal radius = major * std::max(1.0, std::abs(entity.scaleY));
        const QPointF center = transform.map(entity.position);
        addPoint(bounds, hasBounds, center - QPointF(radius, radius), limit);
        addPoint(bounds, hasBounds, center + QPointF(radius, radius), limit);
    } else if (entity.type == DwgEntity::Type::Text) {
        const QPointF position = transform.map(entity.position);
        addPoint(bounds, hasBounds, position, limit);
        const qreal height = entity.textHeight * transformScale(transform);
        addPoint(bounds, hasBounds,
                 position + QPointF(std::max(height, height * entity.text.size() * 0.65), height),
                 limit);
        if (collectMetadata)
            texts.append({entity.text, position, std::max(0.01, height), entity.rotation});
    }
}

} // namespace

namespace DwgSceneReader {

DwgSceneLoadResult readDxf(const QString &path)
{
    DwgSceneLoadResult result;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = QObject::tr("无法读取 LibreDWG 导出的图形数据。");
        return result;
    }

    QString section;
    QString activeType;
    QString currentBlock;
    Pairs pairs;
    std::optional<DwgEntity> polyline;
    std::optional<QPointF> headerMinimum;
    std::optional<QPointF> headerMaximum;

    auto appendEntity = [&](DwgEntity entity) {
        if (currentBlock.isEmpty())
            result.scene.entities.append(std::move(entity));
        else
            result.scene.blocks[currentBlock].entities.append(std::move(entity));
    };

    auto commit = [&](const QString &type, const Pairs &values) {
        if (type.isEmpty())
            return;
        if (type == QLatin1String("SECTION")) {
            section = textValue(values, 2).toUpper();
            if (section == QLatin1String("HEADER")) {
                headerMinimum = headerPoint(values, QByteArrayLiteral("$EXTMIN"));
                headerMaximum = headerPoint(values, QByteArrayLiteral("$EXTMAX"));
            }
            return;
        }
        if (type == QLatin1String("ENDSEC")) {
            section.clear();
            return;
        }
        if (section == QLatin1String("TABLES") && type == QLatin1String("LAYER")) {
            result.scene.layerColors.insert(textValue(values, 2), acadColor(integer(values, 62, 7)));
            return;
        }
        if (section != QLatin1String("BLOCKS") && section != QLatin1String("ENTITIES"))
            return;
        if (type == QLatin1String("BLOCK")) {
            currentBlock = textValue(values, 2);
            if (currentBlock.isEmpty())
                currentBlock = textValue(values, 3);
            DwgBlock &block = result.scene.blocks[currentBlock];
            block.basePoint = point(values, 10, 20);
            return;
        }
        if (type == QLatin1String("ENDBLK")) {
            currentBlock.clear();
            return;
        }
        if (type == QLatin1String("POLYLINE")) {
            DwgEntity entity;
            entity.type = DwgEntity::Type::Polyline;
            entity.layer = textValue(values, 8);
            entity.color = acadColor(integer(values, 62, 256));
            entity.closed = integer(values, 70) & 1;
            polyline = entity;
            return;
        }
        if (type == QLatin1String("VERTEX") && polyline.has_value()) {
            polyline->points.append(point(values, 10, 20));
            return;
        }
        if (type == QLatin1String("SEQEND") && polyline.has_value()) {
            appendEntity(std::move(*polyline));
            polyline.reset();
            return;
        }
        const auto entity = makeEntity(type, values);
        if (entity.has_value())
            appendEntity(*entity);
        else if (!QStringList{QStringLiteral("ENDSEC"), QStringLiteral("EOF"),
                              QStringLiteral("SEQEND"), QStringLiteral("VERTEX")}.contains(type))
            ++result.scene.unsupportedEntityCount;
    };

    while (!file.atEnd()) {
        const QByteArray codeLine = file.readLine();
        if (codeLine.isEmpty() && file.atEnd())
            break;
        const QByteArray valueLine = file.readLine();
        bool ok = false;
        const int code = codeLine.trimmed().toInt(&ok);
        if (!ok) {
            result.error = QObject::tr("LibreDWG 导出的 DXF 数据格式无效。");
            return result;
        }
        if (code == 0) {
            commit(activeType, pairs);
            activeType = decodeText(valueLine).toUpper();
            pairs.clear();
        } else {
            pairs.append({code, valueLine.trimmed()});
        }
    }
    commit(activeType, pairs);

    if (headerMinimum.has_value() && headerMaximum.has_value()) {
        const QRectF normalized = QRectF(*headerMinimum, *headerMaximum).normalized();
        if (normalized.width() > 0.0 && normalized.height() > 0.0) {
            for (auto block = result.scene.blocks.cbegin(); block != result.scene.blocks.cend(); ++block) {
                QRectF blockBounds;
                bool hasBlockBounds = false;
                for (const DwgEntity &entity : block->entities) {
                    for (const QPointF &value : entity.points)
                        addPoint(blockBounds, hasBlockBounds, value);
                    for (const auto &path : entity.paths) {
                        for (const QPointF &value : path)
                            addPoint(blockBounds, hasBlockBounds, value);
                    }
                    if (entity.type == DwgEntity::Type::Point
                        || entity.type == DwgEntity::Type::Text
                        || entity.type == DwgEntity::Type::Circle
                        || entity.type == DwgEntity::Type::Arc
                        || entity.type == DwgEntity::Type::Ellipse)
                        addPoint(blockBounds, hasBlockBounds, entity.position);
                }
                const bool isLongStrip = hasBlockBounds && block->entities.size() > 1000
                    && blockBounds.width() > normalized.width() * 0.5
                    && blockBounds.height() < normalized.height() * 0.01;
                if (isLongStrip)
                    result.scene.hiddenBlocks.insert(block.key());
            }
        }
    }

    bool hasBounds = false;
    const QTransform identity;
    for (const DwgEntity &entity : std::as_const(result.scene.entities))
        collectEntity(entity, result.scene, identity, result.scene.bounds, hasBounds,
                      result.scene.texts, result.scene.displayedEntityCount, 0);
    if (headerMinimum.has_value() && headerMaximum.has_value()) {
        const QRectF headerBounds(*headerMinimum, *headerMaximum);
        const QRectF normalized = headerBounds.normalized();
        if (normalized.width() > 0.0 && normalized.height() > 0.0) {
            QRectF visibleBounds;
            bool hasVisibleBounds = false;
            QVector<DwgTextHit> ignoredTexts;
            int ignoredCount = 0;
            for (const DwgEntity &entity : std::as_const(result.scene.entities)) {
                collectEntity(entity, result.scene, identity, visibleBounds, hasVisibleBounds,
                              ignoredTexts, ignoredCount, 0, &normalized, false);
            }
            if (hasVisibleBounds) {
                result.scene.bounds = normalized;

                // Some converted drawings contain several sheets separated by very large
                // empty margins. Prefer the densest sheet for the initial viewport so the
                // drawing is readable immediately; users can still pan to the other sheets.
                constexpr int gridSize = 32;
                const qreal cellWidth = normalized.width() / gridSize;
                const qreal cellHeight = normalized.height() / gridSize;
                QHash<quint64, int> density;
                for (const DwgEntity &entity : std::as_const(result.scene.entities)) {
                    QPointF anchor;
                    if (entity.type == DwgEntity::Type::Insert)
                        anchor = entity.position;
                    else if (!entity.points.isEmpty())
                        anchor = entity.points.first();
                    else if (!entity.paths.isEmpty() && !entity.paths.first().isEmpty())
                        anchor = entity.paths.first().first();
                    else
                        anchor = entity.position;
                    if (!normalized.contains(anchor))
                        continue;
                    const int column = std::clamp(static_cast<int>((anchor.x() - normalized.left())
                                                                    / cellWidth), 0, gridSize - 1);
                    const int row = std::clamp(static_cast<int>((anchor.y() - normalized.top())
                                                                / cellHeight), 0, gridSize - 1);
                    const quint64 key = (static_cast<quint64>(row) << 32)
                        | static_cast<quint32>(column);
                    ++density[key];
                }
                quint64 densestKey = 0;
                int densestCount = 0;
                for (auto it = density.cbegin(); it != density.cend(); ++it) {
                    if (it.value() > densestCount) {
                        densestKey = it.key();
                        densestCount = it.value();
                    }
                }
                if ((normalized.width() > 5000000.0 || normalized.height() > 5000000.0)
                    && densestCount >= 100) {
                    const int column = static_cast<int>(densestKey & 0xffffffffu);
                    const int row = static_cast<int>(densestKey >> 32);
                    const QRectF focusRegion(
                        normalized.left() + std::max(0, column - 1) * cellWidth,
                        normalized.top() + std::max(0, row - 1) * cellHeight,
                        std::min(gridSize - std::max(0, column - 1), 3) * cellWidth,
                        std::min(gridSize - std::max(0, row - 1), 3) * cellHeight);
                    QRectF focusBounds;
                    bool hasFocusBounds = false;
                    QVector<DwgTextHit> ignoredFocusTexts;
                    int ignoredFocusCount = 0;
                    for (const DwgEntity &entity : std::as_const(result.scene.entities)) {
                        collectEntity(entity, result.scene, identity, focusBounds, hasFocusBounds,
                                      ignoredFocusTexts, ignoredFocusCount, 0, &focusRegion, false);
                    }
                    if (hasFocusBounds && (visibleBounds.width() > focusBounds.width() * 3.0
                                           || visibleBounds.height() > focusBounds.height() * 3.0)) {
                        const qreal padX = std::max(focusBounds.width() * 0.05, normalized.width() * 0.002);
                        const qreal padY = std::max(focusBounds.height() * 0.05, normalized.height() * 0.002);
                        result.scene.bounds = focusBounds.adjusted(-padX, -padY, padX, padY)
                                                  .intersected(normalized);
                    }
                }
            } else {
                result.scene.bounds = normalized;
            }
        }
    }
    if (!hasBounds || result.scene.entities.isEmpty())
        result.error = QObject::tr("图纸中没有可显示的模型空间图元。");
    return result;
}

} // namespace DwgSceneReader
