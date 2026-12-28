#include "gain.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include <cstdlib>

int main(int argc, char *argv[])
{
    QGuiApplication app{argc, argv};
    Gain gain; // Constructed before the engine, destroyed after its QML objects.
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"gain", QVariant::fromValue(&gain)}});
    engine.loadFromModule("SignalBench", "Main");
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    return app.exec();
}
