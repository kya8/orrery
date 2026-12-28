#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <deque>

class CaptureQueue : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int framesLeft READ frames_left NOTIFY framesLeftChanged)

public:
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int frames_left() const;

    Q_INVOKABLE void enqueue(const QString &name, int frames);
    Q_INVOKABLE void advance();

signals:
    void framesLeftChanged();
    void frameCaptured(const QString &name);

private:
    enum Role { NameRole = Qt::UserRole + 1, FramesRole };

    struct Job {
        QString name;
        int frames;
    };

    std::deque<Job> jobs_;
};
