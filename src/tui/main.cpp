#include "screen.hpp"
#include "terminal.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSocketNotifier>
#include <QTimer>

#include <algorithm>
#include <array>
#include <clocale>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <utility>
#include <unistd.h>

namespace {

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

std::vector<Lesson> course()
{
    std::vector<Lesson> lessons;
    const QRegularExpression task_heading{"\n## (Your edit|Edit )"};
    for (const auto &name : QDir("exercises").entryList({"[0-9][0-9]-*"}, QDir::Dirs, QDir::Name)) {
        const auto root = "exercises/" + name + "/";
        Lesson item;
        item.name = name;
        item.reading = QString::fromUtf8(contents(root + "lesson.md"));
        item.hints = QString::fromUtf8(contents(root + "hint.md"));
        item.title = item.reading.section('\n', 0, 0).section(" · ", 1);
        item.task = item.reading.mid(std::max<qsizetype>(0, item.reading.indexOf(task_heading)));
        item.files = QDir(root + "solution").entryList(QDir::Files, QDir::Name);
        lessons.push_back(std::move(item));
    }
    if (lessons.empty())
        throw std::runtime_error("Run the workshop from its project directory.");
    return lessons;
}

// Keep terminal control bytes in compiler messages and diffs out of the display.
QString plain_text(const QByteArray &output)
{
    static const QRegularExpression escapes{R"(\x1b\[[0-?]*[ -/]*[@-~]|[\x00-\x08\x0b-\x1f\x7f-\x9f])"};
    return QString::fromUtf8(output).remove(escapes).replace('\t', "    ")
        .replace(QDir::currentPath() + "/", "").trimmed();
}

// Only short local operations use this path. Builds and tests run asynchronously.
QString query(const QStringList &args, bool *success = nullptr)
{
    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start("./learn", args);
    const bool finished = process.waitForFinished(5000);
    if (success)
        *success = finished && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    if (!finished)
        return process.errorString();
    return plain_text(process.readAll());
}

using Sources = std::map<QString, QByteArray>;

Sources snapshot(const Lesson &item)
{
    const QDir folder(item.folder());
    Sources files;
    for (const auto &name : folder.entryList({"*.qml", "*.cpp", "*.hpp", "*.txt"}, QDir::Files))
        files.emplace(name, contents(folder.filePath(name)));
    return files;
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

void stop(QProcess &process)
{
    // Each job has its own session. Include nested CMake and test processes.
    const auto pid = static_cast<pid_t>(process.processId());
    if (pid <= 0)
        return;
    const QSignalBlocker block(process);
    ::kill(-pid, SIGTERM);
    if (!process.waitForFinished(500)) {
        ::kill(-pid, SIGKILL);
        process.waitForFinished(500);
    }
}

class Workshop {
public:
    Workshop(const QString &mode, const QString &number)
        : advance_(mode == "watch" && number.isEmpty()), once_(mode == "watch" && !number.isEmpty())
    {
        ui_.lessons = course();
        refresh_progress();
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
            process->setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession);
            process->setProcessChannelMode(QProcess::MergedChannels);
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
        QObject::connect(&keyboard_, &QSocketNotifier::activated, [this] {
            keys_ += terminal_.read_key();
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

    ~Workshop()
    {
        stop(job_);
        stop(preview_);
    }

private:
    Screen ui_;
    Terminal terminal_;
    QSocketNotifier keyboard_{STDIN_FILENO, QSocketNotifier::Read};
    QTimer clock_, debounce_, advance_timer_, escape_;
    QByteArray keys_;
    bool pasting_ = false;
    QProcess job_, preview_;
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
        const auto passed = query({"--progress"}).split('\n');
        for (auto &item : ui_.lessons)
            item.passed = passed.contains(item.name);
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
            ui_.diff = query({"diff", ui_.active().id()});
            if (ui_.diff.isEmpty())
                ui_.diff = "Your files match the reference answer.";
        }
    }

    void open(int index)
    {
        if (index < 0 || index >= count())
            return;
        stop(job_);
        stop(preview_);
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
        // Prepare missing files through the same entry point as the plain CLI.
        bool ready;
        const auto result = query({"show", item.id()}, &ready);
        sources_ = snapshot(item);
        ui_.output = "Press Enter to run the checks.";
        if (!ready) {
            ui_.output = result;
            page(Page::output);
            message("Setup failed", "Open Output for details.", Tone::red);
        } else if (item.passed && !once_) {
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
        auto files = snapshot(ui_.active());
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
        ui_.output = "Running ./learn " + command + " " + ui_.active().id() + " …";
        message(command == "lint" ? "Linting" : "Checking", ui_.output, Tone::cyan);
        job_.start("./learn", {command, ui_.active().id()});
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
        stop(preview_);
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
        preview_.start("./learn", demo ? QStringList{"demo", kind} : QStringList{kind, ui_.active().id()});
        message(kind == "solution" ? "Reference" : "Running", "Press the same key again to stop.", Tone::violet);
    }

    void edit(int index)
    {
        auto command = QProcess::splitCommand(qEnvironmentVariable("VISUAL", qEnvironmentVariable("EDITOR", "vi")));
        if (command.isEmpty())
            return;
        const auto program = command.takeFirst();
        const auto &item = ui_.active();
        for (int i = 0; i < item.files.size(); ++i)
            if (index < 0 || index == i)
                command << item.folder() + "/" + item.files[i];
        terminal_.suspend();
        QProcess editor;
        editor.setInputChannelMode(QProcess::ForwardedInputChannel);
        editor.setProcessChannelMode(QProcess::ForwardedChannels);
        editor.start(program, command);
        const bool ok = editor.waitForFinished(-1) && editor.exitStatus() == QProcess::NormalExit
            && editor.exitCode() == 0;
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
                stop(job_);
                stop(preview_);
                bool ok;
                const auto result = query({"reset", ui_.active().id()}, &ok);
                refresh_progress();
                open(ui_.current);
                if (ok)
                    message("Reset", result, Tone::yellow);
                else {
                    ui_.output = result;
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

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    std::setlocale(LC_CTYPE, "");
    try {
        Workshop workshop(app.arguments().value(1, "tui"), app.arguments().value(2));
        return app.exec();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
