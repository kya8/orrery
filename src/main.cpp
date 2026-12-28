#include "lessons.hpp"
#include "tui/terminal.hpp"
#include "tui/workshop.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>
#include <QTimer>

#include <algorithm>
#include <clocale>
#include <cstdio>
#include <exception>
#include <optional>
#include <stdexcept>

namespace {

const char help[] = R"(QML Workshop   ·   learn [--plain] [command] [lesson number]

  tui          Open the interactive workshop (press ? for shortcuts)
  list         Show the course and your progress
  show         Read a lesson and find the files to edit
  watch        Check on save, then advance (with a number, stop after that lesson)
  check        Build and check your work, or use "check all"
  hint         Read the hints
  run          Launch your code (live QML reload from 04 onwards)
  lint         Run qmllint on the lesson views (03–15)
  diff         Compare your files with the reference answer
  reset        Discard edits to one lesson's starter files and clear its progress
  reset all    Restore every lesson and clear all progress after confirmation
  solution     Run the reference answer in its own build
  verify       Check all reference answers, or just the given number
  demo         Run the lunar observatory, or use "demo bindings" for the two meters

Edit your copies in local/exercises/. Only reset overwrites your edits.
Without a number, start at the first unfinished lesson.
Use --plain for the text interface.
If CMake can't find Qt, set Qt6_ROOT to your desktop Qt kit directory.
)";

void print(const QString &text, FILE *stream = stdout)
{
    QTextStream output(stream);
    output << text << Qt::flush;
}

int usage(const QString &error)
{
    print(error + "\n", stderr);
    return 2;
}

// Pass argument lists directly. Only capture commands whose success is quiet.
int run(const QString &program, const QStringList &args, QByteArray *log = nullptr)
{
    QProcess process;
    process.setProcessChannelMode(log ? QProcess::MergedChannels : QProcess::ForwardedChannels);
    process.start(program, args, QIODevice::ReadOnly);
    if (!process.waitForFinished(-1))
        throw std::runtime_error((program + ": " + process.errorString()).toStdString());
    if (log)
        *log = process.readAll();
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : 1;
}

struct Build {
    QString preset = "dev";

    QString folder() const { return "build/" + preset; }

    bool configure() const
    {
        return run("cmake", {"--preset", preset, "--log-level=WARNING"}) == 0;
    }

    bool prepare(const QString &target = {}, bool verbose = false) const
    {
        if (!QFileInfo::exists(folder() + "/build.ninja")) {
            print("Configuring " + folder() + " with CMake ...\n");
            if (!configure())
                return false;
        }
        QStringList args{"--build", "--preset", preset};
        if (!target.isEmpty())
            args << "--target" << target;
        QByteArray log;
        if (run("cmake", args, verbose ? nullptr : &log)) {
            print(QString::fromLocal8Bit(log), stderr);
            return false;
        }
        return true;
    }

    bool prepare_lesson(const Lesson &item) const
    {
        // Copy-Item can preserve an older timestamp on a replacement build
        // script. Re-evaluate the project for lessons that edit CMake itself.
        if (preset == "dev" && item.files.contains("CMakeLists.txt") && !configure())
            return false;
        return prepare("prepare_" + item.id());
    }

    int launch(const QString &target, const QStringList &args = {}) const
    {
        auto file = QDir(folder()).absoluteFilePath("bin/" + target);
#ifdef Q_OS_WIN
        file += ".exe";
#endif
        return run(file, args);
    }

    int test(const QString &id = {}, QByteArray *log = nullptr) const
    {
        QStringList args{"--preset", preset, "--no-tests=error"};
        if (!id.isEmpty())
            args << "-R" << ("^" + id + "-");
        return run("ctest", args, log);
    }
};

