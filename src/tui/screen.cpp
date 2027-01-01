#include "screen.hpp"
#include "markdown.hpp"
#include "terminal.hpp"

#include <algorithm>
#include <array>

namespace {

// Terminal columns, not UTF-16 units. Handle surrogate pairs in paths or logs.
int columns(QStringView text, qsizetype &i)
{
    const auto ch = text[i++];
    if (ch.unicode() < 128)
        return 1;
    const auto cp = ch.isHighSurrogate() && i < text.size() && text[i].isLowSurrogate()
        ? QChar::surrogateToUcs4(ch, text[i++]) : ch.unicode();
    return Terminal::cell_width(cp);
}

QString fit(QStringView text, int width, bool ellipsis = true)
{
    if (width <= 0)
        return {};
    if (cell_width(text) <= width)
        return text.toString();
    int left = width - int(ellipsis);
    qsizetype end = 0;
    while (end < text.size()) {
        auto next = end;
        if ((left -= columns(text, next)) < 0)
            break;
        end = next;
    }
    return text.left(end).toString() + (ellipsis ? "…" : "");
}

enum class Paper { base, rail, code, bar, selected, cyan };

// Choose the closest xterm-256 shade on terminals without true color.
QString color(int index, const char *rgb)
{
    static const auto mode = qgetenv("COLORTERM");
    return mode == "truecolor" || mode == "24bit" ? "2;" + QString(rgb) : "5;" + QString::number(index);
}

class Row {
public:
    explicit Row(int width, Paper background = Paper::base)
        : limit_(width), background_(background) {}

    void add(const QString &text, Tone tone = Tone::text, bool bold = false)
    {
        static const bool use_color = qgetenv("NO_COLOR").isEmpty();
        static const QString foregrounds[]{
            color(252, "208;220;234"), color(109, "149;177;200"), color(245, "130;153;178"),
            color(231, "242;248;255"), color(80, "111;226;218"), color(114, "141;224;174"),
            color(222, "255;216;145"), color(210, "255;148;132"), color(147, "194;181;255"),
            color(233, "14;23;36")};
        static const QString backgrounds[]{
            color(233, "14;23;36"), color(234, "21;34;51"), color(235, "27;43;63"),
            color(236, "33;53;75"), color(24, "24;81;98"), color(80, "111;226;218")};
        if (text.isEmpty() || used_ >= limit_)
            return;
        const auto part = fit(text, limit_ - used_);
        data_ += bold ? "\033[0;1" : "\033[0";
        if (use_color)
            data_ += ";38;" + foregrounds[int(tone)] + ";48;" + backgrounds[int(background_)];
        else if (background_ == Paper::cyan || background_ == Paper::selected)
            data_ += ";7";
        data_ += 'm';
        data_ += part;
        used_ += cell_width(part);
    }

    void pad(int column)
    {
        if (const auto count = std::min(column, limit_) - used_; count > 0)
            add(QString(count, ' '));
    }

