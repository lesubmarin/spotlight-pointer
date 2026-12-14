#include <QApplication>
#include <QDir>
#include <QLockFile>

#include "Controller.h"

int main(int argc, char *argv[])
{
#ifdef Q_OS_LINUX
    qputenv("QT_QPA_PLATFORM", "xcb");
#endif
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("spotlight-pointer"));
    app.setApplicationName(QStringLiteral("spotlight-pointer"));
    app.setQuitOnLastWindowClosed(false);

    QLockFile lock(QDir::temp().filePath(QStringLiteral("spotlight-pointer.lock")));
    if (!lock.tryLock())
        return 0;

    Controller controller;
    return app.exec();
}
