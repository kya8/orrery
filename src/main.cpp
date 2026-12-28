#include "runner.hpp"
#include "tui/job.hpp"
#include "tui/terminal.hpp"
#include "tui/workshop.hpp"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QEventLoop>
#include <QRegularExpression>
#include <QTextStream>
#include <QTimer>

#include <algorithm>
#include <clocale>
#include <cstdio>
#include <exception>
#include <optional>
#include <utility>

namespace {

const char help[] = R"(Orrery  ·  Interactive programming workshops

Usage: orrery [options] [workshop] [command] [argument]

  orrery                  Pick a workshop, or resume ORRERY_WORKSHOP
  orrery workshops        List workshops and runners
  orrery js-ts            Resume JavaScript and TypeScript
  orrery asm docs         Browse the assembly guides
  orrery qml 04           Open a lesson directly
  orrery js-ts -r bun     Choose a runner explicitly

Commands
  lessons                 List lessons, guides, demos and progress
  docs [name]             Browse guides or read one by name
  show [id]               Read a lesson and see which files to edit
  hint [id]               Read the hints
  edit [id]               Open your files in VISUAL or EDITOR
  watch [id]              Check on save, stopping after a specified lesson
  check [id|all]          Check your work and record progress
  run [id]                Run your version
  lint [id]               Run the lesson's static checks when supported
  solution [id]           Run the reference answer in isolation
  diff [id]               Compare your work with the reference answer
  reset [id|all]          Restore starters (only reset all prompts first)
  demo [name]             Launch the first demo or choose one by name
  verify [id]             Check reference answers and demos
  validate [id]           Also check expected starter and wrong-answer failures

Options
  -r, --runner NAME       Override ORRERY_RUNNER and automatic discovery
      --plain             Use the text interface instead of the TUI
  -h, --help              Show this help
  -V, --version           Print the version

A workshop on the command line overrides ORRERY_WORKSHOP. With no runner
specified, Orrery uses the first compatible one in the workshop's list.
Omit the lesson number for the first unfinished lesson. For verify and
validate, omitting the number checks the whole workshop.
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

bool check(const Course &course, Runner &runner, const Lesson &item)
{
    const auto digest = fingerprint(item);
    print("\nChecking " + item.name + " ...\n");
    if (runner.lesson(item, "check") == 0) {
        if (digest != fingerprint(item)) {
            print("Files changed during the check. Run it again.\n");
            return false;
        }
        record_progress(item, digest);
        print("Passed  ·  " + item.name + "\n");
        return true;
    }
    clear_progress(item);
    print(QString("Keep going  ·  %1 hint %2\n").arg(course.launcher(), item.id()));
    return false;
}

void list_docs(const Course &course)
{
    for (const auto &doc : course.docs)
        print("  " + course.launcher() + " docs " + doc.name + "  ·  " + doc.title + "\n");
}

void list_lessons(const Course &course)
{
    print(course.title + "\n");
    int count = 0;
    for (const auto &item : course.lessons) {
        if (!item.chapter.isEmpty())
            print("\n  " + item.chapter + "\n");
        const bool done = passed(item);
        count += done;
        print(QString("  [%1]  %2 · %3\n").arg(done ? "x" : " ", item.id(), item.title));
    }
    print(QString("\n  %1 / %2 passed   ·   %3 watch to continue\n\n")
              .arg(count).arg(course.lessons.size()).arg(course.launcher()));
    list_docs(course);
    for (const auto &demo : course.demos)
        print("  " + course.launcher() + " demo " + demo.name + "  ·  " + demo.title + "\n");
}

void show(const Course &course, const Lesson &item)
{
    print(item.reading + "\nEdit in " + item.folder() + "/\n  " + item.files.join("\n  ")
          + QString("\n\n%1 run %2   ·   %1 hint %2   ·   %1 check %2\n").arg(course.launcher(), item.id()));
    if (!course.docs.empty())
        print(course.launcher() + " docs  ·  Companion guides\n");
}

bool wait_for_edit(const Lesson &item, const Sources &before, const Course &course)
{
    print("\nWatching " + item.folder() + "/   ·   [h] hint   [l] lessons   [q] quit   [enter] retry\n");
    QEventLoop loop;
    std::optional<Terminal> terminal;
    if (Terminal::interactive()) {
        terminal.emplace(Terminal::Mode::plain).on_input([&](const QByteArray &keys) {
            for (const auto key : keys) {
                if (key == 'h') print(item.hints);
                if (key == 'l') list_lessons(course);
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

std::vector<Course> discover(bool &failed)
{
    std::vector<Course> result;
    for (const auto &name : workshops()) {
        try {
            result.push_back(load_course(name));
        } catch (const std::exception &error) {
            print(name + ": " + QString::fromUtf8(error.what()) + "\n", stderr);
            failed = true;
        }
    }
    return result;
}

int list_workshops()
{
    bool failed = false;
    const auto courses = discover(failed);
    if (courses.empty())
        return usage("No workshops found in workshops/.");

    qsizetype name_width = 8, title_width = 5;
    for (const auto &course : courses) {
        name_width = std::max(name_width, course.name.size());
        title_width = std::max(title_width, course.title.size());
    }
    const auto row = [&](const QString &slug, const QString &title, const QString &count,
                         const QString &docs, const QString &runners) {
        print("  " + slug.leftJustified(name_width) + "   " + title.leftJustified(title_width)
              + "   " + count.rightJustified(7) + "   " + docs.rightJustified(4) + "   " + runners + "\n");
    };

    print("Orrery\n\n");
    row("WORKSHOP", "TITLE", "LESSONS", "DOCS", "RUNNERS");
    for (const auto &course : courses)
        row(course.name, course.title, QString::number(course.lessons.size()),
            QString::number(course.docs.size()), course.runner_names().join(", "));
    print(QString("\nRun '%1 <workshop>' to begin or '%1 <workshop> docs' to read.\n").arg(launcher));
    return failed ? 1 : 0;
}

int check_all(const Course &course, Runner &runner, const QString &command)
{
    int status = 0;
    if (command == "check") {
        for (const auto &item : course.lessons) {
            stage(item);
            if (!check(course, runner, item))
                status = 1;
        }
        list_lessons(course);
        return status;
    }

    for (const auto &item : course.lessons)
        if (!runner.verify(item, command == "validate"))
            status = 1;
    for (const auto &demo : course.demos) {
        print("Checking demo " + demo.name + " ...\n");
        if (runner.demo(demo, true))
            status = 1;
    }
    return status;
}

int watch(const Course &course, Runner &runner, std::vector<Lesson>::const_iterator it, bool once)
{
    for (; it != course.lessons.end(); ++it) {
        if (!once && passed(*it))
            continue;
        stage(*it);
        show(course, *it);
        while (true) {
            const auto before = snapshot(*it);
            if (check(course, runner, *it))
                break;
            if (!wait_for_edit(*it, before, course))
                return 0;
        }
        if (once)
            return 0;
    }
    print("All lessons passed. Revisit a lesson by number.\n");
    return 0;
}

int execute(Course course, const QString &requested, const QString &command,
            const QString &number, bool interactive)
{
    const auto &lessons = course.lessons;
    const bool verify = command == "verify" || command == "validate";
    if (!requested.isEmpty() && !course.runner_names().contains(requested))
        return usage("Unknown runner '" + requested + "' for " + course.name
                     + ". Choose " + course.runner_names().join(" or ") + ".");

    // Keep reading and file management available even before runtime setup.
    if (command == "docs") {
        if (course.docs.empty())
            return usage("No guides available for " + course.name + ".");
        const auto doc = std::ranges::find(course.docs, number, &Guide::name);
        if (!number.isEmpty() && doc == course.docs.end())
            return usage("Unknown guide '" + number + "'. Try " + course.launcher() + " docs.");
        const int index = number.isEmpty() ? -1 : int(doc - course.docs.begin());
        if (interactive)
            return run_workshop(std::move(course), command, index);
        if (index < 0) {
            print(course.title + "  ·  Docs\n\n");
            list_docs(course);
        } else {
            print(doc->reading);
        }
        return 0;
    }
    const int index = number.isEmpty() ? -1 : number.toInt() - 1;
    const QStringList reading{"show", "lessons", "hint"};
    if (reading.contains(command)) {
        course.use_runner(requested);
        if (interactive)
            return run_workshop(std::move(course), command, index);
        if (command == "lessons") {
            list_lessons(course);
            return 0;
        }
    }
    if (command == "reset" && number == "all")
        return reset_all(lessons);

    const bool all = (command == "check" && number == "all")
                  || (verify && (number.isEmpty() || number == "all"));
    auto it = lessons.end();
    if (command != "demo" && !all) {
        it = number.isEmpty() ? std::ranges::find(lessons, false, &Lesson::passed)
                              : lessons.begin() + index;
        if (it == lessons.end() && !(interactive && command == "watch")) {
            print("All lessons passed. Revisit a lesson by number.\n");
            return 0;
        }
        if (command == "hint") {
            print(it->hints);
            return 0;
        }
        if (command == "reset") {
            stage(*it, true);
            print("Restored " + it->folder() + "/ and cleared its progress.\n");
            return 0;
        }
        if (command == "show" || command == "diff" || command == "edit") {
            stage(*it);
            if (command == "show")
                show(course, *it);
            else if (command == "diff")
                print(diff(*it));
            else if (!launch_editor(it->edit_paths())) {
                print("Editor failed. Check VISUAL or EDITOR.\n", stderr);
                return 1;
            }
            return 0;
        }
        if (command == "lint" && !it->lint)
            return usage("This lesson has no lint command.");
    }

    Runner runner(course, requested);
    if (interactive && (command == "watch" || command == "tui"))
        return run_workshop(std::move(course), command, index);
    if (command == "demo") {
        for (const auto &demo : course.demos)
            if (number.isEmpty() || demo.name == number)
                return runner.demo(demo);
        return usage("No such demo. Try " + course.launcher() + " lessons.");
    }
    if (all)
        return check_all(course, runner, command);
    if (command == "watch")
        return watch(course, runner, it, !number.isEmpty());

    const auto &item = *it;
    if (verify)
        return runner.verify(item, command == "validate") ? 0 : 1;
    if (command == "solution")
        return runner.lesson(item, "run", "solution");

    stage(item);
    if (command == "check")
        return check(course, runner, item) ? 0 : 1;
    return runner.lesson(item, command);
}

int dispatch(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.addOption({{"h", "help"}, "Show help."});
    parser.addOption({{"V", "version"}, "Print the version."});
    parser.addOption({{"r", "runner"}, "Select a runner.", "name"});
    parser.addOption({"plain", "Use plain text."});
    if (!parser.parse(arguments))
        return usage(parser.errorText() + " Try 'orrery --help'.");
    auto args = parser.positionalArguments();
    if (parser.isSet("help") || args.value(0) == "help") {
        print(help);
        return 0;
    }
    if (parser.isSet("version")) {
        print("Orrery " ORRERY_VERSION "\n");
        return 0;
    }
    if (args.value(0) == "workshops")
        return args.size() == 1 ? list_workshops() : usage("Usage: orrery workshops");

    const bool interactive = !parser.isSet("plain") && Terminal::interactive();
    const QStringList commands{"lessons", "docs", "show", "hint", "edit", "watch", "check", "run", "lint",
                               "solution", "diff", "reset", "demo", "verify", "validate"};
    static const QRegularExpression digits{"^[0-9]+$"};
    QString name = qEnvironmentVariable("ORRERY_WORKSHOP");
    if (!args.empty() && !commands.contains(args.first()) && !digits.match(args.first()).hasMatch())
        name = args.takeFirst();

    const auto requested = parser.isSet("runner") ? parser.value("runner") : qEnvironmentVariable("ORRERY_RUNNER");
    if (parser.isSet("runner") && requested.isEmpty())
        return usage("Specify a runner with --runner NAME.");

    Course course;
    if (name.isEmpty()) {
        if (!args.empty())
            return usage("Choose a workshop on the command line or set ORRERY_WORKSHOP. Try 'orrery workshops'.");
        if (!interactive)
            return list_workshops();
        bool failed = false;
        auto courses = discover(failed);
        if (courses.empty())
            return usage("No workshops found in workshops/.");
        const auto picked = pick_workshop(courses);
        if (picked.index < 0)
            return 0;
        course = std::move(courses[picked.index]);
        if (picked.docs)
            args << "docs";
    } else {
        course = load_course(name);
    }

    const auto &lessons = course.lessons;
    const bool shortcut = !args.empty() && digits.match(args.first()).hasMatch();
    QString command;
    if (args.empty())
        command = interactive ? "watch" : "show";
    else if (shortcut)
        command = interactive ? "tui" : "show";
    else
        command = args.takeFirst();
    if (!shortcut && !commands.contains(command))
        return usage("Unknown command '" + command + "'. Try 'orrery --help'.");
    if (args.size() > 1 || (command == "lessons" && !args.empty()))
        return usage("Unexpected argument '" + args.last() + "'. Try 'orrery --help'.");

    const auto number = args.value(0);
    const bool verify = command == "verify" || command == "validate";
    const bool batch = number == "all" && (command == "check" || command == "reset" || verify);
    if (!args.empty() && !batch && command != "demo" && command != "docs"
        && (!digits.match(number).hasMatch() || number.size() > 2 || number.toInt() < 1
            || number.toInt() > int(lessons.size())))
        return usage("Choose a lesson from 01 to " + lessons.back().id() + ".");

    return execute(std::move(course), requested, command, number, interactive);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    std::setlocale(LC_CTYPE, "");
    try {
        return dispatch(app.arguments());
    } catch (const std::exception &error) {
        print(QString::fromUtf8(error.what()) + "\n", stderr);
        return 1;
    }
}
