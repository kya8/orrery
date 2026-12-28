#include "workshop.hpp"
#include "job.hpp"
#include "screen.hpp"
#include "terminal.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace {

// Keep terminal control bytes in compiler messages and diffs out of the display.
QString plain_text(const QByteArray &output)
{
    static const QRegularExpression escapes{R"(\x1b\[[0-?]*[ -/]*[@-~]|[\x00-\x08\x0b-\x1f\x7f-\x9f])"};
    return QString::fromUtf8(output).remove(escapes).replace('\t', "    ")
        .replace(QDir::currentPath() + "/", "").trimmed();
}

QString diagnosis(const QString &log)
{
    const auto lines = log.split('\n');
    for (const auto &line : lines) {
        if (line.startsWith("FAIL!"))
            return line.section("() ", -1).trimmed();
        if (line.startsWith("No :/") || line.startsWith("Expected ") ||
            line.startsWith("Warning:") || line.contains("error:") || line.contains("CMake Error"))
            return line.trimmed();
    }
    return "Open Output for details.";
}

class Workshop {
public:
    Workshop(const QString &mode, const QString &number)
        : advance_(mode == "watch" && number.isEmpty()), once_(mode == "watch" && !number.isEmpty())
    {
        ui_.lessons = course();
        const int next = unfinished();
        int selected = next == count() ? 0 : next;
        if (!number.isEmpty()) {
            bool ok = false;
            const int requested = number.toInt(&ok);
            if (!ok || requested < 1 || requested > count())
                throw std::runtime_error("Choose a lesson from 01 to 15.");
            selected = requested - 1;
        }

        for (auto *process : {&job_, &preview_}) {
            QObject::connect(process, &QProcess::errorOccurred, [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                if (process == &preview_)
                    ui_.preview_key.clear();
                ui_.output = process->errorString();
                message("Launch failed", ui_.output, Tone::red);
                draw();
            });
        }
        QObject::connect(&job_, &QProcess::finished, [this](int code, QProcess::ExitStatus status) {
            checked(code == 0 && status == QProcess::NormalExit);
        });
        QObject::connect(&preview_, &QProcess::readyReadStandardOutput, [this] {
            preview_log_ += preview_.readAll();
            preview_log_ = preview_log_.right(32768);
            ui_.output = plain_text(preview_log_);
            message("Preview output", ui_.output.section('\n', -1), Tone::violet);
            draw();
        });
        QObject::connect(&preview_, &QProcess::finished, [this](int code, QProcess::ExitStatus status) {
            const auto shortcut = std::exchange(ui_.preview_key, {});
            ui_.output = plain_text(preview_log_ + preview_.readAll());
            if (ui_.output.isEmpty())
                ui_.output = "Preview closed.";
            if ((ui_.current < 2 && (shortcut == "r" || shortcut == "s"))
                || code || status != QProcess::NormalExit)
                page(Page::output);
            if (code || status != QProcess::NormalExit)
                message("Run failed", diagnosis(ui_.output), Tone::red);
            else
                message("Run finished", "Press r to run your version again.", Tone::cyan);
            draw();
        });

        debounce_.setSingleShot(true);
        QObject::connect(&debounce_, &QTimer::timeout, [this] { check(); });
        advance_timer_.setSingleShot(true);
        QObject::connect(&advance_timer_, &QTimer::timeout, [this] {
            if (once_) {
                terminal_.suspend();
                std::printf("Passed  ·  %s\n", qPrintable(ui_.active().name));
                QCoreApplication::quit();
            } else {
                open(unfinished());
            }
        });
        terminal_.on_input([this](const QByteArray &data) {
            keys_ += data;
            input();
            draw();
        });
        escape_.setSingleShot(true);
        QObject::connect(&escape_, &QTimer::timeout, [this] {
            if (keys_ == "\033" && !pasting_)
                key(keys_);
            keys_.clear();
            draw();
        });
        QObject::connect(&clock_, &QTimer::timeout, [this] { tick(); });
        clock_.start(100);

        ui_.watching = mode == "tui" || mode == "watch";
        open(selected);
        if (mode == "list" || (number.isEmpty() && next == count()))
            ui_.cursor = selected;
        if (mode == "hint")
            page(Page::hints);
        draw();
    }

private:
    Screen ui_;
    Terminal terminal_;
    QTimer clock_, debounce_, advance_timer_, escape_;
    QByteArray keys_;
    bool pasting_ = false;
    Job job_, preview_;
    QString action_;
    QByteArray preview_log_;
    std::array<int, 6> positions_{};
    bool advance_, once_;
    QSize viewport_;
    Sources sources_;
    int ticks_ = 0;

