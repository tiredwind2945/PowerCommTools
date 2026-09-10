#include "dwgcanvas.h"

#include <QCoreApplication>
#include <QCursor>
#include <QDir>
#include <QFileInfo>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetricsF>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QWheelEvent>
#include <QtMath>
#include <QtConcurrentRun>

#include <algorithm>
#include <cmath>

namespace {

QString converterPath()
{
    const QString configured = qEnvironmentVariable("POWERCOMM_LIBREDWG_DWG2DXF");
    if (QFileInfo::exists(configured))
        return configured;

#ifdef Q_OS_WIN
    const QString executable = QStringLiteral("dwg2dxf.exe");
#else
    const QString executable = QStringLiteral("dwg2dxf");
#endif
    const QString appDirectory = QCoreApplication::applicationDirPath();
    const QStringList candidates{
        QDir(appDirectory).filePath(QStringLiteral("libexec/libredwg/%1").arg(executable)),
        QDir(appDirectory).filePath(QStringLiteral("../libexec/libredwg/%1").arg(executable)),
        QDir(appDirectory).filePath(executable),
        QStandardPaths::findExecutable(executable)
    };
    for (const QString &candidate : candidates) {
        if (!candidate.isEmpty() && QFileInfo::exists(candidate))
            return QFileInfo(candidate).absoluteFilePath();
    }
    return {};
}

QColor entityColor(const DwgEntity &entity, const DwgScene &scene)
{
    if (entity.color.isValid())
        return entity.color;
    const QColor layer = scene.layerColors.value(entity.layer);
    return layer.isValid() ? layer : QColor(QStringLiteral("#b9c7da"));
}

qreal transformScale(const QTransform &transform)
{
    return std::max(std::hypot(transform.m11(), transform.m12()),
                    std::hypot(transform.m21(), transform.m22()));
}

QVector<QPointF> sampledArc(const DwgEntity &entity)
{
    qreal end = entity.endAngle;
    while (end < entity.startAngle)
        end += 360.0;
    const int steps = std::clamp(static_cast<int>((end - entity.startAngle) / 6.0), 8, 96);
    QVector<QPointF> points;
    points.reserve(steps + 1);
    for (int index = 0; index <= steps; ++index) {
        const qreal degrees = entity.startAngle + (end - entity.startAngle) * index / steps;
        const qreal radians = qDegreesToRadians(degrees);
        points.append(entity.position
                      + QPointF(std::cos(radians) * entity.radius,
                                std::sin(radians) * entity.radius));
    }
    return points;
}

QVector<QPointF> sampledEllipse(const DwgEntity &entity)
{
    qreal end = entity.endAngle;
    while (end < entity.startAngle)
        end += 360.0;
    const QPointF minor(-entity.axis.y() * entity.scaleY,
                        entity.axis.x() * entity.scaleY);
    const int steps = 72;
    QVector<QPointF> points;
    points.reserve(steps + 1);
    for (int index = 0; index <= steps; ++index) {
        const qreal radians = qDegreesToRadians(
            entity.startAngle + (end - entity.startAngle) * index / steps);
        points.append(entity.position + entity.axis * std::cos(radians)
                      + minor * std::sin(radians));
    }
    return points;
}

void drawPolyline(QPainter *painter, const QVector<QPointF> &points,
                  const QTransform &transform, bool closed, bool filled)
{
    if (points.size() < 2)
        return;
    QPainterPath path(transform.map(points.first()));
    for (int index = 1; index < points.size(); ++index)
        path.lineTo(transform.map(points.at(index)));
    if (closed)
        path.closeSubpath();
    if (filled)
        painter->fillPath(path, painter->brush());
    else
        painter->drawPath(path);
}

void drawEntity(QPainter *painter, const DwgEntity &entity, const DwgScene &scene,
                const QTransform &screen, const QTransform &local, int depth)
{
    if (depth > 16)
        return;
    if (entity.type == DwgEntity::Type::Line && entity.points.size() >= 2
        && QLineF(entity.points.at(0), entity.points.at(1)).length() > 1000000.0)
        return;
    if (entity.type == DwgEntity::Type::Insert) {
        if (scene.hiddenBlocks.contains(entity.blockName))
            return;
        const auto block = scene.blocks.constFind(entity.blockName);
        if (block == scene.blocks.cend())
            return;
        QTransform insertion;
        insertion.translate(entity.position.x(), entity.position.y());
        insertion.rotate(entity.rotation);
        insertion.scale(entity.scaleX, entity.scaleY);
        insertion.translate(-block->basePoint.x(), -block->basePoint.y());
        const QTransform nested = insertion * local;
        for (const DwgEntity &child : block->entities)
            drawEntity(painter, child, scene, screen, nested, depth + 1);
        return;
    }

    QColor color = entityColor(entity, scene);
    QPen pen(color);
    pen.setWidthF(1.35);
    pen.setCosmetic(true);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    const QTransform transform = local * screen;

    switch (entity.type) {
    case DwgEntity::Type::Line:
        if (entity.points.size() >= 2)
            painter->drawLine(transform.map(entity.points.at(0)),
                              transform.map(entity.points.at(1)));
        break;
    case DwgEntity::Type::Point: {
        const QPointF position = transform.map(entity.position);
        painter->drawLine(position - QPointF(4.0, 0.0), position + QPointF(4.0, 0.0));
        painter->drawLine(position - QPointF(0.0, 4.0), position + QPointF(0.0, 4.0));
        break;
    }
    case DwgEntity::Type::Polyline:
        drawPolyline(painter, entity.points, transform, entity.closed, false);
        break;
    case DwgEntity::Type::Circle: {
        DwgEntity circle = entity;
        circle.startAngle = 0.0;
        circle.endAngle = 360.0;
        drawPolyline(painter, sampledArc(circle), transform, true, false);
        break;
    }
    case DwgEntity::Type::Arc:
        drawPolyline(painter, sampledArc(entity), transform, false, false);
        break;
    case DwgEntity::Type::Ellipse:
        drawPolyline(painter, sampledEllipse(entity), transform,
                     std::abs(entity.endAngle - entity.startAngle) >= 359.9, false);
        break;
    case DwgEntity::Type::Solid:
        color.setAlpha(150);
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        drawPolyline(painter, entity.points, transform, true, true);
        break;
    case DwgEntity::Type::Hatch:
        color.setAlpha(entity.filled ? 52 : 180);
        painter->setPen(QPen(color, 1.0));
        painter->setBrush(entity.filled ? color : Qt::NoBrush);
        for (const auto &path : entity.paths)
            drawPolyline(painter, path, transform, true, entity.filled);
        break;
    case DwgEntity::Type::Text: {
        const QPointF position = transform.map(entity.position);
        const qreal pixelHeight = std::clamp(entity.textHeight * transformScale(transform),
                                             5.0, 32.0);
        QFont font = painter->font();
        font.setPixelSize(qRound(pixelHeight));
        painter->save();
        painter->resetTransform();
        painter->translate(position);
        const qreal localRotation = qRadiansToDegrees(std::atan2(local.m12(), local.m11()));
        painter->rotate(-(entity.rotation + localRotation));
        painter->setFont(font);
        painter->setPen(color);
        const QFontMetricsF metrics(font);
        qreal x = 0.0;
        if (entity.horizontalAlignment == 1 || entity.horizontalAlignment == 4)
            x = -metrics.horizontalAdvance(entity.text) / 2.0;
        else if (entity.horizontalAlignment == 2)
            x = -metrics.horizontalAdvance(entity.text);
        qreal y = 0.0;
        if (entity.verticalAlignment == 1)
            y = -metrics.descent();
        else if (entity.verticalAlignment == 2)
            y = (metrics.ascent() - metrics.descent()) / 2.0;
        else if (entity.verticalAlignment == 3)
            y = metrics.ascent();
        painter->drawText(QPointF(x, y), entity.text);
        painter->restore();
        break;
    }
    case DwgEntity::Type::Insert:
        break;
    }
}

} // namespace

