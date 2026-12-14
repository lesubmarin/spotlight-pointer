#pragma once

#include <QWidget>

#include "State.h"

class Overlay : public QWidget {
    Q_OBJECT
public:
    Overlay(QScreen *screen, const State &state);
    void setEditing(bool editing);
    void cursorMoved(const QPoint &from, const QPoint &to);

signals:
    void areaDrafted(const QRect &area);
    void areaFinished(const QRect &area);
    void areaRemoveRequested(const QPoint &pos);
    void editingDone();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QRect litRect(const QPoint &globalCursor) const;

    const State &m_state;
    QPoint m_dragStart;
    bool m_dragging = false;
};
