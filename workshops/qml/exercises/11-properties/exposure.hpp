#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <algorithm>

class Exposure : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int seconds READ seconds WRITE set_seconds NOTIFY secondsChanged)

public:
    int seconds() const noexcept { return seconds_; }

    void set_seconds(int value)
    {
        // TODO: Clamp to [1, 90], skip unchanged values and notify observers.
        seconds_ = value;
    }

signals:
    void secondsChanged();

private:
    int seconds_ = 15;
};
