#include "windowchrome.h"

#include <QCoreApplication>
#include <QTimer>

#include <cmath>
#include <utility>

#ifdef Q_OS_WIN
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <windowsx.h>
#  include <dwmapi.h>
#endif

WindowChrome::WindowChrome(QObject *parent)
    : QObject(parent)
{
}

WindowChrome::~WindowChrome()
{
    if (m_filterInstalled && QCoreApplication::instance())
        QCoreApplication::instance()->removeNativeEventFilter(this);
}

QQuickWindow *WindowChrome::window() const
{
    return m_window;
}

void WindowChrome::setWindow(QQuickWindow *window)
{
    if (m_window == window)
        return;

    if (m_window)
        disconnect(m_window, nullptr, this, nullptr);

    m_windowId = 0;
    m_window = window;
    emit windowChanged();

    if (!m_window)
        return;

    if (!m_filterInstalled) {
        QCoreApplication::instance()->installNativeEventFilter(this);
        m_filterInstalled = true;
    }

    connect(m_window, &QWindow::visibleChanged, this, [this] {
        if (m_window && m_window->isVisible())
            QTimer::singleShot(0, this, &WindowChrome::applyNativeStyle);
    });
    connect(m_window, &QWindow::screenChanged, this,
            [this] { QTimer::singleShot(0, this, &WindowChrome::applyNativeStyle); });
    connect(m_window, &QObject::destroyed, this, [this] { m_windowId = 0; });

    QTimer::singleShot(0, this, &WindowChrome::applyNativeStyle);
}

QQuickItem *WindowChrome::titleBarItem() const
{
    return m_titleBarItem;
}

void WindowChrome::setTitleBarItem(QQuickItem *item)
{
    if (m_titleBarItem == item)
        return;
    m_titleBarItem = item;
    emit titleBarItemChanged();
}

QQuickItem *WindowChrome::maximizeButtonItem() const
{
    return m_maximizeButtonItem;
}

void WindowChrome::setMaximizeButtonItem(QQuickItem *item)
{
    if (m_maximizeButtonItem == item)
        return;
    m_maximizeButtonItem = item;
    emit maximizeButtonItemChanged();
}

QVariantList WindowChrome::interactiveItems() const
{
    return m_interactiveItems;
}

void WindowChrome::setInteractiveItems(const QVariantList &items)
{
    if (m_interactiveItems == items)
        return;
    m_interactiveItems = items;
    emit interactiveItemsChanged();
}

bool WindowChrome::nativeChromeAvailable() const
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool WindowChrome::darkFrame() const
{
    return m_darkFrame;
}

void WindowChrome::setDarkFrame(bool dark)
{
    if (m_darkFrame == dark)
        return;
    m_darkFrame = dark;
    emit darkFrameChanged();
    applyNativeStyle();
}

bool WindowChrome::maximizeButtonHovered() const
{
    return m_maximizeButtonHovered;
}

bool WindowChrome::containsItem(const QQuickItem *item, const QPointF &scenePosition) const
{
    if (!item || !item->isVisible() || !item->isEnabled())
        return false;

    const QPointF localPosition = item->mapFromScene(scenePosition);
    return item->contains(localPosition);
}

void WindowChrome::setMaximizeButtonHovered(bool hovered)
{
    if (m_maximizeButtonHovered == hovered)
        return;
    m_maximizeButtonHovered = hovered;
    emit maximizeButtonHoveredChanged();
}

