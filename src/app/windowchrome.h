#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QQuickWindow>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class WindowChrome : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    Q_PROPERTY(QQuickItem *titleBarItem READ titleBarItem WRITE setTitleBarItem NOTIFY titleBarItemChanged)
    Q_PROPERTY(QQuickItem *maximizeButtonItem READ maximizeButtonItem WRITE setMaximizeButtonItem
                   NOTIFY maximizeButtonItemChanged)
    Q_PROPERTY(QVariantList interactiveItems READ interactiveItems WRITE setInteractiveItems
                   NOTIFY interactiveItemsChanged)
    Q_PROPERTY(bool nativeChromeAvailable READ nativeChromeAvailable CONSTANT)
    Q_PROPERTY(bool darkFrame READ darkFrame WRITE setDarkFrame NOTIFY darkFrameChanged)
    Q_PROPERTY(bool maximizeButtonHovered READ maximizeButtonHovered
                   NOTIFY maximizeButtonHoveredChanged)

public:
    explicit WindowChrome(QObject *parent = nullptr);
    ~WindowChrome() override;

    QQuickWindow *window() const;
    void setWindow(QQuickWindow *window);

    QQuickItem *titleBarItem() const;
    void setTitleBarItem(QQuickItem *item);

    QQuickItem *maximizeButtonItem() const;
    void setMaximizeButtonItem(QQuickItem *item);

    QVariantList interactiveItems() const;
    void setInteractiveItems(const QVariantList &items);

    bool nativeChromeAvailable() const;
    bool darkFrame() const;
    void setDarkFrame(bool dark);
    bool maximizeButtonHovered() const;

    Q_INVOKABLE QPointF pointerGlobalPosition() const;
    Q_INVOKABLE QRectF pointerWindowGeometry() const;
    Q_INVOKABLE void setWindowGeometry(const QRect &geometry);
    Q_INVOKABLE void toggleMaximized();

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void windowChanged();
    void titleBarItemChanged();
    void maximizeButtonItemChanged();
    void interactiveItemsChanged();
    void darkFrameChanged();
    void nonClientPressed();
    void maximizeButtonHoveredChanged();

private:
    void applyNativeStyle();
    bool containsItem(const QQuickItem *item, const QPointF &scenePosition) const;
    void setMaximizeButtonHovered(bool hovered);

    QPointer<QQuickWindow> m_window;
    QPointer<QQuickItem> m_titleBarItem;
    QPointer<QQuickItem> m_maximizeButtonItem;
    QVariantList m_interactiveItems;
    WId m_windowId = 0;
    bool m_filterInstalled = false;
    bool m_darkFrame = false;
    bool m_maximizeButtonHovered = false;
    QPointF m_pointerGlobalPosition;
    QPointF m_pointerWindowPosition;
    QRect m_manualGeometry;
    bool m_manualGeometryValid = false;
    bool m_manualGeometryPending = false;
#if defined(Q_OS_LINUX) && QT_CONFIG(xcb)
    WId m_xcbWindowId = 0;
    quint32 m_xcbRoot = 0;
    quint32 m_xcbWmState = 0;
    quint32 m_xcbMaximizedHorizontal = 0;
    quint32 m_xcbMaximizedVertical = 0;
#endif
};
