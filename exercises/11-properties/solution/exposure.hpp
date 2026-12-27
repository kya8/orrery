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
        const auto bounded = std::clamp(value, 1, 90);
        if (bounded == seconds_)
            return;

        seconds_ = bounded;
        emit secondsChanged();
    }

signals:
    void secondsChanged();

private:
    int seconds_ = 15;
};
