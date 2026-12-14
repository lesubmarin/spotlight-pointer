#include "Overlay.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>

Overlay::Overlay(QScreen *screen, const State &state)
    : m_state(state)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool
                   | Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus
                   | Qt::X11BypassWindowManagerHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setScreen(screen);
    setGeometry(screen->geometry());
}

void Overlay::setEditing(bool editing)
{
    const bool visible = isVisible();
    m_dragging = false;
    setWindowFlag(Qt::WindowTransparentForInput, !editing);
    setWindowFlag(Qt::WindowDoesNotAcceptFocus, !editing);
    setCursor(editing ? Qt::CrossCursor : Qt::ArrowCursor);
    if (visible) {
        show();
        if (editing) {
            raise();
            activateWindow();
            grabKeyboard();
        } else {
            releaseKeyboard();
        }
    }
}

QRect Overlay::litRect(const QPoint &globalCursor) const
{
    const QPoint p = mapFromGlobal(globalCursor);
    if (m_state.mode == Mode::Circle) {
        const int r = m_state.radius;
        return QRect(p.x() - r, p.y() - r, 2 * r, 2 * r);
    }
    if (m_state.mode == Mode::Band)
        return QRect(0, p.y() - m_state.bandHeight / 2, width(), m_state.bandHeight);
    return QRect();
}

void Overlay::cursorMoved(const QPoint &from, const QPoint &to)
{
    if (m_state.mode == Mode::AreasOnly || m_state.editing)
        return;
    update(litRect(from).adjusted(-2, -2, 2, 2));
    update(litRect(to).adjusted(-2, -2, 2, 2));
}

void Overlay::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    const int dim = m_state.editing ? qMin(m_state.dim, 120) : m_state.dim;
    painter.fillRect(rect(), QColor(0, 0, 0, dim));

    painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);

    const QRect lit = litRect(m_state.cursor);
    if (!m_state.editing && m_state.mode == Mode::Circle) {
        QRadialGradient gradient(QRectF(lit).center(), m_state.radius);
        gradient.setColorAt(0.0, Qt::black);
        gradient.setColorAt(0.8, Qt::black);
        gradient.setColorAt(1.0, Qt::transparent);
        painter.setBrush(gradient);
        painter.drawEllipse(lit);
    } else if (!m_state.editing && m_state.mode == Mode::Band) {
        QLinearGradient gradient(lit.topLeft(), lit.bottomLeft());
        gradient.setColorAt(0.0, Qt::transparent);
        gradient.setColorAt(0.15, Qt::black);
        gradient.setColorAt(0.85, Qt::black);
        gradient.setColorAt(1.0, Qt::transparent);
        painter.fillRect(lit, gradient);
    }

    const QPoint offset = mapFromGlobal(QPoint(0, 0));
    for (const QRect &area : m_state.areas)
        painter.fillRect(area.translated(offset), Qt::black);

    if (m_state.editing) {
        if (!m_state.draft.isNull())
            painter.fillRect(m_state.draft.translated(offset), Qt::black);

        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter.setBrush(QColor(0, 0, 0, 1));
        painter.setPen(QPen(QColor(255, 255, 255), 1, Qt::DashLine));
        for (const QRect &area : m_state.areas)
            painter.drawRect(area.translated(offset));
        if (!m_state.draft.isNull())
            painter.drawRect(m_state.draft.translated(offset));

        painter.setPen(Qt::white);
        painter.drawText(rect().adjusted(0, 24, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
                         tr("Drag to light an area. Right-click removes it. Esc or Enter to finish."));
    }
}

void Overlay::mousePressEvent(QMouseEvent *event)
{
    const QPoint pos = event->globalPosition().toPoint();
    if (event->button() == Qt::LeftButton) {
        m_dragStart = pos;
        m_dragging = true;
    } else if (event->button() == Qt::RightButton) {
        emit areaRemoveRequested(pos);
    }
}

void Overlay::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging)
        emit areaDrafted(QRect(m_dragStart, event->globalPosition().toPoint()).normalized());
}

void Overlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_dragging)
        return;
    m_dragging = false;
    emit areaFinished(QRect(m_dragStart, event->globalPosition().toPoint()).normalized());
}

void Overlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Return
        || event->key() == Qt::Key_Enter)
        emit editingDone();
}
