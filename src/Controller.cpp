#include "Controller.h"

#include <QApplication>
#include <QCursor>
#include <QPainter>
#include <QScreen>
#include <QSettings>

namespace {
QIcon trayIcon()
{
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(40, 40, 40));
    painter.drawEllipse(2, 2, 60, 60);
    painter.setBrush(QColor(255, 214, 90));
    painter.drawEllipse(18, 18, 28, 28);
    return QIcon(pixmap);
}
}

Controller::Controller(QObject *parent)
    : QObject(parent)
{
    load();

    const struct {
        Action action;
        const char *label;
        char key;
    } entries[] = {
        {Toggle, "On / off", 'l'},
        {NextMode, "Next mode (circle, band, areas)", 'm'},
        {EditAreas, "Draw areas", 'a'},
        {ClearAreas, "Clear areas", 'c'},
        {Grow, "Bigger", '='},
        {Shrink, "Smaller", '-'},
        {Darker, "Darker", '0'},
        {Lighter, "Lighter", '9'},
        {Quit, "Quit", 'q'},
    };

    QStringList taken;
    for (const auto &entry : entries) {
        const QString shortcut = QStringLiteral("Ctrl+Alt+%1").arg(QChar(entry.key).toUpper());
        if (entry.action == Quit)
            m_menu.addSeparator();
        QAction *action = m_menu.addAction(tr(entry.label) + QLatin1Char('\t') + shortcut);
        connect(action, &QAction::triggered, this, [this, id = entry.action] { run(id); });
        if (!m_hotkeys.add(entry.action, entry.key))
            taken << shortcut;
    }
    connect(&m_hotkeys, &Hotkeys::activated, this, &Controller::run);

    m_tray.setIcon(trayIcon());
    m_tray.setToolTip(QStringLiteral("Spotlight Pointer"));
    m_tray.setContextMenu(&m_menu);
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            run(Toggle);
    });
    m_tray.show();
    if (!taken.isEmpty())
        m_tray.showMessage(QStringLiteral("Spotlight Pointer"),
                           tr("Shortcuts already in use: %1").arg(taken.join(QStringLiteral(", "))));

    connect(qApp, &QGuiApplication::screenAdded, this, &Controller::rebuildOverlays);
    connect(qApp, &QGuiApplication::screenRemoved, this, &Controller::rebuildOverlays);
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &Controller::track);

    rebuildOverlays();
    setActive(true);
}

Controller::~Controller()
{
    save();
    qDeleteAll(m_overlays);
}

void Controller::run(int action)
{
    switch (action) {
    case Toggle:
        setActive(!m_active);
        break;
    case NextMode:
        m_state.mode = static_cast<Mode>((static_cast<int>(m_state.mode) + 1) % 3);
        setActive(true);
        break;
    case EditAreas:
        setActive(true);
        setEditing(!m_state.editing);
        break;
    case ClearAreas:
        m_state.areas.clear();
        break;
    case Grow:
        resize(1);
        break;
    case Shrink:
        resize(-1);
        break;
    case Darker:
        m_state.dim = qMin(m_state.dim + 20, 240);
        break;
    case Lighter:
        m_state.dim = qMax(m_state.dim - 20, 40);
        break;
    case Quit:
        qApp->quit();
        return;
    }
    repaintAll();
}

void Controller::rebuildOverlays()
{
    for (Overlay *overlay : m_overlays)
        overlay->deleteLater();
    m_overlays.clear();
    m_state.editing = false;
    m_state.draft = QRect();

    const auto screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        auto *overlay = new Overlay(screen, m_state);
        connect(screen, &QScreen::geometryChanged, overlay,
                [overlay](const QRect &geometry) { overlay->setGeometry(geometry); });
        connect(overlay, &Overlay::areaDrafted, this, [this](const QRect &area) {
            m_state.draft = area;
            repaintAll();
        });
        connect(overlay, &Overlay::areaFinished, this, [this](const QRect &area) {
            m_state.draft = QRect();
            if (area.width() > 8 && area.height() > 8)
                m_state.areas.append(area);
            repaintAll();
        });
        connect(overlay, &Overlay::areaRemoveRequested, this, [this](const QPoint &pos) {
            for (int i = m_state.areas.size() - 1; i >= 0; --i) {
                if (m_state.areas.at(i).contains(pos)) {
                    m_state.areas.removeAt(i);
                    break;
                }
            }
            repaintAll();
        });
        connect(overlay, &Overlay::editingDone, this, [this] {
            setEditing(false);
            repaintAll();
        });
        m_overlays.append(overlay);
        if (m_active)
            overlay->show();
    }
}

void Controller::setActive(bool active)
{
    if (m_active == active)
        return;
    if (!active)
        setEditing(false);
    m_active = active;
    m_state.cursor = QCursor::pos();
    for (Overlay *overlay : m_overlays)
        overlay->setVisible(active);
    if (active)
        m_timer.start();
    else
        m_timer.stop();
}

void Controller::setEditing(bool editing)
{
    if (m_state.editing == editing)
        return;
    m_state.editing = editing;
    m_state.draft = QRect();
    for (Overlay *overlay : m_overlays)
        overlay->setEditing(editing);
}

void Controller::resize(int direction)
{
    if (m_state.mode == Mode::Circle)
        m_state.radius = qBound(40, m_state.radius + direction * 20, 600);
    else if (m_state.mode == Mode::Band)
        m_state.bandHeight = qBound(30, m_state.bandHeight + direction * 15, 500);
}

void Controller::repaintAll()
{
    for (Overlay *overlay : m_overlays)
        overlay->update();
}

void Controller::track()
{
    const QPoint now = QCursor::pos();
    if (now == m_state.cursor)
        return;
    const QPoint before = m_state.cursor;
    m_state.cursor = now;
    for (Overlay *overlay : m_overlays)
        overlay->cursorMoved(before, now);
}

void Controller::load()
{
    const QSettings settings;
    m_state.mode = static_cast<Mode>(qBound(0, settings.value("mode", 0).toInt(), 2));
    m_state.radius = qBound(40, settings.value("radius", m_state.radius).toInt(), 600);
    m_state.bandHeight = qBound(30, settings.value("bandHeight", m_state.bandHeight).toInt(), 500);
    m_state.dim = qBound(40, settings.value("dim", m_state.dim).toInt(), 240);
}

void Controller::save() const
{
    QSettings settings;
    settings.setValue("mode", static_cast<int>(m_state.mode));
    settings.setValue("radius", m_state.radius);
    settings.setValue("bandHeight", m_state.bandHeight);
    settings.setValue("dim", m_state.dim);
}
