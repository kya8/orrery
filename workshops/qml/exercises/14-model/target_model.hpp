#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

class TargetModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

public:
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void add_target(const QString &name, int seconds);

private:
    enum Role { NameRole = Qt::UserRole + 1, SecondsRole };

    struct Target {
        QString name;
        int seconds;
    };

    std::vector<Target> targets_{
        {QStringLiteral("Andromeda"), 45},
        {QStringLiteral("Orion"), 15},
    };
};
