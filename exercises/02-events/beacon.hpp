#pragma once

#include <QObject>

class Beacon : public QObject {
    Q_OBJECT

public:
    void send(int sequence) { emit pulse(sequence); }

signals:
    void pulse(int sequence);
};
