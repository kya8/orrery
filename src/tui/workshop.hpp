#pragma once

#include <QString>

#include <vector>

struct Course;

int pick_workshop(const std::vector<Course> &courses);
int run_workshop(Course course, const QString &mode, const QString &number);
