#include "target_model.hpp"

int TargetModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(targets_.size());
}

QHash<int, QByteArray> TargetModel::roleNames() const
{
    return {{NameRole, "targetName"}, {SecondsRole, "seconds"}};
}

QVariant TargetModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.column() != 0 || index.row() >= rowCount())
        return {};

    const auto &target = targets_[index.row()];
    switch (role) {
    case NameRole:
        return target.name;
    case SecondsRole:
        return target.seconds;
    default:
        return {};
    }
}

void TargetModel::add_target(const QString &name, int seconds)
{
    const auto trimmed = name.trimmed();
    if (trimmed.isEmpty() || seconds < 1 || seconds > 90)
        return;

    const int row = rowCount();
    beginInsertRows({}, row, row);
    targets_.push_back({trimmed, seconds});
    endInsertRows();
}
