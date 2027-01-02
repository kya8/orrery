#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QStringList>

#include <map>
#include <vector>

#ifdef Q_OS_WIN
inline constexpr auto launcher = ".\\orrery.ps1";
#else
inline constexpr auto launcher = "./orrery";
#endif

struct Variant {
    QString path;
    QString failure;
};

struct Lesson {
    QString id;      // Stable manifest id.
    QString number;  // Display position in this edition.
    QString name;
    QString activity;
    QString objective;
    QString chapter;
    QString title;
    QString short_title;
    QString reading;
    QString task;
    QString hints;
    QStringList files;   // Editable files, also supplied by the solution.
    QStringList inputs;  // All staged files, including support code and checks.
    QStringList shared;
    QString source;
    QString local;
    QString failure;
    std::vector<Variant> variants;
    bool confirm = false;
    bool console = false;
    bool lint = true;
    bool passed = false;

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
    QString audience;
    QStringList prerequisites;
    QStringList objectives;
    QStringList requirements;
    int runner_protocol = 1;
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
QJsonObject parse_manifest(const QByteArray &data, const QString &path);
void validate_manifest(const QJsonObject &manifest, const QString &path);
void review_course(const Course &course);
bool valid_slug(const QString &value);
QStringList workshops(const QString &directory = "workshops");
QString lesson_task(const QString &path, const QString &text);
QByteArray contents(const QString &path);
Sources snapshot(const Lesson &item);
QByteArray fingerprint(const Lesson &item);
bool passed(const Lesson &item);
void record_progress(const Lesson &item, const QByteArray &digest);
void clear_progress(const Lesson &item);
void stage(const Lesson &item, bool reset = false);
QStringList changed_support(const Lesson &item);
QString refresh_support(const Lesson &item);
void stage_answer(const Lesson &item, const QString &folder, const QString &variant);
QString diff(const Lesson &item);