    void paper(Paper value) { background_ = value; }
    int column() const { return used_; }
    int remaining() const { return limit_ - used_; }
    QString finish() { pad(limit_); return data_; }

private:
    int limit_;
    int used_ = 0;
    Paper background_;
    QString data_;
};

QString header(Screen &ui, int width)
{
    Row row(width, Paper::bar);
    if (ui.docs) {
        row.add("  ◆  Docs", Tone::cyan, true);
        ui.controls.push_back({{0, 0, row.column(), 1}, "\033"});
        const auto position = QString("  %1 / %2  ").arg(ui.docs->cursor + 1).arg(ui.course.docs.size());
        row.add("  /  ", Tone::muted);
        row.add(fit(ui.course.title, row.remaining() - cell_width(position)), Tone::bright, true);
        row.pad(width - cell_width(position));
        row.add(position, Tone::cyan);
        return row.finish();
    }
    const int count = int(ui.course.lessons.size());
    const int done = int(std::ranges::count(ui.course.lessons, true, &Lesson::passed));
    const QString label = QString("  %1 / %2  ").arg(done).arg(count);
    const int label_width = cell_width(label);
    row.add("  ◆  ", Tone::cyan, true);
    row.add(fit(ui.course.title, row.remaining() - label_width), Tone::bright, true);
    const auto &runner = ui.course.runner_name;
    if (!runner.isEmpty() && row.remaining() >= label_width + 3 + cell_width(runner))
        row.add(" · " + runner, Tone::violet);
    ui.controls.push_back({{0, 0, row.column(), 1}, "l"});
    if (width >= 65 && row.remaining() >= label_width + 15) {
        if (ui.browsing())
            row.add("    /  Lessons", Tone::cyan);
        else if (ui.active().confirm)
            row.add("    ○ Explore", Tone::cyan);
        else
            row.add(ui.watching ? "    ● Watching" : "    ○ Reading", ui.watching ? Tone::green : Tone::muted);
        if (!ui.browsing() && !ui.preview_key.isEmpty() && width >= 90 && row.remaining() >= label_width + 13) {
            const int start = row.column() + 4;
            row.add("    ▶ Preview", Tone::violet);
            ui.controls.push_back({{start, 0, row.column() - start, 1}, ui.preview_key});
        }
    }
    const int meter = width >= 74 && row.remaining() > count + label_width ? count : 0;
    row.pad(width - meter - label_width);
    ui.controls.push_back({{row.column(), 0, row.remaining(), 1}, "l"});
    if (meter) {
        row.add(QString(done, QChar(u'█')), Tone::cyan, true);
        row.add(QString(count - done, QChar(u'░')), Tone::faint);
    }
    row.add(label, Tone::bright, true);
    return row.finish();
}

QStringList doc_rows(Screen &ui, int width, int height)
{
    const auto &guides = ui.course.docs;
    const int cursor = ui.docs->cursor;
    const int visible = std::min(int(guides.size()), height / 2);
    const int first = std::clamp(cursor - visible / 2, 0, int(guides.size()) - visible);
    ui.page_size = visible;
    QStringList rows;
    for (int i = first; i < first + visible; ++i) {
        const bool selected = i == cursor;
        const auto paper = selected ? Paper::selected : Paper::rail;
        ui.controls.push_back({{0, int(rows.size()) + 1, width, 2}, "\r", i});
        Row title(width, paper), command(width, paper);
        title.add(selected ? "▌ ›  " : "     ", Tone::cyan, true);
        title.add(guides[i].title, Tone::bright, selected);
        command.add(selected ? "▌    " : "     ", Tone::cyan);
        command.add(QString("%1 %2 docs %3").arg(launcher, ui.course.name, guides[i].name),
                    selected ? Tone::cyan : Tone::muted);
        rows << title.finish() << command.finish();
    }
    while (rows.size() < height)
        rows << Row(width).finish();
    return rows;
}

QStringList course_rows(Screen &ui, int width, int height)
{
    const int selection = ui.browsing() ? ui.cursor : ui.current;
    const auto &lessons = ui.course.lessons;
    const int total = int(lessons.size());
    const auto chapters = std::ranges::count_if(lessons, [](const Lesson &item) {
        return !item.chapter.isEmpty();
    });
    const bool spaced = height >= total + 2 * chapters + 2;
    QStringList lines;
    std::vector<int> lesson_rows;
    for (int i = 0; i < total; ++i) {
        const auto &item = lessons[i];
        if (!item.chapter.isEmpty()) {
            if (spaced)
                lines << Row(width, Paper::rail).finish();
            Row title(width, Paper::rail);
            title.add("  " + item.chapter, Tone::cyan, true);
            lines << title.finish();
        }

        const bool selected = i == selection;
        lesson_rows.push_back(int(lines.size()));
        Row row(width, selected ? Paper::selected : Paper::rail);
        row.add(selected ? "▌" : " ", Tone::cyan, true);
        row.add(item.passed ? " ✓ " : selected ? " › " : "   ", item.passed ? Tone::green : Tone::bright, true);
        row.add(item.number + "  ", selected ? Tone::bright : Tone::faint);
        auto label = item.title;
        if (!item.short_title.isEmpty() && cell_width(label) >= row.remaining())
            label = item.short_title;
        row.add(label, selected ? Tone::bright : Tone::text, selected);
        if (ui.browsing() && width >= 80) {
            row.pad(width - 32);
            row.add(item.confirm ? item.activity : item.files.join("  "), selected ? Tone::bright : Tone::muted);
        }
        lines << row.finish();
    }

    const int last = std::max(0, int(lines.size()) - height);
    int start = std::clamp(lesson_rows[selection] - height / 2, 0, last);
    if (!ui.browsing() && last > 0) {
        ui.scrollable_sidebar = {0, 1, width, height};
        if (ui.sidebar_scroll >= 0)
            start = std::min(ui.sidebar_scroll, last);
        ui.sidebar_scroll = start;
    }
    for (int i = 0; i < total; ++i) {
        const int y = lesson_rows[i] - start;
        if (y >= 0 && y < height)
            ui.controls.push_back({{0, y + 1, width, 1}, "\r", i});
    }
    lines = lines.mid(start, height);
    const auto &demos = ui.course.demos;
    const int demo_rows = int(demos.size()) + 2;
    if (!ui.browsing() && !demos.empty() && height - lines.size() > demo_rows) {
        while (lines.size() < height - demo_rows)
            lines << Row(width, Paper::rail).finish();
        Row heading(width, Paper::rail);
        heading.add("  Demos", Tone::cyan, true);
        lines << heading.finish();
        for (const auto &demo : demos) {
            Row row(width, Paper::rail);
            row.add("    " + QString::fromLatin1(demo.key) + "   ", Tone::violet, true);
            row.add(demo.title);
            ui.controls.push_back({{0, int(lines.size()) + 1, width, 1}, demo.key});
            lines << row.finish();
        }
    }
    while (lines.size() < height)
        lines << Row(width, Paper::rail).finish();
    return lines;
}

std::vector<Line> log_lines(const QString &text, int width, bool diff)
{
    std::vector<Line> lines;
    for (auto part : text.split('\n')) {
        Tone tone = Tone::text;
        if (part.startsWith("FAIL!") && part.contains("() ")) {
            const auto function = part.section("::", 1).section("() ", 0, 0);
            lines.push_back({{{"× " + function, Tone::red, true}}});
            part = "  " + part.section("() ", 1);
        } else if (diff && part.startsWith("@@"))
            tone = Tone::cyan;
        else if (diff && part.startsWith('+'))
            tone = Tone::green;
        else if ((diff && part.startsWith('-')) || part.contains("FAIL!") || is_error(part))
            tone = Tone::red;
        else if (part.contains("Expected") || part.startsWith("Warning"))
            tone = Tone::yellow;
        else if (part.contains("Loc:") || part.startsWith("Checking "))
            tone = Tone::muted;
        else if (part.startsWith("Passed"))
            tone = Tone::green;

        // Keep identifiers intact where possible, even in long compiler output.
        QStringView rest(part);
        do {
            auto chunk = fit(rest.left(width * 2), width, false);
            if (chunk.size() < rest.size()) {
                const auto space = chunk.lastIndexOf(' ');
                if (space > width / 2)
                    chunk.truncate(space + 1);
            }
            lines.push_back({{{chunk, tone}}});
            rest = rest.sliced(chunk.size());
        } while (!rest.isEmpty());
    }
    return lines;
}

std::vector<Line> content(const Screen &ui, int width)
{
    const auto &item = ui.active();
    switch (ui.page) {
    case Page::lesson: return markdown(item.reading, width);
    case Page::task: return markdown("## Goal\n" + item.objective + "\n\n" + item.task, width);
    case Page::hints: return markdown(item.hints, width);
    case Page::output: return log_lines(ui.output, width, false);
    case Page::diff: return log_lines(ui.diff, width, true);
    case Page::help: {
        QString actions = item.confirm
            ? "- **r** runs the example. **Enter** confirms you completed the activity.\n"
            : "- **e** opens the files in your editor. Save and close to return.\n"
              "- **Enter** checks your code. **r** runs your version. **s** runs the solution. Press again to stop.\n"
              "- **d** compares your files with the solution.\n";
        if (!ui.course.docs.empty())
            actions += "- **i** opens Docs. Pick a guide with Enter. **Esc** goes back.\n";
        for (const auto &demo : ui.course.demos)
            actions += QString("- **%1** opens %2.\n").arg(QString::fromLatin1(demo.key), demo.title);
        if (item.lint)
            actions += "- **v** runs static checks.\n";
        return markdown(
            "## Navigate\n"
            "- Scroll with the mouse wheel. Click a lesson, tab, file or footer control to open it.\n"
            "- **↑ ↓** or **k j** scroll. **PgUp PgDn** move a page. **Home End** jump.\n"
            "- **← →** switch lessons. **l** shows all lessons. **n** finds the next unfinished lesson.\n"
            "- **Tab** cycles pages. Number keys jump to a page. **Esc** returns to the lesson.\n"
            "## Practice\n"
            "- **t** shows the task. **h** opens hints. **o** shows output.\n"
            "- **D** checks runner setup with doctor.\n"
            "- **x** asks before resetting this lesson.\n"
            + actions + "- **?** closes this guide. **q** quits the workshop.", width);
    }
    }
    return {};
}

QString shortcuts(Screen &ui, int width, int y)
{
    Row row(width, Paper::bar);
    row.pad(2);
    auto key = [&](const QString &keys, const QString &action, const QByteArray &shortcut) {
        const int start = row.column();
        row.add(keys, Tone::cyan, true);
        if (!action.isEmpty())
            row.add(" " + action, Tone::bright);
        ui.controls.push_back({{start, y, row.column() - start, 1}, shortcut});
        if (!action.isEmpty())
            row.add(width < 49 ? " " : "  ");
    };
    if (ui.confirm_reset) {
        key("y", "Reset", "y");
        key("Esc", "Cancel", "\033");
    } else if (ui.docs) {
        key("↑", "", "k");
        key("↓", ui.docs->reading ? "Scroll" : "Move", "j");
        if (ui.docs->reading && ui.course.docs.size() > 1) {
            key("←", "", "\033[D");
            key("→", "Guide", "\033[C");
        } else if (!ui.docs->reading) {
            key("Enter", "Read", "\r");
        }
        key("Esc", "Back", "\033");
        if (width >= 60)
            key("i", "Close docs", "i");
    } else if (ui.browsing()) {
        key("↑", "", "k");
        key("↓", "Move", "j");
        key("Enter", "Open", "\r");
        if (!ui.course.docs.empty())
            key("i", "Docs", "i");
        key("Esc", "Back", "\033");
    } else {
        const int room = width - (ui.course.docs.empty() ? 0 : 8);
        if (room >= 49) {
            key("↑", "", "k");
            key("↓", "Scroll", "j");
        }
        if (room >= 84) {
            key("←", "", "\033[D");
            key("→", "Lesson", "\033[C");
        }
        key("l", "Lessons", "l");
        if (!ui.course.docs.empty())
            key("i", "Docs", "i");
        if (room >= 74)
            key("h", "Hints", "h");
        if (room >= 64 && !ui.active().confirm)
            key("e", "Edit", "e");
        if (room >= 57)
            key("r", "Run", "r");
        key("↵", ui.active().confirm ? "Done" : "Check", "\r");
        if (room >= 94)
            key("Tab", "Page", "\t");
        key("?", "Keys", "?");
    }
    key("q", "Quit", "q");
    return row.finish();
}

} // namespace