DwgCanvas::DwgCanvas(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_watcher(this)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAntialiasing(true);
    connect(&m_watcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_watcher.result());
    });
}

DwgCanvas::~DwgCanvas() = default;

QUrl DwgCanvas::source() const { return m_source; }
bool DwgCanvas::loading() const { return m_loading; }
bool DwgCanvas::ready() const { return !m_scene.isNull() && m_errorMessage.isEmpty(); }
QString DwgCanvas::errorMessage() const { return m_errorMessage; }
QString DwgCanvas::statusMessage() const { return m_statusMessage; }
int DwgCanvas::zoomPercent() const
{
    const qreal fit = fittedScale();
    if (fit <= 0.0)
        return 100;
    const qreal percent = m_scale / fit * 100.0;
    if (!std::isfinite(percent))
        return 10000;
    return qRound(std::clamp(percent, 1.0, 10000.0));
}
int DwgCanvas::matchCount() const { return m_matches.size(); }
int DwgCanvas::currentMatch() const { return m_currentMatch + 1; }
QString DwgCanvas::currentMatchText() const
{
    if (!m_scene || m_currentMatch < 0 || m_currentMatch >= m_matches.size())
        return {};
    return m_scene->texts.at(m_matches.at(m_currentMatch)).text;
}

void DwgCanvas::setSource(const QUrl &source)
{
    if (m_source == source)
        return;
    m_source = source;
    ++m_generation;
    m_scene.reset();
    m_matches.clear();
    m_currentMatch = -1;
    m_errorMessage.clear();
    m_statusMessage.clear();
    emit sourceChanged();
    emit matchesChanged();
    update();
    startLoad();
}

