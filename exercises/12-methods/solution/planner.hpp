#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class Planner : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    Q_INVOKABLE int frames_for(int budget, int seconds) const noexcept
    {
        return budget > 0 && seconds > 0 ? budget / seconds : 0;
    }

    Q_INVOKABLE QString label(const QString &target, int frames) const
    {
        const auto name = target.trimmed();
        return QStringLiteral("%1 × %2").arg(
            name.isEmpty() ? QStringLiteral("Untitled") : name, QString::number(frames));
    }
};
