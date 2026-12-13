#include "gamewidget.h"

#include <QApplication>
#include <QScreen>

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("AircraftWarCourse"));
    QApplication::setApplicationName(QStringLiteral("AircraftWar"));

    GameWidget window;
    QSize size(1152, 720);
    if (QScreen *screen = app.primaryScreen()) {
        const QSize available = screen->availableGeometry().size();
        size.scale(qMin(1152, available.width() * 9 / 10),
                   qMin(720, available.height() * 9 / 10), Qt::KeepAspectRatio);
    }
    window.resize(size);
    window.show();
    return app.exec();
}
