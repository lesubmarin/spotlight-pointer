#pragma once

#include <QList>
#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <QTimer>

#include "Hotkeys.h"
#include "Overlay.h"
#include "State.h"

class Controller : public QObject {
    Q_OBJECT
public:
    explicit Controller(QObject *parent = nullptr);
    ~Controller() override;

private:
    enum Action { Toggle = 1, NextMode, EditAreas, ClearAreas, Grow, Shrink, Darker, Lighter, Quit };

    void run(int action);
    void rebuildOverlays();
    void setActive(bool active);
    void setEditing(bool editing);
    void resize(int direction);
    void repaintAll();
    void track();
    void load();
    void save() const;

    State m_state;
    bool m_active = false;
    QList<Overlay *> m_overlays;
    Hotkeys m_hotkeys;
    QMenu m_menu;
    QSystemTrayIcon m_tray;
    QTimer m_timer;
};