void diagnostics(const QByteArray &log)
{
    // Strip the CTest summary while keeping Qt's file names and assertions.
    static const QRegularExpression summary{
        R"(^(Test project |Testing workshop$| +Start [0-9]+:|[0-9]+/[0-9]+ Test .*([*]Failed|Passed)))"};
    for (const auto &line : QString::fromUtf8(log).replace("\r\n", "\n").split('\n')) {
        if (line.contains("% tests passed"))
            break;
        if (!line.isEmpty() && !summary.match(line).hasMatch())
            print(line + "\n");
    }
}

bool check(const Lesson &item)
{
    const auto digest = fingerprint(item);
    print("\nChecking " + item.name + " ...\n");
    const Build build;
    if (build.prepare_lesson(item)) {
        QByteArray log;
        if (!build.test(item.id(), &log)) {
            if (digest != fingerprint(item)) {
                print("Files changed during the check. Run it again.\n");
                return false;
            }
            record_progress(item, digest);
            print("Passed  ·  " + item.name + "\n");
            return true;
        }
        diagnostics(log);
    }
    clear_progress(item);
    print(QString("Keep going  ·  %1 hint %2\n").arg(launcher, item.id()));
    return false;
}

void list(const std::vector<Lesson> &lessons)
{
    int count = 0;
    for (const auto &item : lessons) {
        if (item.id() == "01") print("\n  I    CMake and Qt fundamentals\n");
        if (item.id() == "04") print("\n  II   The QML scene\n");
        if (item.id() == "11") print("\n  III  The C++ boundary\n");
        const bool done = passed(item);
        count += done;
        print(QString("  [%1]  %2 · %3\n").arg(done ? "x" : " ", item.id(), item.title));
    }
    print(QString("\n  %1 / %2 passed   ·   %3 watch to continue\n\n").arg(count).arg(lessons.size()).arg(launcher));
}

void show(const Lesson &item)
{
    print(item.reading + "\nEdit in " + item.folder() + "/\n  " + item.files.join("\n  ")
          + QString("\n\n%1 run %2   ·   %1 hint %2   ·   %1 check %2\n").arg(launcher, item.id()));
}

bool wait_for_edit(const Lesson &item, const Sources &before, const std::vector<Lesson> &lessons)
{
    print("\nWatching " + item.folder() + "/   ·   [h] hint   [l] list   [q] quit   [enter] retry\n");
    QEventLoop loop;
    std::optional<Terminal> terminal;
    if (Terminal::interactive()) {
        terminal.emplace(Terminal::Mode::plain).on_input([&](const QByteArray &keys) {
            for (const auto key : keys) {
                if (key == 'h') print(item.hints);
                if (key == 'l') list(lessons);
                if (key == 'q') return loop.exit(1);
                if (key == '\r' || key == '\n') return loop.exit();
            }
        });
    }
    QTimer timer;
    std::exception_ptr error;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        try {
            if (terminal && terminal->stop_requested())
                loop.exit(1);
            else if (before != snapshot(item))
                loop.exit();
        } catch (const std::exception &) {
            error = std::current_exception();
            loop.exit();
        }
    });
    timer.start(300);
    const int status = loop.exec();
    if (error)
        std::rethrow_exception(error);
    return status == 0;
}

int reset_all(const std::vector<Lesson> &lessons)
{
    print(QString("Discard edits to all %1 lessons and clear all progress? [y/N] ").arg(lessons.size()), stderr);
    const auto reply = QTextStream(stdin).readLine().toLower();
    if (reply != "y" && reply != "yes") {
        print("Reset cancelled.\n");
        return 0;
    }
    for (const auto &item : lessons)
        stage(item, true);
    print("Restored all lessons and cleared all progress.\n");
    return 0;
}