    int count() const { return int(ui_.lessons.size()); }

    void refresh_progress()
    {
        for (auto &item : ui_.lessons)
            item.passed = passed(item);
    }

    int unfinished() const
    {
        return int(std::ranges::find(ui_.lessons, false, &Lesson::passed) - ui_.lessons.begin());
    }

    void draw()
    {
        const auto size = terminal_.size();
        if (viewport_ != size)
            ui_.sidebar_scroll = -1;
        viewport_ = size;
        terminal_.present(ui_.render(viewport_));
    }

    void message(const QString &status, const QString &detail, Tone accent)
    {
        ui_.status = status;
        ui_.detail = detail;
        ui_.accent = accent;
    }

    void page(Page target)
    {
        positions_[int(ui_.page)] = ui_.scroll;
        ui_.scroll = positions_[int(target)];
        ui_.page = target;
        if (target == Page::diff) {
            try {
                ui_.diff = plain_text(diff(ui_.active()).toUtf8());
            } catch (const std::exception &error) {
                ui_.diff = QString::fromUtf8(error.what());
            }
            if (ui_.diff.isEmpty())
                ui_.diff = "Your files match the reference answer.";
        }
    }

    void open(int index)
    {
        if (index < 0 || index >= count())
            return;
        job_.stop();
        preview_.stop();
        debounce_.stop();
        advance_timer_.stop();
        ui_.preview_key.clear();
        ui_.sidebar_scroll = -1;
        ui_.cursor = -1;
        ui_.current = index;
        positions_.fill(0);
        ui_.scroll = 0;
        page(Page::lesson);
        const auto &item = ui_.active();
        ui_.output = "Press Enter to run the checks.";
        try {
            stage(item);
            sources_ = snapshot(item);
        } catch (const std::exception &error) {
            ui_.output = QString::fromUtf8(error.what());
            page(Page::output);
            message("Setup failed", "Open Output for details.", Tone::red);
            draw();
            return;
        }
        if (item.passed && !once_) {
            message("Passed", "Edit a file or press Enter to check again.", Tone::green);
        } else if (ui_.watching) {
            message("Ready", "Preparing checks…", Tone::cyan);
            debounce_.start(220);
        } else {
            message("Reading", "Press Enter to check and start watching for saves.", Tone::cyan);
        }
        draw();
    }

    void tick()
    {
        if (terminal_.stop_requested()) {
            QCoreApplication::quit();
            return;
        }
        if (viewport_ != terminal_.size())
            draw();
        if (++ticks_ % 3)
            return;
        Sources files;
        try {
            files = snapshot(ui_.active());
        } catch (const std::exception &) {
            return; // Retry a file that is being replaced by an editor.
        }
        if (files == sources_)
            return;
        sources_ = std::move(files);
        advance_timer_.stop();
        ui_.lessons[ui_.current].passed = false;
        if (ui_.page == Page::diff)
            page(Page::diff);
        if (ui_.watching) {
            message("Saved", "Checking your changes…", Tone::cyan);
            debounce_.start(220);
        }
        draw();
    }

    void check(const QString &command = "check")
    {
        if (command == "lint" && (debounce_.isActive() || job_.state() != QProcess::NotRunning)) {
            message("Checking", "Press v again after the check finishes.", Tone::yellow);
            return;
        }
        if (job_.state() != QProcess::NotRunning) {
            debounce_.start(300);
            return;
        }
        debounce_.stop();
        advance_timer_.stop();
        action_ = command;
        positions_[int(Page::output)] = 0;
        if (ui_.page == Page::output)
            ui_.scroll = 0;
        if (command == "check")
            ui_.watching = true;
        ui_.output = QString("Running %1 %2 %3 …").arg(launcher, command, ui_.active().id());
        message(command == "lint" ? "Linting" : "Checking", ui_.output, Tone::cyan);
        job_.start(QCoreApplication::applicationFilePath(), {command, ui_.active().id()});
        draw();
    }

