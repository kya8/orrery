#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <cstdlib>

static bool check_labels(QObject &window)
{
    auto *call_sign = window.findChild<QObject *>("callSign");
    auto *status = window.findChild<QObject *>("statusLabel");
    if (!call_sign || !status || call_sign->property("text") != window.property("station")) {
        qCritical("Keep both named labels and show the station name.");
        return false;
    }

    const auto initial = status->property("text");
    window.setProperty("online", false);
    if (initial == status->property("text")) {
        qCritical("The status text should change when the station goes offline.");
        return false;
    }
    return true;
}

int main(int argc, char *argv[])
{
    QGuiApplication app{argc, argv};
    QQmlApplicationEngine engine;
    engine.loadFromModule("Lab.Console", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    if (app.arguments().contains("--check"))
        return check_labels(*engine.rootObjects().constFirst()) ? EXIT_SUCCESS : EXIT_FAILURE;
    return app.exec();
}
