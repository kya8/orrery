#pragma once

#include <QByteArray>
#include <QStringList>

#include <map>
#include <vector>

#ifdef Q_OS_WIN
inline constexpr auto launcher = ".\\orrery.ps1";
#else
inline constexpr auto launcher = "./orrery";
#endif

struct Lesson {
    QString name;
    QString chapter;
    QString title;
    QString short_title;
    QString reading;
    QString task;
    QString hints;
    QStringList files;   // Editable files, also supplied by the solution.
    QStringList inputs;  // All staged files, including support code and checks.
    QString source;
    QString local;
    QString failure;
    QString wrong_failure;
    bool console = false;
    bool lint = true;
    bool passed = false;

    QString id() const { return name.left(2); }
    QString folder() const { return local + "/exercises/" + name; }
    QStringList edit_paths(int index = -1) const;
};

struct Demo {
    QString name;
    QString title;
    QByteArray key;
};

struct Guide {
    QString name;
    QString title;
    QString reading;
};

struct RunnerSpec {
    QString name;
    QStringList command;
    QString minimum_version;
};

struct Course {
    QString name;
    QString title;
    QStringList requirements;
    std::vector<RunnerSpec> runners;
    QString runner_name;
    std::vector<Lesson> lessons;
    std::vector<Demo> demos;
    std::vector<Guide> docs;

    QString root() const { return "workshops/" + name; }
    QString build_root() const { return "build/" + root(); }
    QStringList runner_names() const;
    void use_runner(const QString &selected);
    QString launcher() const;
    QStringList arguments() const;
};

using Sources = std::map<QString, QByteArray>;

Course load_course(const QString &name);
QStringList workshops();
QByteArray contents(const QString &path);
Sources snapshot(const Lesson &item);
QByteArray fingerprint(const Lesson &item);
bool passed(const Lesson &item);
void record_progress(const Lesson &item, const QByteArray &digest);
void clear_progress(const Lesson &item);
void stage(const Lesson &item, bool reset = false);
void stage_answer(const Lesson &item, const QString &folder, const QString &variant);
QString diff(const Lesson &item);
