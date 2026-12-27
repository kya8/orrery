#include "capture_queue.hpp"

#include <numeric>

int CaptureQueue::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(jobs_.size());
}

QHash<int, QByteArray> CaptureQueue::roleNames() const
{
    return {{NameRole, "targetName"}, {FramesRole, "frames"}};
}

QVariant CaptureQueue::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.model() != this || index.column() != 0 || index.row() >= rowCount())
        return {};

    const auto &job = jobs_[index.row()];
    switch (role) {
    case NameRole:
        return job.name;
    case FramesRole:
        return job.frames;
    default:
        return {};
    }
}

int CaptureQueue::frames_left() const
{
    return std::accumulate(jobs_.begin(), jobs_.end(), 0, [](int sum, const Job &job) {
        return sum + job.frames;
    });
}

void CaptureQueue::enqueue(const QString &name, int frames)
{
    const auto trimmed = name.trimmed();
    if (trimmed.isEmpty() || frames < 1 || frames > 9)
        return;

    const int row = rowCount();
    beginInsertRows({}, row, row);
    jobs_.push_back({trimmed, frames});
    endInsertRows();
    emit framesLeftChanged();
}

void CaptureQueue::advance()
{
    if (jobs_.empty())
        return;

    const auto name = jobs_.front().name;
    if (jobs_.front().frames == 1) {
        beginRemoveRows({}, 0, 0);
        jobs_.pop_front();
        endRemoveRows();
    } else {
        --jobs_.front().frames;
        const auto first = index(0, 0);
        emit dataChanged(first, first, {FramesRole});
    }

    emit framesLeftChanged();
    emit frameCaptured(name);
}
