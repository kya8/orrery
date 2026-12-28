#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <algorithm>

class Gain : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application supplies the shared gain control")
    Q_PROPERTY(int value READ value WRITE set_value NOTIFY valueChanged)

public:
    int value() const { return value_; }

    void set_value(int value)
    {
        value = std::clamp(value, 0, 100);
        if (value_ == value)
            return;
        value_ = value;
        emit valueChanged();
    }

signals:
    void valueChanged();

private:
    int value_ = 65;
};