int cell_width(QStringView text)
{
    int width = 0;
    for (qsizetype i = 0; i < text.size();)
        width += columns(text, i);
    return width;
}

QStringList Picker::render(QSize size)
{
    controls.clear();
    const int w = size.width(), h = size.height();
    if (!Screen::fits(size))
        return {fit(u"  Orrery  ·  Resize to 44×11", w), fit(u"  q Quit", w)};

    const int count = int(courses.size());
    const int visible = std::min(count, (h - 4) / 2);
    const int first = std::clamp(cursor - visible / 2, 0, count - visible);
    const int stride = h >= 4 + 3 * visible ? 3 : 2;
    const int width = std::min(70, w);
    const int left = (w - width) / 2;
    const int top = (h - 4 - stride * visible) / 2;

    const auto blank = Row(w).finish();
    QStringList rows(top, blank);
    const auto append = [&](Row &row) {
        rows << Row(left).finish() + row.finish() + Row(w - width - left).finish();
    };

    Row heading(width, Paper::bar);
    heading.add("  ◆  Orrery", Tone::cyan, true);
    heading.add("   Choose a workshop", Tone::bright, true);
    const auto position = QString("%1 / %2  ").arg(cursor + 1).arg(count);
    heading.pad(width - cell_width(position));
    heading.add(position, Tone::muted);
    append(heading);
    rows << blank;

    for (int i = first; i < first + visible; ++i) {
        const auto &course = courses[i];
        const bool selected = i == cursor;
        const auto paper = selected ? Paper::selected : Paper::rail;
        controls.push_back({{left, int(rows.size()), width, 2}, "\r", i});

        Row title(width, paper);
        title.add(selected ? "▌ ›  " : "     ", Tone::cyan, true);
        title.add(course.title, Tone::bright, selected);
        if (title.remaining() >= cell_width(course.name) + 4) {
            title.pad(width - cell_width(course.name) - 2);
            title.add(course.name, selected ? Tone::cyan : Tone::muted);
        }
        append(title);

        Row detail(width, paper);
        detail.add(selected ? "▌    " : "     ", Tone::cyan);
        detail.add(QString::number(course.lessons.size()) + (course.lessons.size() == 1 ? " lesson" : " lessons"));
        const QString separator = width < 56 ? " · " : "   ·   ";
        if (!course.docs.empty()) {
            detail.add(separator, Tone::muted);
            detail.add(QString::number(course.docs.size()) + (course.docs.size() == 1 ? " guide" : " guides"));
        }
        detail.add(separator, Tone::muted);
        detail.add(course.runner_names().join(" → "), Tone::violet);
        append(detail);
        if (stride == 3)
            rows << blank;
    }

    if (stride == 2)
        rows << blank;
    Row keys(width, Paper::bar);
    const bool compact = width < 56;
    keys.add(compact ? " ↑↓" : "  ↑↓ j/k", Tone::cyan, true);
    keys.add(compact ? " Move  " : " Move    ");
    keys.add("Enter", Tone::cyan, true);
    keys.add(compact ? " Open  " : " Open    ");
    if (!courses[cursor].docs.empty()) {
        controls.push_back({{left + keys.column(), int(rows.size()), 6, 1}, "i", cursor});
        keys.add("i", Tone::cyan, true);
        keys.add(compact ? " Docs  " : " Docs    ");
    }
    keys.add("q/Esc", Tone::cyan, true);
    keys.add(" Quit");
    append(keys);
    while (rows.size() < h)
        rows << blank;
    return rows;
}

