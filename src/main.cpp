#include "commands.hpp"
#include "runner.hpp"
#include "scaffold.hpp"
#include "tui/job.hpp"
#include "tui/terminal.hpp"
#include "tui/workshop.hpp"

#include <QCoreApplication>
#include <QEventLoop>
#include <QJsonDocument>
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

Usage: orrery [options] [workshop] [command] [arguments...]

  orrery                  Pick a workshop, or resume ORRERY_WORKSHOP
  orrery workshops        List workshops and runners
  orrery js-ts            Resume JavaScript and TypeScript
  orrery asm docs         Browse the assembly guides
  orrery qml 04           Open a lesson directly
  orrery js-ts -r bun     Choose a runner explicitly

Commands
  doctor                  Check setup for the chosen workshop or all workshops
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
  reset [id|all]          Restore starters. Only 'reset all' asks first.
  demo [name]             Launch the first demo or choose one by name

Authoring
  templates               List templates, runners and completion modes
  new workshop SLUG --template NAME
                          Copy a template into workshops/SLUG
  new lesson ID [--completion check|confirm]
                          Append an example to the selected workshop
  review                  Inspect the package without invoking a runner
  verify [id]             Check answers, self-assessed examples and demos
  validate [id]           Review, verify and test starters and variants

  Use --title TITLE to name either item and --dry-run to preview paths.
  Lessons default to check and infer a template from the workshop's runners.
  Use --template NAME to choose among matches.

  orrery new workshop weather --template js-ts
  orrery weather new lesson forecast --completion confirm --dry-run

Options
  -r, --runner NAME       Override ORRERY_RUNNER and automatic discovery
      --json              Report templates, new, doctor, check, complete,
                          lint, review, verify or validate as one JSON object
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

int report(Result result, bool json, const QString &action = {}, const Course *course = nullptr)
{
    if (json) {
        if (!action.isEmpty())
            result.context["action"] = action;
        if (course) {
            result.context["workshop"] = course->name;
            if (!course->runner_name.isEmpty())
                result.context["runner"] = course->runner_name;
        }
        print(QString::fromUtf8(QJsonDocument(result.json()).toJson(QJsonDocument::Compact)) + "\n");
    } else {
        const bool raw = !result.ok() || action == "lint" || action == "doctor"
                         || action == "templates" || action == "new";
        auto text = result.text(raw);
        if (!text.endsWith('\n'))
            text += '\n';
        print(text, result.status == Status::error ? stderr : stdout);
    }
    return result.exit_code();
}

int live_status(const Result &result)
{
    // Live programs already streamed their output. Surface launch errors too.
    return result.status == Status::error ? report(result, false) : result.exit_code();
}

