#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class Shutter : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    Q_INVOKABLE void capture(const QString &target)
    {
        const auto name = target.trimmed();
        if (name.isEmpty()) {
            emit rejected(QStringLiteral("Choose a target"));
            return;
        }

        // TODO: Advance this shutter's sequence and publish the successful capture.
    }

signals:
    void rejected(const QString &reason);
    void captured(int sequence, const QString &name);

private:
    int sequence_ = 0;
};