void DwgCanvas::startLoad()
{
    if (m_watcher.isRunning() || m_source.isEmpty())
        return;
    if (!m_source.isLocalFile()) {
        m_errorMessage = tr("DWG 浏览仅支持本地文件。");
        emit stateChanged();
        return;
    }
    m_loading = true;
    emit stateChanged();
    const QString path = m_source.toLocalFile();
    const int generation = m_generation;
    m_watcher.setFuture(QtConcurrent::run([path, generation] {
        return loadDrawing(path, generation);
    }));
}

DwgCanvas::LoadResult DwgCanvas::loadDrawing(const QString &path, int generation)
{
    LoadResult result;
    result.generation = generation;
    const QString converter = converterPath();
    if (converter.isEmpty()) {
        result.error = tr("未找到开源 DWG 解码器 LibreDWG。请安装 dwg2dxf，或设置 POWERCOMM_LIBREDWG_DWG2DXF。");
        return result;
    }

    QTemporaryDir temporaryDirectory;
    if (!temporaryDirectory.isValid()) {
        result.error = tr("无法创建 DWG 浏览临时目录。");
        return result;
    }
    const QString outputPath = temporaryDirectory.filePath(QStringLiteral("drawing.dxf"));
    QProcess process;
    process.setProgram(converter);
    process.setArguments({QStringLiteral("-y"), QStringLiteral("-o"), outputPath, path});
    process.start();
    if (!process.waitForStarted(5000)) {
        result.error = tr("无法启动 LibreDWG：%1").arg(process.errorString());
        return result;
    }
    if (!process.waitForFinished(120000)) {
        process.kill();
        process.waitForFinished(3000);
        result.error = tr("DWG 解码超过 120 秒，已停止。");
        return result;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0
        || !QFileInfo::exists(outputPath)) {
        QString detail = QString::fromLocal8Bit(process.readAllStandardError()).simplified();
        if (detail.size() > 240)
            detail = detail.left(240) + QStringLiteral("…");
        result.error = detail.isEmpty() ? tr("LibreDWG 无法解码此 DWG 文件。")
                                        : tr("LibreDWG 解码失败：%1").arg(detail);
        return result;
    }

    DwgSceneLoadResult parsed = DwgSceneReader::readDxf(outputPath);
    if (!parsed.error.isEmpty()) {
        result.error = parsed.error;
        return result;
    }
    result.scene = QSharedPointer<DwgScene>::create(std::move(parsed.scene));
    result.status = tr("已加载 %1 个图元、%2 个可搜索文字。")
                        .arg(result.scene->displayedEntityCount)
                        .arg(result.scene->texts.size());
    if (result.scene->unsupportedEntityCount > 0) {
        result.status += tr(" %1 个对象未参与显示。")
                             .arg(result.scene->unsupportedEntityCount);
    }
    return result;
}

void DwgCanvas::applyLoadResult(const LoadResult &result)
{
    m_loading = false;
    if (result.generation == m_generation) {
        m_scene = result.scene;
        m_errorMessage = result.error;
        m_statusMessage = result.status;
        if (m_scene) {
            m_center = m_scene->bounds.center();
            m_fitWhenSized = true;
            fitToWindow();
            setSearchText(m_searchText);
        }
        update();
    }
    emit stateChanged();
    if (result.generation != m_generation)
        startLoad();
}

qreal DwgCanvas::fittedScale() const
{
    if (!m_scene || width() <= 1.0 || height() <= 1.0
        || m_scene->bounds.width() <= 0.0 || m_scene->bounds.height() <= 0.0)
        return 0.0;
    return 0.92 * std::min(width() / m_scene->bounds.width(),
                           height() / m_scene->bounds.height());
}

void DwgCanvas::fitToWindow()
{
    const qreal fit = fittedScale();
    if (fit <= 0.0) {
        m_fitWhenSized = true;
        return;
    }
    m_fitWhenSized = false;
    m_center = m_scene->bounds.center();
    m_scale = fit;
    emit viewChanged();
    update();
}