    void checked(bool success)
    {
        ui_.output = plain_text(job_.readAll());
        if (ui_.page == Page::output)
            ui_.scroll = 0;
        refresh_progress();
        if (action_ == "lint") {
            page(Page::output);
            message(success ? "Lint passed" : "Lint diagnostics", success ? "No warnings." : diagnosis(ui_.output),
                    success ? Tone::green : Tone::yellow);
        } else if (!success) {
            message("Needs work", diagnosis(ui_.output), Tone::yellow);
        } else if (ui_.active().passed && !debounce_.isActive()) {
            const bool complete = unfinished() == count();
            const bool move = !ui_.browsing() && !ui_.confirm_reset && (once_ || (advance_ && !complete));
            message(complete ? "Course complete" : "Passed",
                    move ? (once_ ? "Closing check…" : "Next lesson in 2s. Press any key to stay.")
                         : (complete ? "All lessons passed. Press l to review." : "Press n for the next unfinished lesson."),
                    Tone::green);
            if (move)
                advance_timer_.start(once_ ? 900 : 2000);
        }
        draw();
    }

    void run(const QByteArray &shortcut)
    {
        if (job_.state() != QProcess::NotRunning || debounce_.isActive()) {
            message("Checking", "Wait for the current check, then try again.", Tone::yellow);
            return;
        }
        const bool toggle = ui_.preview_key == shortcut;
        preview_.stop();
        ui_.preview_key.clear();
        if (toggle) {
            message("Stopped", "Preview closed.", Tone::muted);
            return;
        }
        preview_log_.clear();
        ui_.output = "Launching " + ui_.active().name + "…";
        positions_[int(Page::output)] = 0;
        ui_.preview_key = shortcut;
        const bool demo = shortcut == "m" || shortcut == "b";
        const QString kind = shortcut == "m" ? "observatory" : shortcut == "b" ? "bindings" :
                             shortcut == "s" ? "solution" : "run";
        preview_.start(QCoreApplication::applicationFilePath(), demo ? QStringList{"demo", kind} : QStringList{kind, ui_.active().id()});
        message(kind == "solution" ? "Reference" : "Running", "Press the same key again to stop.", Tone::violet);
    }

    void edit(int index)
    {
        const auto &item = ui_.active();
        QStringList files;
        for (int i = 0; i < item.files.size(); ++i)
            if (index < 0 || index == i)
                files << QDir::toNativeSeparators(item.folder() + "/" + item.files[i]);
        terminal_.suspend();
        const bool ok = launch_editor(files);
        terminal_.resume();
        if (!ok)
            message("Editor failed", "Check $VISUAL or $EDITOR.", Tone::red);
    }

    void stay()
    {
        if (advance_timer_.isActive()) {
            advance_timer_.stop();
            message("Passed", "Press n for the next unfinished lesson.", Tone::green);
        }
    }

