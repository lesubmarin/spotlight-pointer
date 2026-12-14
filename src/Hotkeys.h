#pragma once

#include <QAbstractNativeEventFilter>
#include <QList>
#include <QObject>

class Hotkeys : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit Hotkeys(QObject *parent = nullptr);
    ~Hotkeys() override;

    bool add(int id, char key);
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;

signals:
    void activated(int id);

private:
    struct Grab {
        int id;
        int code;
    };
    QList<Grab> m_grabs;
};
