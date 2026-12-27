#pragma once

#include "text.hpp"

#include <QByteArray>
#include <QRect>
#include <QStringList>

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

enum class Page { lesson, task, hints, output, diff, help };

struct Screen {
    // Rebuilt with each frame so the active controls match the visible cells.
    struct Control {
        QRect area;
        QByteArray shortcut;
        int index = -1; // Specific lesson for Enter or file for Edit.
    };
    std::vector<Control> controls;
    QRect scrollable_sidebar;
    int sidebar_scroll = -1; // Center on the active lesson until scrolled.
    std::vector<Lesson> lessons;
    int current = 0;
    int cursor = -1; // A separate selection while browsing the course.
    Page page = Page::lesson;
    int scroll = 0;
    int page_size = 1;
    bool confirm_reset = false;
    bool watching = false;
    QByteArray preview_key;
    QString output;
    QString diff;
    QString status;
    QString detail;
    Tone accent = Tone::muted;

    bool browsing() const { return cursor >= 0; }
    static bool fits(QSize size) { return size.width() >= 44 && size.height() >= 11; }
    const Lesson &active() const { return lessons[current]; }
    QStringList render(QSize size);
};