QStringList Screen::render(QSize size)
{
    controls.clear();
    scrollable_sidebar = {};
    const int w = size.width();
    const int h = size.height();
    if (!fits(size)) {
        controls.push_back({{2, 1, 6, 1}, "q"});
        return {fit(u"  Resize to 44×11", w), fit(u"  q Quit", w)};
    }

    const int height = h - 3;
    const int side = !docs && w >= 100 ? std::clamp(w / 3, 32, 46) : 0;
    QStringList rows{header(*this, w)};
    if (docs && !docs->reading) {
        rows += doc_rows(*this, w, height);
    } else if (!docs && browsing()) {
        rows += course_rows(*this, w, height);
    } else {
        const auto sidebar = side ? course_rows(*this, side, height) : QStringList{};
        const int pane = w - side;
        const int margin = std::max(pane >= 65 ? 3 : 1, (pane - 98) / 2);
        const int width = pane - 2 * margin - 2;
        const bool roomy = h >= 20;
        const int top = docs ? 2 : roomy ? 5 : 3;
        const auto &item = active();
        const auto lines = docs ? markdown(course.docs[docs->cursor].reading, width) : content(*this, width);
        auto &offset = docs ? docs->scroll : scroll;
        const int total = int(lines.size());
        page_size = height - top;
        offset = std::clamp(offset, 0, std::max(0, total - page_size));
        const int thumb = total > page_size ? std::max(1, page_size * page_size / total) : 0;
        const int first = thumb ? (page_size - thumb) * offset / (total - page_size) : 0;
        if (thumb) {
            controls.push_back({{w - 1, top + 1, 1, first}, "\033[5~"});
            controls.push_back({{w - 1, top + 1 + first + thumb, 1, page_size - first - thumb}, "\033[6~"});
        }

        for (int y = 0; y < height; ++y) {
            Row row(pane);
            row.pad(margin);
            if (docs && y < top) {
                if (y == 0)
                    row.add(course.docs[docs->cursor].title, Tone::bright, true);
            } else if (!docs && y == int(roomy)) {
                row.add(item.number + "   ", Tone::cyan, true);
                row.add(item.title, Tone::bright, true);
            } else if (!docs && y == int(roomy) + 1 && item.confirm) {
                row.add("Explore  ·  ", Tone::cyan, true);
                row.add(item.objective, Tone::text);
            } else if (!docs && y == int(roomy) + 1) {
                const int start = row.column();
                row.add("Edit ", Tone::muted, true);
                if (cell_width(item.folder() + "/" + item.files.join("  ")) <= row.remaining())
                    row.add(item.folder() + "/", Tone::muted);
                controls.push_back({{side + start, y + 1, row.column() - start, 1}, "e"});
                for (int i = 0; i < item.files.size(); ++i) {
                    if (i)
                        row.add("  ");
                    const int file_start = row.column();
                    row.add(item.files[i], Tone::yellow);
                    controls.push_back({{side + file_start, y + 1, row.column() - file_start, 1}, "e", i});
                }
            } else if (!docs && y == int(roomy) + 2) {
                constexpr std::array labels{"Lesson", "Task", "Hints", "Output", "Diff"};
                if (page == Page::help) {
                    const int start = row.column();
                    row.add("Keyboard shortcuts   ·   Esc to return", Tone::cyan, true);
                    controls.push_back({{side + start, y + 1, row.column() - start, 1}, "\033"});
                }
                for (int i = 0; page != Page::help && i < int(labels.size()) - int(item.confirm); ++i) {
                    const bool selected = i == int(page);
                    const QString label = QString::number(i + 1) + " " + labels[i];
                    const int start = row.column();
                    if (selected)
                        row.paper(Paper::cyan);
                    row.add(pane >= 64 ? " " + label + " " : label,
                            selected ? Tone::ink : Tone::muted, selected);
                    controls.push_back({{side + start, y + 1, row.column() - start, 1}, QByteArray::number(i + 1)});
                    row.paper(Paper::base);
                    row.add(" ");
                }
                const QString position = QString("%1–%2 / %3")
                    .arg(scroll + 1).arg(std::min(scroll + page_size, total)).arg(total);
                if (cell_width(position) + margin <= row.remaining()) {
                    row.pad(pane - margin - cell_width(position));
                    row.add(position, Tone::faint);
                }
            } else if (y >= top) {
                const int i = y - top + offset;
                if (i < total) {
                    const auto &line = lines[i];
                    if (line.code) {
                        row.paper(Paper::code);
                        row.add("│ ", Tone::muted);
                    }
                    for (const auto &span : line.spans)
                        row.add(span.text, span.tone, span.bold);
                    row.pad(pane - margin);
                    row.paper(Paper::base);
                }
                if (thumb) {
                    row.pad(pane - 1);
                    const bool here = y - top >= first && y - top < first + thumb;
                    row.add(here ? "┃" : "│", here ? Tone::cyan : Tone::faint);
                }
            }
            rows << (side ? sidebar[y] : QString{}) + row.finish();
        }
    }
    Row message(w, Paper::code);
    if (confirm_reset) {
        controls.clear(); // Only the confirmation footer is interactive.
        message.add("  Reset " + active().name + " and discard your edits? [y/N]", Tone::yellow, true);
    } else if (docs) {
        const auto &doc = course.docs[docs->cursor];
        message.add("  " + course.root() + "/docs/" + doc.name + ".md", Tone::muted);
        if (docs->reading && message.remaining() >= 20)
            message.add(QString("    Line %1").arg(docs->scroll + 1), Tone::cyan);
    } else if (browsing()) {
        message.add("  " + course.lessons[cursor].number + "   ", Tone::cyan, true);
        message.add(course.lessons[cursor].title, Tone::bright, true);
    } else {
        message.add("  ● " + status + "   ", accent, true);
        message.add(detail);
    }
    rows << message.finish() << shortcuts(*this, w, h - 1);
    return rows;
}
