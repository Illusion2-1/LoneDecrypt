#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTimer>

#include <cstdlib>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("LoneDecrypt"));
    QCoreApplication::setOrganizationName(QStringLiteral("LoneDecrypt"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LONEDECRYPT_VERSION));
    QGuiApplication::setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    // Keep native system-bar icons readable against the terminal's dark background.
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    // A cross-platform style that allows every control to be customized in QML.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("LoneDecrypt application"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption smokeTestOption(
        QStringLiteral("smoke-test"),
        QStringLiteral("Exit successfully after the first rendered frame."));
    parser.addOption(smokeTestOption);
    parser.process(app);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); },
                     Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("LoneDecrypt"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty()) {
        return EXIT_FAILURE;
    }

    if (parser.isSet(smokeTestOption)) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (window == nullptr) {
            qCritical("The root QML object must be a window.");
            return EXIT_FAILURE;
        }

        QObject::connect(window, &QQuickWindow::frameSwapped,
                         &app, [] { QCoreApplication::exit(EXIT_SUCCESS); },
                         Qt::QueuedConnection);
        QTimer::singleShot(10000, &app, [] {
            qCritical("Startup timed out before the first rendered frame.");
            QCoreApplication::exit(EXIT_FAILURE);
        });
    }

    return app.exec();
}