void DwgCanvas::zoomBy(qreal factor)
{
    const qreal fit = fittedScale();
    if (!ready() || fit <= 0.0 || factor <= 0.0)
        return;
    m_scale = std::clamp(m_scale * factor, fit * 0.05, fit * 500.0);
    emit viewChanged();
    update();
}

void DwgCanvas::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized && !m_matches.isEmpty())
        return;
    m_searchText = normalized;
    m_matches.clear();
    m_currentMatch = -1;
    if (m_scene && !normalized.isEmpty()) {
        for (int index = 0; index < m_scene->texts.size(); ++index) {
            if (m_scene->texts.at(index).text.contains(normalized, Qt::CaseInsensitive))
                m_matches.append(index);
        }
    }
    emit matchesChanged();
    update();
}

void DwgCanvas::selectNextMatch(int direction)
{
    if (m_matches.isEmpty())
        return;
    const int step = direction < 0 ? -1 : 1;
    m_currentMatch = (m_currentMatch + step + m_matches.size()) % m_matches.size();
    locateCurrentMatch();
    emit matchesChanged();
}

void DwgCanvas::locateCurrentMatch()
{
    if (!m_scene || m_currentMatch < 0 || m_currentMatch >= m_matches.size())
        return;
    const DwgTextHit &hit = m_scene->texts.at(m_matches.at(m_currentMatch));
    m_center = hit.position;
    const qreal fit = fittedScale();
    if (fit > 0.0) {
        const qreal readableTextScale = 28.0 / std::max(0.01, hit.height);
        m_scale = std::clamp(std::max(m_scale, readableTextScale),
                             fit * 0.05, std::max(fit * 500.0, readableTextScale));
    }
    emit viewChanged();
    update();
}

QTransform DwgCanvas::screenTransform() const
{
    QTransform transform;
    transform.translate(width() / 2.0, height() / 2.0);
    transform.scale(m_scale, -m_scale);
    transform.translate(-m_center.x(), -m_center.y());
    return transform;
}

QPointF DwgCanvas::screenToWorld(const QPointF &point) const
{
    bool invertible = false;
    const QTransform inverse = screenTransform().inverted(&invertible);
    return invertible ? inverse.map(point) : m_center;
}

void DwgCanvas::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), QColor(QStringLiteral("#111a36")));
    if (!ready())
        return;
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);
    const QTransform screen = screenTransform();
    const QTransform identity;
    for (const DwgEntity &entity : std::as_const(m_scene->entities))
        drawEntity(painter, entity, *m_scene, screen, identity, 0);

    if (m_currentMatch >= 0 && m_currentMatch < m_matches.size()) {
        const DwgTextHit &hit = m_scene->texts.at(m_matches.at(m_currentMatch));
        const QPointF position = screen.map(hit.position);
        const qreal height = std::clamp(hit.height * m_scale, 12.0, 90.0);
        const qreal highlightWidth = std::clamp(
            height * std::max<qsizetype>(2, hit.text.size()) * 0.65,
            42.0, this->width() * 0.75);
        const QRectF highlight(position.x() - 8.0, position.y() - height - 8.0,
                               highlightWidth + 16.0, height + 16.0);
        painter->resetTransform();
        painter->setBrush(QColor(255, 191, 0, 55));
        painter->setPen(QPen(QColor(QStringLiteral("#ffbf00")), 2.5));
        painter->drawRoundedRect(highlight, 5.0, 5.0);
        painter->setBrush(QColor(QStringLiteral("#ffbf00")));
        painter->drawEllipse(position, 4.0, 4.0);
    }
}

void DwgCanvas::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (m_fitWhenSized && newGeometry.width() > 1.0 && newGeometry.height() > 1.0)
        fitToWindow();
}

void DwgCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!ready() || event->button() != Qt::LeftButton)
        return;
    m_dragging = true;
    m_lastMousePosition = event->position();
    setCursor(QCursor(Qt::ClosedHandCursor));
    event->accept();
}

void DwgCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging || m_scale <= 0.0)
        return;
    const QPointF delta = event->position() - m_lastMousePosition;
    m_center -= QPointF(delta.x() / m_scale, -delta.y() / m_scale);
    m_lastMousePosition = event->position();
    update();
    event->accept();
}

void DwgCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        unsetCursor();
        event->accept();
    }
}

void DwgCanvas::wheelEvent(QWheelEvent *event)
{
    if (!ready())
        return;
    const QPointF before = screenToWorld(event->position());
    const qreal factor = std::pow(1.15, event->angleDelta().y() / 120.0);
    zoomBy(factor);
    const QPointF after = screenToWorld(event->position());
    m_center += before - after;
    update();
    event->accept();
}
