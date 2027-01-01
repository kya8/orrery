#pragma once

#include <QCommandLineParser>

struct Course;
struct Lesson;

struct Action {
    QString command;
    int index = -1;  // Unspecified lesson or guide.
    bool all = false;
};

[[noreturn]] void usage_error(const QString &message);
void require_json_command(const QString &command);
void configure_parser(QCommandLineParser &parser);
bool workshop_argument(const QString &name);
Action parse_action(const Course &course, QStringList args, bool interactive);
void require_available(const Lesson &item, const QString &command);
