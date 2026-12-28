#pragma once

#include "lessons.hpp"

// Run from the repository root. The manifest supplies the program and fixed
// arguments. A runner only needs an action, package, name, directory and variant.
class Runner {
public:
    Runner(Course &course, const QString &requested);

    int lesson(const Lesson &item, const QString &action, const QString &variant = "work",
               QByteArray *log = nullptr);
    int demo(const Demo &item, bool check = false) const;
    bool verify(const Lesson &item, bool validate);

private:
    const Course &course_;
    QStringList command_;
    QStringList staged_;

    int invoke(const QStringList &args, QByteArray *log = nullptr) const;
};
