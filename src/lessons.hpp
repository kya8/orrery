#pragma once

#include <QByteArray>
#include <QStringList>

#include <map>
#include <vector>

#ifdef Q_OS_WIN
inline constexpr auto launcher = ".\\learn.ps1";
#else
inline constexpr auto launcher = "./learn";
#endif

struct Lesson {
    QString name;
    QString title;
    QString reading;
    QString task;
    QString hints;
    QStringList files;
    bool passed = false;

    QString id() const { return name.left(2); }
    QString folder() const { return "local/exercises/" + name; }
};

using Sources = std::map<QString, QByteArray>;

std::vector<Lesson> course();
QByteArray contents(const QString &path);
Sources snapshot(const Lesson &item);
QByteArray fingerprint(const Lesson &item);
bool passed(const Lesson &item);
void record_progress(const Lesson &item, const QByteArray &digest);
void clear_progress(const Lesson &item);
void stage(const Lesson &item, bool reset = false);
QString diff(const Lesson &item);
