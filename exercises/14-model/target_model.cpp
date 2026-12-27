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
        // TODO: Return the duration for this row.
        return 0;
    default:
        return {};
    }
}

void TargetModel::add_target(const QString &name, int seconds)
{
    // TODO: Validate the input and append a row using the model protocol.
}
