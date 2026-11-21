#include <QApplication>
#include <QStringList>
#include <QTimer>

#include "app/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("FudanCircuit"));
    QApplication::setOrganizationName(QStringLiteral("Fudan"));

    tsim::MainWindow window;
    window.show();

    const QStringList arguments = app.arguments();

    if (arguments.contains(QStringLiteral("--demo")))
    {
        window.buildDemoCircuit();
    }

    if (arguments.contains(QStringLiteral("--selftest")))
    {
        QTimer::singleShot(300, &app, [&app]() { app.quit(); });
        return app.exec();
    }

    const int screenshotIndex = arguments.indexOf(QStringLiteral("--screenshot"));
    if (screenshotIndex >= 0 && screenshotIndex + 1 < arguments.size())
    {
        const QString path = arguments.at(screenshotIndex + 1);
        QTimer::singleShot(500, &app, [&window, &app, path]() {
            window.grab().save(path);
            app.quit();
        });
    }

    return app.exec();
}
