#pragma once

#include "lessons.hpp"
#include "result.hpp"

class Runner {
public:
    Runner(Course &course, const QString &requested);

    const Result &readiness() const { return readiness_; }
    static Result doctor(const Course &course, const QString &requested);
    Result lesson(const Lesson &item, const QString &action, const QString &variant = "work");
    Result demo(const Demo &item, bool check = false) const;
    Result verify(const Lesson &item, bool validate);

private:
    const Course &course_;
    QStringList command_;
    QStringList staged_;
    Result readiness_;
};
