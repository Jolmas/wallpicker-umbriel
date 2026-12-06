#include "WallpaperController.h"

#ifdef HAVE_LAYERSHELLQT
#include <LayerShellQt/Window>
#endif

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QStandardPaths>

#include <cstdio>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("umbriel-wallpicker"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setDesktopFileName(QStringLiteral("umbriel-wallpicker"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Wallpaper picker overlay for Umbriel/wayland"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption benchmarkOpt(QStringLiteral("benchmark"), QStringLiteral("Measure cached wallpaper index load time and exit."));
    parser.addOption(benchmarkOpt);
    parser.process(app);

    if (parser.isSet(benchmarkOpt)) {
        QElapsedTimer timer;
        timer.start();
        WallpaperController controller;
        std::printf("Indexed %d wallpapers (cached) in %.2f ms\n",
                    controller.wallpaperCount(),
                    timer.nsecsElapsed() / 1e6);
        return 0;
    }

    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty())
        runtimeDir = QDir::tempPath();
    const QByteArray lockPath = (runtimeDir + QStringLiteral("/umbriel-wallpicker.lock")).toUtf8();

    const int lockFd = ::open(lockPath.constData(), O_CREAT | O_RDWR, 0600);
    if (lockFd < 0 || ::flock(lockFd, LOCK_EX | LOCK_NB) != 0) {
        if (lockFd >= 0)
            ::close(lockFd);
        return 0;
    }

    WallpaperController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
    engine.loadFromModule(QStringLiteral("UmbrielWallpicker"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty()) {
        ::close(lockFd);
        return 1;
    }

    if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first())) {
#ifdef HAVE_LAYERSHELLQT
        if (auto *layerWin = LayerShellQt::Window::get(window)) {
            layerWin->setLayer(LayerShellQt::Window::LayerOverlay);
            layerWin->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorTop |
                LayerShellQt::Window::AnchorBottom |
                LayerShellQt::Window::AnchorLeft |
                LayerShellQt::Window::AnchorRight));
            layerWin->setExclusiveZone(-1);
            layerWin->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
            layerWin->setScope(QStringLiteral("umbriel-wallpicker"));
        }
#endif
        window->show();
    }

    controller.triggerInitialPreview();
    const int rc = app.exec();
    ::close(lockFd);
    return rc;
}
