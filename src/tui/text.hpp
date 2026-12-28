#pragma once

#include <QString>
#include <QStringView>

#include <vector>

enum class Tone { text, muted, faint, bright, cyan, green, yellow, red, violet, ink };

struct Span {
    QString text;
    Tone tone = Tone::text;
    bool bold = false;
};

struct Line {
    std::vector<Span> spans;
    bool code = false;
};

int cell_width(QStringView text);

inline bool is_error(QStringView line)
{
    return line.contains(u"error:", Qt::CaseInsensitive) || line.contains(u"error ", Qt::CaseInsensitive);
}