void WindowChrome::applyNativeStyle()
{
#ifdef Q_OS_WIN
    if (!m_window)
        return;

    const WId windowId = m_window->winId();
    const HWND hwnd = reinterpret_cast<HWND>(windowId);
    if (!hwnd)
        return;
    m_windowId = windowId;

    // Keep native sizing and the system menu while QML paints the chrome.
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style |= WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER
                     | SWP_NOACTIVATE);

    const MARGINS shadowMargins{1, 1, 1, 1};
    DwmExtendFrameIntoClientArea(hwnd, &shadowMargins);

    // 深色主题时让 DWM 边框、阴影与 Mica 材质进入深色渲染。
    const BOOL darkMode = m_darkFrame ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, static_cast<DWMWINDOWATTRIBUTE>(20), &darkMode,
                          sizeof(darkMode));

    const int cornerPreferenceRound = 2;
    DwmSetWindowAttribute(hwnd, static_cast<DWMWINDOWATTRIBUTE>(33),
                          &cornerPreferenceRound, sizeof(cornerPreferenceRound));

    // Attribute 38 enables the Windows 11 Mica backdrop.
    const int backdropMainWindow = 2;
    const HRESULT backdropResult = DwmSetWindowAttribute(
        hwnd, static_cast<DWMWINDOWATTRIBUTE>(38), &backdropMainWindow,
        sizeof(backdropMainWindow));

    if (FAILED(backdropResult)) {
        struct AccentPolicy {
            int state;
            int flags;
            DWORD gradientColor;
            int animationId;
        };
        struct WindowCompositionAttributeData {
            int attribute;
            void *data;
            SIZE_T size;
        };
        using SetWindowCompositionAttribute = BOOL(WINAPI *)(
            HWND, WindowCompositionAttributeData *);

        const auto setWindowCompositionAttribute =
            reinterpret_cast<SetWindowCompositionAttribute>(GetProcAddress(
                GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute"));
        if (setWindowCompositionAttribute) {
            // ABGR tint at roughly 85% opacity; tracks Theme windowBackground for the
            // light theme (#f3f8ff) and the dark palettes (#0a1128 standard). QML
            // repaints the window at 95% opacity, so this only tints the remainder.
            AccentPolicy policy{
                4, 2, m_darkFrame ? 0xD928110Au : 0xD9FFF8F3u, 0};
            WindowCompositionAttributeData data{19, &policy, sizeof(policy)};
            setWindowCompositionAttribute(hwnd, &data);
        }
    }
#endif
}

bool WindowChrome::nativeEventFilter(const QByteArray &eventType, void *message,
                                     qintptr *result)
{
#ifdef Q_OS_WIN
    if (!m_window || !message || !result
        || (eventType != "windows_generic_MSG" && eventType != "windows_dispatcher_MSG")) {
        return false;
    }

    auto *nativeMessage = static_cast<MSG *>(message);
    // Calling QWindow::winId() while CreateWindowEx is dispatching native
    // messages recursively starts another platform-window creation attempt.
    // Only handle messages after applyNativeStyle() has cached the created HWND.
    const HWND hwnd = reinterpret_cast<HWND>(m_windowId);
    if (!hwnd || nativeMessage->hwnd != hwnd)
        return false;

    switch (nativeMessage->message) {
    case WM_NCCALCSIZE: {
        if (!nativeMessage->wParam)
            break;

        auto *parameters = reinterpret_cast<NCCALCSIZE_PARAMS *>(nativeMessage->lParam);
        if (IsZoomed(hwnd)) {
            MONITORINFO monitorInfo{sizeof(MONITORINFO)};
            if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST),
                                &monitorInfo)) {
                parameters->rgrc[0] = monitorInfo.rcWork;
            }
        }
        *result = 0;
        return true;
    }
    case WM_GETMINMAXINFO: {
        auto *minMaxInfo = reinterpret_cast<MINMAXINFO *>(nativeMessage->lParam);
        MONITORINFO monitorInfo{sizeof(MONITORINFO)};
        if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST),
                            &monitorInfo)) {
            const RECT &workArea = monitorInfo.rcWork;
            const RECT &monitorArea = monitorInfo.rcMonitor;
            minMaxInfo->ptMaxPosition.x = workArea.left - monitorArea.left;
            minMaxInfo->ptMaxPosition.y = workArea.top - monitorArea.top;
            minMaxInfo->ptMaxSize.x = workArea.right - workArea.left;
            minMaxInfo->ptMaxSize.y = workArea.bottom - workArea.top;
        }
        const qreal scale = m_window->devicePixelRatio();
        minMaxInfo->ptMinTrackSize.x = static_cast<LONG>(
            std::ceil(m_window->minimumWidth() * scale));
        minMaxInfo->ptMinTrackSize.y = static_cast<LONG>(
            std::ceil(m_window->minimumHeight() * scale));
        *result = 0;
        return true;
    }
    case WM_NCHITTEST: {
        const POINT screenPosition{GET_X_LPARAM(nativeMessage->lParam),
                                   GET_Y_LPARAM(nativeMessage->lParam)};
        RECT windowRect{};
        GetWindowRect(hwnd, &windowRect);

        if (!IsZoomed(hwnd)) {
            const UINT dpi = GetDpiForWindow(hwnd);
            const int resizeBorder = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi)
                + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
            const bool left = screenPosition.x < windowRect.left + resizeBorder;
            const bool right = screenPosition.x >= windowRect.right - resizeBorder;
            const bool top = screenPosition.y < windowRect.top + resizeBorder;
            const bool bottom = screenPosition.y >= windowRect.bottom - resizeBorder;

            if (top && left) {
                *result = HTTOPLEFT;
                return true;
            }
            if (top && right) {
                *result = HTTOPRIGHT;
                return true;
            }
            if (bottom && left) {
                *result = HTBOTTOMLEFT;
                return true;
            }
            if (bottom && right) {
                *result = HTBOTTOMRIGHT;
                return true;
            }
            if (left) {
                *result = HTLEFT;
                return true;
            }
            if (right) {
                *result = HTRIGHT;
                return true;
            }
            if (top) {
                *result = HTTOP;
                return true;
            }
            if (bottom) {
                *result = HTBOTTOM;
                return true;
            }
        }

        POINT clientPosition = screenPosition;
        ScreenToClient(hwnd, &clientPosition);
        const qreal scale = m_window->devicePixelRatio();
        const QPointF scenePosition(clientPosition.x / scale, clientPosition.y / scale);

        if (containsItem(m_maximizeButtonItem, scenePosition)) {
            // Keep the custom control in the client area so Qt Quick receives
            // the complete press/release sequence and emits Button::clicked.
            // Returning HTMAXBUTTON here makes the system consume the click on
            // Qt frameless windows, leaving the visual QML button non-functional.
            setMaximizeButtonHovered(false);
            *result = HTCLIENT;
            return true;
        }

        setMaximizeButtonHovered(false);
        for (const QVariant &value : std::as_const(m_interactiveItems)) {
            auto *item = qobject_cast<QQuickItem *>(value.value<QObject *>());
            if (containsItem(item, scenePosition)) {
                *result = HTCLIENT;
                return true;
            }
        }

        if (containsItem(m_titleBarItem, scenePosition)) {
            *result = HTCAPTION;
            return true;
        }

        *result = HTCLIENT;
        return true;
    }
    case WM_NCMOUSEMOVE: {
        setMaximizeButtonHovered(nativeMessage->wParam == HTMAXBUTTON);
        TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT,
                                 hwnd, 0};
        TrackMouseEvent(&tracking);
        break;
    }
    case WM_MOUSEMOVE:
        setMaximizeButtonHovered(false);
        break;
    case WM_NCMOUSELEAVE:
    case WM_SIZE:
        setMaximizeButtonHovered(false);
        break;
    case WM_NCRBUTTONUP: {
        if (nativeMessage->wParam != HTCAPTION)
            break;

        HMENU systemMenu = GetSystemMenu(hwnd, FALSE);
        if (!systemMenu)
            break;

        const int command = TrackPopupMenu(
            systemMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
            GET_X_LPARAM(nativeMessage->lParam), GET_Y_LPARAM(nativeMessage->lParam),
            0, hwnd, nullptr);
        if (command)
            PostMessageW(hwnd, WM_SYSCOMMAND, command, 0);
        *result = 0;
        return true;
    }
    case WM_DWMCOMPOSITIONCHANGED:
        QTimer::singleShot(0, this, &WindowChrome::applyNativeStyle);
        break;
    default:
        break;
    }
#else
    Q_UNUSED(eventType)
    Q_UNUSED(message)
    Q_UNUSED(result)
#endif
    return false;
}