Result check(const Course &course, Runner &runner, const Lesson &item, bool confirm = false)
{
    if (const auto changed = changed_support(item); !changed.empty())
        return Result::problem("Support files differ. Run " + course.launcher() + " refresh " + item.id
                               + " to back up and update " + changed.join(", ") + ".", "workshop.stale");

    const auto digest = fingerprint(item);
    auto result = runner.lesson(item, "check");
    if (result.status == Status::error)
        return result;
    if (digest != fingerprint(item))
        return Result::problem("Files changed during the check. Run it again.", "workshop.changed");
    if (!result.ok()) {
        clear_progress(item);
        result.context["hint_command"] = course.launcher() + " hint " + item.id;
        return result;
    }

    if (item.confirm && !confirm && !passed(item))
        return Result::problem("Example works. When ready, run " + course.launcher() + " complete "
                               + item.id + ".", "activity.confirm", Status::failed);
    if (!item.confirm && item.failure.isEmpty()
        && std::ranges::all_of(item.files, [&](const auto &file) {
            return contents(item.folder() + "/" + file) == contents(item.source + "/" + file);
        }))
        return Result::problem("The example works. Try the task and save your changes before checking again.",
                               "activity.unchanged", Status::failed);

    record_progress(item, digest);
    result.summary = "Passed  ·  " + item.name;
    return result;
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
        usage_error("No workshops found in workshops/.");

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

// Batch commands stream progress in a terminal and return a single nested
// result for tools. An installation error outranks a failed exercise.
class Batch {
public:
    Batch(QString action, bool json) : action_(std::move(action)), json_(json) {}

    void add(const Result &result)
    {
        status_ = std::max(status_, result.status);
        if (json_)
            results_.append(result.json());
        else
            report(result, false, action_);
    }

    int finish(const Course *course = nullptr) const
    {
        if (!json_)
            return int(status_);
        Result result{status_, status_ == Status::passed ? "All checks passed." : "Some checks did not pass."};
        result.context["results"] = results_;
        return report(result, true, action_, course);
    }

private:
    QString action_;
    bool json_;
    Status status_ = Status::passed;
    QJsonArray results_;
};

int doctor_all(bool json)
{
    const auto names = workshops();
    if (names.empty())
        usage_error("No workshops found in workshops/.");
    Batch checks("doctor", json);
    for (const auto &name : names) {
        try {
            checks.add(Runner::doctor(load_course(name), {}));
        } catch (const std::exception &error) {
            auto result = Result::problem(name + ": " + QString::fromUtf8(error.what()), "workshop.invalid");
            result.context["workshop"] = name;
            checks.add(result);
        }
    }
    return checks.finish();
}

int check_all(const Course &course, Runner &runner, const QString &command, bool json)
{
    Batch checks(command, json);
    for (const auto &item : course.lessons) {
        if (command == "check") {
            stage(item);
            auto result = check(course, runner, item);
            result.context["lesson"] = item.id;
            checks.add(result);
        } else {
            checks.add(runner.verify(item, command == "validate"));
        }
    }
    if (command == "check") {
        if (!json)
            list_lessons(course);
    } else {
        for (const auto &demo : course.demos) {
            auto result = runner.demo(demo, true);
            result.summary = "Demo " + demo.name + "  ·  " + result.summary;
            checks.add(result);
        }
    }
    return checks.finish(&course);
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
            if (!report(check(course, runner, *it), false, "check"))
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

int execute(Course course, const QString &requested, const Action &action, bool interactive, bool json)
{
    const auto &[command, index, all] = action;
    const auto &lessons = course.lessons;
    const bool verify = command == "verify" || command == "validate";
    if (command == "review" || command == "validate") {
        review_course(course);
        if (command == "review")
            return report({Status::passed, "Workshop review passed  ·  " + course.name}, json, command, &course);
        if (!json)
            print("Workshop review passed  ·  " + course.name + "\n");
    }
    if (!requested.isEmpty() && !course.runner_names().contains(requested))
        usage_error("Unknown runner '" + requested + "' for " + course.name
                     + ". Choose " + course.runner_names().join(" or ") + ".");

    if (command == "doctor")
        return report(Runner::doctor(course, requested), json, command, &course);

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
            return report({Status::passed, "All lessons passed. Revisit a lesson by number."},
                          json, command, &course);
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
    if (!runner.readiness().ok())
        return report(runner.readiness(), json, command, &course);
    if (interactive && (command == "watch" || command == "tui"))
        return run_workshop(std::move(course), command, index);
    if (command == "demo")
        return live_status(runner.demo(course.demos[index]));
    if (all)
        return check_all(course, runner, command, json);
    if (command == "watch")
        return watch(course, runner, it, index >= 0);

    const auto &item = *it;
    if (verify)
        return report(runner.verify(item, command == "validate"), json, command, &course);
    if (command == "solution")
        return live_status(runner.lesson(item, "run", "solution"));

    stage(item);
    if (command == "run")
        return live_status(runner.lesson(item, "run"));
    auto result = command == "lint" ? runner.lesson(item, command)
                                    : check(course, runner, item, command == "complete");
    result.context["lesson"] = item.id;
    return report(result, json, command, &course);
}

int dispatch(const QStringList &arguments, bool json)
{
    QCommandLineParser parser;
    configure_parser(parser);
    configure_scaffolding(parser);
    if (!parser.parse(arguments))
        usage_error(parser.errorText() + " Try 'orrery --help'.");
    if (arguments.contains("--dry-run") && !parser.isSet("dry-run"))
        usage_error("Missing option value before --dry-run.");
    auto args = parser.positionalArguments();
    if (json && (parser.isSet("help") || parser.isSet("version") || args.value(0) == "help"
                 || args.value(0) == "workshops"))
        usage_error("This command does not support --json.");
    if (parser.isSet("help") || args.value(0) == "help") {
        print(help);
        return 0;
    }
    if (parser.isSet("version")) {
        print("Orrery " ORRERY_VERSION "\n");
        return 0;
    }
    QString workshop;
    if (!args.empty() && workshop_argument(args.first()))
        workshop = args.takeFirst();
    if (args.value(0) == "new")
        return report(scaffold(parser, workshop, args), json, "new");
    reject_scaffold_options(parser);
    if (workshop.isEmpty() && args.value(0) == "templates") {
        if (args.size() != 1 || parser.isSet("runner"))
            usage_error("Usage: orrery templates [--json]");
        return report(list_templates(), json, "templates");
    }
    if (workshop.isEmpty() && args.value(0) == "workshops") {
        if (args.size() != 1)
            usage_error("Usage: orrery workshops");
        return list_workshops();
    }

    const bool interactive = !json && !parser.isSet("plain") && Terminal::interactive();
    const auto name = workshop.isEmpty() ? qEnvironmentVariable("ORRERY_WORKSHOP") : workshop;

    const auto requested = parser.isSet("runner") ? parser.value("runner") : qEnvironmentVariable("ORRERY_RUNNER");
    if (parser.isSet("runner") && requested.isEmpty())
        usage_error("Specify a runner with --runner NAME.");

    if (json)
        require_json_command(args.value(0));

    Course course;
    if (name.isEmpty()) {
        if (args == QStringList{"doctor"}) {
            if (!requested.isEmpty())
                usage_error("Choose a workshop when specifying a runner for doctor.");
            return doctor_all(json);
        }
        if (!args.empty())
            usage_error("Choose a workshop on the command line or set ORRERY_WORKSHOP. Try 'orrery workshops'.");
        if (!interactive)
            return list_workshops();
        bool failed = false;
        auto courses = discover(failed);
        if (courses.empty())
            usage_error("No workshops found in workshops/.");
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
    return execute(std::move(course), requested, action, interactive, json);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    std::setlocale(LC_CTYPE, "");
    const bool json = app.arguments().contains("--json");
    try {
        return dispatch(app.arguments(), json);
    } catch (const std::invalid_argument &error) {
        return report(Result::problem(QString::fromUtf8(error.what()), "cli.usage"), json);
    } catch (const std::exception &error) {
        return report(Result::problem(QString::fromUtf8(error.what()), "orrery.error"), json);
    }
}
