#include "beacon.hpp"

#include <QCoreApplication>
#include <QTimer>

#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char *argv[])
{
    QCoreApplication app{argc, argv};
    Beacon beacon;
    std::vector<int> log;

    const auto receive = [&](int sequence) {
        std::cout << "received " << sequence << '\n';
        log.push_back(sequence);
    };
    // TODO Connect Beacon::pulse to receive with app as the context.
    // Delivery must happen after send() returns, even on this one thread.

    QTimer::singleShot(0, &app, [&] {
        beacon.send(7);
        beacon.send(9);
        std::cout << "both sends returned\n";
        log.push_back(0);

        // Post the verdict behind the two deliveries. No sleeps or polling.
        QMetaObject::invokeMethod(&app, [&] {
            if (log == std::vector{0, 7, 9}) {
                std::cout << "Both pulses arrived in order.\n";
                app.quit();
            } else {
                std::cerr << "Expected both sends to return before receiving 7, then 9.\n";
                app.exit(EXIT_FAILURE);
            }
        }, Qt::QueuedConnection);
    });
    return app.exec();
}