int dispatch(QStringList args)
{
    const bool plain = args.value(0) == "--plain";
    if (plain)
        args.removeFirst();
    const bool tty = Terminal::interactive();
    const auto command = args.value(0, tty ? "watch" : "show");
    const auto number = args.value(1);
    if (args.size() > 2)
        return usage(help);
    if (command == "help" || command == "--help" || command == "-h") {
        print(help);
        return 0;
    }
    const QStringList interactive{"tui", "list", "show", "watch", "hint"};
    if (!plain && tty && interactive.contains(command))
        return run_workshop(command, number);
    if (command == "tui")
        return usage("The workshop needs an interactive terminal.");
    if (command == "demo") {
        const auto target = number.isEmpty() ? QString("observatory") : number;
        if (target != "observatory" && target != "bindings")
            return usage("Choose observatory or bindings.");
        const Build build;
        return build.prepare(target) ? build.launch(target) : 1;
    }

    const Build answers{"solutions"};
    if (command == "verify" && (number.isEmpty() || number == "all"))
        return answers.prepare({}, true) ? answers.test() : 1;

    const auto lessons = course();
    if (command == "list") {
        list(lessons);
        return 0;
    }
    if (command == "reset" && number == "all")
        return reset_all(lessons);
    if (command == "check" && number == "all") {
        int status = 0;
        for (const auto &item : lessons) {
            stage(item);
            if (!check(item))
                status = 1;
        }
        list(lessons);
        return status;
    }
    const QStringList commands{"check", "reset", "run", "lint", "diff", "solution", "verify"};
    if (!interactive.contains(command) && !commands.contains(command))
        return usage(help);
    auto it = std::ranges::find(lessons, false, &Lesson::passed);
    if (!number.isEmpty()) {
        static const QRegularExpression valid{"^(0?[1-9]|1[0-5])$"};
        if (!valid.match(number).hasMatch() || number.toInt() > int(lessons.size()))
            return usage("Choose a lesson from 01 to 15.");
        it = lessons.begin() + number.toInt() - 1;
    }
    if (it == lessons.end()) {
        print(QString("All lessons passed. Try %1 demo or revisit a lesson by number.\n").arg(launcher));
        return 0;
    }
    const auto &item = *it;
    if (command == "hint") {
        print(item.hints);
        return 0;
    }
    if (command == "reset") {
        stage(item, true);
        print("Restored " + item.folder() + "/ and cleared its progress.\n");
        return 0;
    }
    if (command == "watch") {
        for (; it != lessons.end(); ++it) {
            if (number.isEmpty() && passed(*it))
                continue;
            stage(*it);
            show(*it);
            while (true) {
                const auto before = snapshot(*it);
                if (check(*it))
                    break;
                if (!wait_for_edit(*it, before, lessons))
                    return 0;
            }
            if (!number.isEmpty())
                return 0;
        }
        print(QString("All lessons passed. Try %1 demo or revisit a lesson by number.\n").arg(launcher));
        return 0;
    }

    const bool reference = command == "solution" || command == "verify";
    if (!reference)
        stage(item);
    if (command == "show") {
        show(item);
        return 0;
    }
    if (command == "diff") {
        print(diff(item));
        return 0;
    }
    if (command == "check")
        return check(item) ? 0 : 1;
    const auto id = item.id();
    const auto build = reference ? answers : Build{};
    if (command == "lint") {
        if (id.toInt() < 3)
            return usage("QML begins at lesson 03.");
        return build.prepare("lint_" + id, true) ? 0 : 1;
    }
    if (!build.prepare_lesson(item))
        return 1;
    if (command == "verify")
        return build.test(id);
    if (id.toInt() < 4)
        return build.launch("lesson_" + id);
    const auto dir = reference ? build.folder() + "/answers/" + item.name : item.folder();
    return build.launch("preview", {dir + "/Main.qml", QDir(build.folder() + "/qml").absolutePath()});
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    std::setlocale(LC_CTYPE, "");
    try {
        return dispatch(app.arguments().mid(1));
    } catch (const std::exception &error) {
        print(QString::fromUtf8(error.what()) + "\n", stderr);
        return 1;
    }
}
