#pragma once

#include <QString>

#include <vector>

struct Course;

struct WorkshopChoice {
    int index;
    bool docs;
};

WorkshopChoice pick_workshop(const std::vector<Course> &courses);
int run_workshop(Course course, const QString &mode, int index);
