#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

class Moon : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double period READ period CONSTANT)
    Q_PROPERTY(double day READ day WRITE set_day NOTIFY dayChanged)
    Q_PROPERTY(double illumination READ illumination NOTIFY dayChanged)
    Q_PROPERTY(QString phase READ phase NOTIFY dayChanged)

public:
    using QObject::QObject;

    double period() const { return 29.53; }
    double day() const { return day_; }

    void set_day(double value)
    {
        if (!std::isfinite(value))
            return;
        value = std::clamp(value, 0.0, period());
        if (day_ == value)
            return;
        day_ = value;
        emit dayChanged();
    }

    double illumination() const
    {
        const double angle = 2.0 * std::numbers::pi * day_ / period();
        return (1.0 - std::cos(angle)) / 2.0;
    }

    QString phase() const
    {
        static constexpr std::array phases{
            "New moon", "Waxing crescent", "First quarter", "Waxing gibbous",
            "Full moon", "Waning gibbous", "Last quarter", "Waning crescent"
        };
        const auto index = std::lround(day_ / period() * phases.size()) % phases.size();
        return QString::fromUtf8(phases[index]);
    }

    Q_INVOKABLE void advance(double days)
    {
        const double next = std::fmod(day_ + days, period());
        set_day(next < 0 ? next + period() : next);
    }

signals:
    void dayChanged();

private:
    double day_ = 10.0;
};