    void key(const QByteArray &key, int index = -1)
    {
        if (key == "q") {
            QCoreApplication::quit();
            return;
        }
        // Only act on shortcuts when the corresponding controls are visible.
        if (!Screen::fits(viewport_) || !Screen::fits(terminal_.size()))
            return;
        stay();
        if (ui_.confirm_reset) {
            ui_.confirm_reset = false;
            if (key == "y") {
                job_.stop();
                preview_.stop();
                try {
                    stage(ui_.active(), true);
                    refresh_progress();
                    open(ui_.current);
                    message("Reset", "Restored " + ui_.active().folder() + " and cleared its progress.", Tone::yellow);
                } catch (const std::exception &error) {
                    ui_.output = QString::fromUtf8(error.what());
                    page(Page::output);
                    message("Reset failed", "Check the local exercise folder.", Tone::red);
                }
            }
            return;
        }
        const bool enter = key == "\r" || key == "\n";
        const bool back = key == "\033";
        int delta = 0;
        if (key == "k" || key == "\033[A") delta = -1;
        if (key == "j" || key == "\033[B") delta = 1;
        if (key == "\033[5~" || key == "\x02") delta = -ui_.page_size;
        if (key == "\033[6~" || key == "\x06" || key == " ") delta = ui_.page_size;
        if (key == "\033[H" || key == "\033[1~" || key == "g") delta = -1000000;
        if (key == "\033[F" || key == "\033[4~" || key == "G") delta = 1000000;
        if (enter && (ui_.browsing() || index >= 0)) {
            if (!ui_.browsing() && index == ui_.current) {
                page(Page::lesson);
                return;
            }
            advance_ = once_ = false;
            ui_.watching = true;
            open(index >= 0 ? index : ui_.cursor);
        } else if (ui_.browsing()) {
            ui_.cursor = std::clamp(ui_.cursor + delta, 0, count() - 1);
            if (back || key == "l")
                ui_.cursor = -1;
        } else if (delta) {
            ui_.scroll += delta;
        } else if (key == "l") {
            refresh_progress();
            ui_.cursor = ui_.current;
        } else if (key == "\033[C" || key == "\033[D" || key == "n") {
            advance_ = once_ = false;
            open(key == "n" ? unfinished() : ui_.current + (key == "\033[C" ? 1 : -1));
        } else if (enter) {
            check();
        } else if (key == "e") {
            edit(index);
        } else if (key == "r" || key == "s" || key == "m" || key == "b") {
            run(key);
        } else if (key == "v") {
            check("lint");
        } else if (key == "x") {
            ui_.confirm_reset = true;
        } else if (key == "\t" || key == "\033[Z") {
            page(Page((int(ui_.page) + (key == "\t" ? 1 : 4)) % 5));
        } else if (key.size() == 1 && key[0] >= '1' && key[0] <= '5') {
            page(Page(key[0] - '1'));
        } else if (back) {
            page(Page::lesson);
        } else {
            const auto target = key == "h" ? Page::hints : key == "o" ? Page::output :
                                key == "d" ? Page::diff : key == "t" ? Page::task :
                                key == "?" ? Page::help : Page::lesson;
            if (target != Page::lesson)
                page(ui_.page == target ? Page::lesson : target);
        }
    }

    Screen::Control mouse(const MouseEvent &event)
    {
        if (viewport_ != terminal_.size() || !QRect({}, viewport_).contains(event.position))
            return {};
        stay();
        if (event.kind == MouseEvent::Kind::click) {
            for (const auto &control : ui_.controls)
                if (control.area.contains(event.position))
                    return control;
        } else if (!ui_.confirm_reset && Screen::fits(viewport_)) {
            const int direction = event.kind == MouseEvent::Kind::up ? -1 : 1;
            if (ui_.browsing())
                ui_.cursor = std::clamp(ui_.cursor + direction, 0, count() - 1);
            else if (ui_.scrollable_sidebar.contains(event.position))
                ui_.sidebar_scroll = std::max(0, ui_.sidebar_scroll + 3 * direction);
            else
                ui_.scroll += 3 * direction;
        }
        return {};
    }

    void input()
    {
        escape_.stop();
        bool changed = false;
        while (!keys_.isEmpty()) {
            qsizetype length = 1;
            if (keys_.startsWith("\033[M")) {
                length = 6; // Legacy mouse reports have three binary payload bytes.
            } else if (keys_.startsWith("\033[") || keys_.startsWith("\033O")) {
                length = 2;
                while (length < keys_.size() && keys_[length] < '@')
                    ++length;
                ++length;
                if (keys_[1] == 'O')
                    keys_[1] = '[';
            }
            // Escape is also the first byte of cursor and function keys.
            if (keys_ == "\033" || length > keys_.size()) {
                escape_.start(45);
                return;
            }
            auto shortcut = keys_.left(length);
            keys_.remove(0, length);
            if (shortcut == "\033[200~" || shortcut == "\033[201~") {
                pasting_ = shortcut == "\033[200~";
                continue;
            }
            if (pasting_)
                continue;
            int index = -1;
            if (shortcut.startsWith("\033[<") || shortcut.startsWith("\033[M")) {
                const auto event = mouse_event(shortcut);
                if (!event)
                    continue;
                // A single read can contain a scroll followed by a click.
                if (changed && event->kind == MouseEvent::Kind::click)
                    draw();
                const auto control = mouse(*event);
                shortcut = control.shortcut;
                index = control.index;
            }
            changed = true;
            if (shortcut.isEmpty())
                continue;
            key(shortcut, index);
            // Never dispatch typeahead after quitting or opening a confirmation.
            if (shortcut == "q" || ui_.confirm_reset || shortcut == "e") {
                keys_.clear();
                return;
            }
        }
    }
};

} // namespace

int run_workshop(const QString &mode, const QString &number)
{
    Workshop workshop(mode, number);
    return QCoreApplication::exec();
}
