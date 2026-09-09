#pragma once

#include "dwgscene.h"

#include <QFutureWatcher>
#include <QQuickPaintedItem>
#include <QSharedPointer>
#include <QUrl>

class DwgCanvas : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY stateChanged)
    Q_PROPERTY(int zoomPercent READ zoomPercent NOTIFY viewChanged)
    Q_PROPERTY(int matchCount READ matchCount NOTIFY matchesChanged)
    Q_PROPERTY(int currentMatch READ currentMatch NOTIFY matchesChanged)
    Q_PROPERTY(QString currentMatchText READ currentMatchText NOTIFY matchesChanged)

public:
    explicit DwgCanvas(QQuickItem *parent = nullptr);
    ~DwgCanvas() override;

    QUrl source() const;
    void setSource(const QUrl &source);
    bool loading() const;
    bool ready() const;
    QString errorMessage() const;
    QString statusMessage() const;
    int zoomPercent() const;
    int matchCount() const;
    int currentMatch() const;
    QString currentMatchText() const;

    Q_INVOKABLE void fitToWindow();
    Q_INVOKABLE void zoomBy(qreal factor);
    Q_INVOKABLE void setSearchText(const QString &text);
    Q_INVOKABLE void selectNextMatch(int direction = 1);

    void paint(QPainter *painter) override;

signals:
    void sourceChanged();
    void stateChanged();
    void viewChanged();
    void matchesChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct LoadResult {
        int generation = 0;
        QSharedPointer<DwgScene> scene;
        QString error;
        QString status;
    };

    static LoadResult loadDrawing(const QString &path, int generation);
    void startLoad();
    void applyLoadResult(const LoadResult &result);
    qreal fittedScale() const;
    QTransform screenTransform() const;
    QPointF screenToWorld(const QPointF &point) const;
    void locateCurrentMatch();

    QFutureWatcher<LoadResult> m_watcher;
    QUrl m_source;
    QSharedPointer<DwgScene> m_scene;
    QString m_errorMessage;
    QString m_statusMessage;
    QString m_searchText;
    QVector<int> m_matches;
    QPointF m_center;
    QPointF m_lastMousePosition;
    qreal m_scale = 1.0;
    int m_currentMatch = -1;
    int m_generation = 0;
    bool m_loading = false;
    bool m_dragging = false;
    bool m_fitWhenSized = false;
};
