#include "commands.hpp"
#include "runner.hpp"
#include "tui/job.hpp"
#include "tui/terminal.hpp"
#include "tui/workshop.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTextStream>
#include <QTimer>

#include <algorithm>
#include <clocale>
#include <cstdio>
#include <exception>
#include <optional>
#include <stdexcept>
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
  complete id             Confirm a self-assessed activity after exploring it
  run [id]                Run your version
  lint [id]               Run the lesson's static checks when supported
  solution [id]           Run the reference answer in isolation
  diff [id]               Compare your work with the reference answer
  refresh [id]            Update checks and support files, keeping your edits
  reset [id|all]          Restore starters (only reset all prompts first)
  demo [name]             Launch the first demo or choose one by name
  verify [id]             Check reference answers and demos
  review                  Inspect the workshop without invoking a runner
  validate [id]           Review the workshop and test starters and variants

Options
  -r, --runner NAME       Override ORRERY_RUNNER and automatic discovery
      --plain             Use the text interface instead of the TUI
  -h, --help              Show this help
  -V, --version           Print the version

A workshop on the command line overrides ORRERY_WORKSHOP. With no runner
specified, Orrery uses the first compatible one in the workshop's list.
Use a lesson number or stable id (e.g. js-ts show budget). Omit the id
for the first unfinished lesson or for all lessons with verify and validate.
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

bool check(const Course &course, Runner &runner, const Lesson &item, bool confirm = false)
{
    if (const auto changed = changed_support(item); !changed.empty()) {
        print("Support files differ. Run " + course.launcher() + " refresh " + item.id
              + " to back up and update " + changed.join(", ") + ".\n");
        return false;
    }
    const auto digest = fingerprint(item);
    print("\nChecking " + item.name + " ...\n");
    if (runner.lesson(item, "check") == 0) {
        if (digest != fingerprint(item)) {
            print("Files changed during the check. Run it again.\n");
            return false;
        }
        if (item.confirm && !confirm && !passed(item)) {
            print("Example works. When ready, run " + course.launcher() + " complete " + item.id + ".\n");
            return false;
        }
        if (!item.confirm && item.failure.isEmpty()
            && std::ranges::all_of(item.files, [&](const auto &file) {
                return contents(item.folder() + "/" + file) == contents(item.source + "/" + file);
            })) {
            print("The example works. Try the task and save your changes before checking again.\n");
            return false;
        }
        record_progress(item, digest);
        print("Passed  ·  " + item.name + "\n");
        return true;
    }
    clear_progress(item);
    print(QString("Keep going  ·  %1 hint %2\n").arg(course.launcher(), item.number));
    return false;
}

void list_docs(const Course &course)
{
    for (const auto &doc : course.docs)
        print("  " + course.launcher() + " docs " + doc.name + "  ·  " + doc.title + "\n");
}

void list_lessons(const Course &course)
{
    print(course.title + "  ·  " + course.audience + "\n");
    if (!course.prerequisites.empty())
        print("Before starting\n  " + course.prerequisites.join("\n  ") + "\n");
    print("Goals\n  " + course.objectives.join("\n  ") + "\n");
    int count = 0;
    for (const auto &item : course.lessons) {
        if (!item.chapter.isEmpty())
            print("\n  " + item.chapter + "\n");
        const bool done = passed(item);
        count += done;
        print(QString("  [%1]  %2 · %3  (%4)\n").arg(done ? "x" : " ", item.number, item.title, item.id));
    }
    print(QString("\n  %1 / %2 passed   ·   %3 watch to continue\n\n")
              .arg(count).arg(course.lessons.size()).arg(course.launcher()));
    list_docs(course);
    for (const auto &demo : course.demos)
        print("  " + course.launcher() + " demo " + demo.name + "  ·  " + demo.title + "\n");
}

void show(const Course &course, const Lesson &item)
{
    print(item.reading + "\nGoal  ·  " + item.objective + "\n");
    if (!item.confirm)
        print("Edit in " + item.folder() + "/\n  " + item.files.join("\n  ") + "\n");
    print(QString("\n%1 run %2   ·   %1 hint %2   ·   %1 %3 %2\n")
              .arg(course.launcher(), item.id, item.confirm ? "complete" : "check"));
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
        if (it->confirm)
            return 0;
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

int execute(Course course, const QString &requested, const Action &action, bool interactive)
{
    const auto &[command, index, all] = action;
    const auto &lessons = course.lessons;
    const bool verify = command == "verify" || command == "validate";
    if (command == "review" || command == "validate") {
        review_course(course);
        print("Workshop review passed  ·  " + course.name + "\n");
        if (command == "review")
            return 0;
    }
    if (!requested.isEmpty() && !course.runner_names().contains(requested))
        return usage("Unknown runner '" + requested + "' for " + course.name
                     + ". Choose " + course.runner_names().join(" or ") + ".");

    // Keep reading and file management available even before runtime setup.
    if (command == "docs") {
        if (interactive)
            return run_workshop(std::move(course), command, index);
        if (index < 0) {
            print(course.title + "  ·  Docs\n\n");
            list_docs(course);
        } else {
            print(course.docs[index].reading);
        }
        return 0;
    }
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
    if (command == "reset" && all)
        return reset_all(lessons);

    auto it = lessons.end();
    if (command != "demo" && !all) {
        it = index < 0 ? std::ranges::find(lessons, false, &Lesson::passed) : lessons.begin() + index;
        if (it == lessons.end() && !(interactive && command == "watch")) {
            print("All lessons passed. Revisit a lesson by number.\n");
            return 0;
        }
        if (index < 0 && it != lessons.end())
            require_available(*it, command);
        if (command == "hint") {
            print(it->hints);
            return 0;
        }
        if (command == "refresh") {
            const auto folder = refresh_support(*it);
            print(folder.isEmpty() ? "Support files are current.\n"
                                   : "Updated support files. Previous copies saved in " + folder + "/\n");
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
    }

    Runner runner(course, requested);
    if (interactive && (command == "watch" || command == "tui"))
        return run_workshop(std::move(course), command, index);
    if (command == "demo")
        return runner.demo(course.demos[index]);
    if (all)
        return check_all(course, runner, command);
    if (command == "watch")
        return watch(course, runner, it, index >= 0);

    const auto &item = *it;
    if (verify)
        return runner.verify(item, command == "validate") ? 0 : 1;
    if (command == "solution")
        return runner.lesson(item, "run", "solution");

    stage(item);
    if (command == "check" || command == "complete")
        return check(course, runner, item, command == "complete") ? 0 : 1;
    return runner.lesson(item, command);
}

int dispatch(const QStringList &arguments)
{
    QCommandLineParser parser;
    configure_parser(parser);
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
    QString name = qEnvironmentVariable("ORRERY_WORKSHOP");
    if (!args.empty() && workshop_argument(args.first()))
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

    const auto action = parse_action(course, args, interactive);
    return execute(std::move(course), requested, action, interactive);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    std::setlocale(LC_CTYPE, "");
    try {
        return dispatch(app.arguments());
    } catch (const std::invalid_argument &error) {
        return usage(QString::fromUtf8(error.what()));
    } catch (const std::exception &error) {
        print(QString::fromUtf8(error.what()) + "\n", stderr);
        return 1;
    }
}
