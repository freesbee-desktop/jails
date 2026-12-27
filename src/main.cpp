#include "backend/jail_backend.h"
#include "jails_controller.h"

#include <freesbee/application.h>

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QTranslator>

namespace {

bool loadTranslation(QTranslator &translator)
{
    const QLocale loc = QLocale::system();
    const QStringList dirs = {
        QStringLiteral(JAILS_BUILD_TRANSLATIONS),
        QStringLiteral(JAILS_INSTALL_TRANSLATIONS),
        QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
    };
    for (const QString &dir : dirs) {
        if (!QDir(dir).exists())
            continue;
        if (translator.load(loc, QStringLiteral("freesbee-jails"), QStringLiteral("_"), dir))
            return true;
    }
    return false;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-jails"));
    app.setApplicationVersion(QStringLiteral(JAILS_VERSION));
    app.setOrganizationName(QStringLiteral("Freesbee"));
    app.setDesktopFileName(QStringLiteral("freesbee-jails"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Freesbee/Jails/assets/icons/freesbee-jails.svg")));

    QTranslator translator;
    if (loadTranslation(translator))
        app.installTranslator(&translator);

    app.setApplicationDisplayName(QCoreApplication::translate("main", "Jails"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QCoreApplication::translate("main", "Inspect FreeBSD jails, networks, datasets, and processes on Freesbee."));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption demoOpt(
        QStringLiteral("demo"),
        QCoreApplication::translate("main", "Run with deterministic sample FreeBSD jails."));
    QCommandLineOption demoEmptyOpt(
        QStringLiteral("demo-empty"),
        QCoreApplication::translate("main", "Run with an empty sample system (no jails)."));
    QCommandLineOption darkOpt(
        QStringLiteral("dark"),
        QCoreApplication::translate("main", "Start in dark mode."));
    QCommandLineOption tabOpt(
        QStringLiteral("tab"),
        QCoreApplication::translate("main", "Initial detail tab: overview, processes, or config."),
        QStringLiteral("tab"),
        QStringLiteral("overview"));
    QCommandLineOption jailOpt(
        QStringLiteral("jail"),
        QCoreApplication::translate("main", "Select a jail by name on startup."),
        QStringLiteral("name"));

    parser.addOption(demoOpt);
    parser.addOption(demoEmptyOpt);
    parser.addOption(darkOpt);
    parser.addOption(tabOpt);
    parser.addOption(jailOpt);
    parser.process(app);

    const bool demoMode = parser.isSet(demoOpt);
    const bool demoEmpty = parser.isSet(demoEmptyOpt);
    const bool startDark = parser.isSet(darkOpt);

    QString initialTab = parser.value(tabOpt).trimmed().toLower();
    if (initialTab != QStringLiteral("overview") &&
        initialTab != QStringLiteral("processes") &&
        initialTab != QStringLiteral("config")) {
        initialTab = QStringLiteral("overview");
    }

    auto backend = freesbee::jails::createJailBackend(demoMode, demoEmpty);
    JailsController controller(std::move(backend), startDark, initialTab, parser.value(jailOpt).trimmed());

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(1); },
        Qt::QueuedConnection);

    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    engine.loadFromModule(QStringLiteral("Freesbee.Jails"), QStringLiteral("Main"));

    return app.exec();
}
