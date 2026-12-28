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
        // TODO: Count whole frames that fit. Reject invalid durations.
        return 0;
    }

    // TODO: Make this method visible to the QML engine.
    QString label(const QString &target, int frames) const
    {
        const auto name = target.trimmed();
        return QStringLiteral("%1 × %2").arg(
            name.isEmpty() ? QStringLiteral("Untitled") : name, QString::number(frames));
    }
};
