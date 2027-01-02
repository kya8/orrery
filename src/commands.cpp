#include "commands.hpp"
#include "lessons.hpp"

#include <QRegularExpression>

#include <algorithm>
#include <stdexcept>

namespace {

const QStringList commands{"doctor", "lessons", "docs", "show", "hint", "edit", "watch", "check", "run", "lint",
                           "complete", "solution", "diff", "refresh", "reset", "demo", "verify", "review", "validate"};
const QRegularExpression digits{"^[0-9]+$"};

} // namespace

void usage_error(const QString &message)
{
    throw std::invalid_argument(message.toStdString());
}

void require_json_command(const QString &command)
{
    static const QStringList supported{"doctor", "check", "complete", "lint", "verify", "validate", "review"};
    if (!supported.contains(command))
        usage_error("This command does not support --json. Try 'orrery --help'.");
}

void configure_parser(QCommandLineParser &parser)
{
    parser.addOption({{"h", "help"}, "Show help."});
    parser.addOption({{"V", "version"}, "Print the version."});
    parser.addOption({{"r", "runner"}, "Select a runner.", "name"});
    parser.addOption({"json", "Return structured diagnostics."});
    parser.addOption({"plain", "Use plain text."});
}

bool workshop_argument(const QString &name)
{
    return !commands.contains(name) && name != "workshops" && name != "help"
           && name != "new" && name != "templates" && !digits.match(name).hasMatch();
}

void require_available(const Lesson &item, const QString &command)
{
    if (command == "complete" && !item.confirm)
        usage_error("Use check for this lesson. Only self-assessed activities use complete.");
    if (item.confirm && (command == "edit" || command == "solution" || command == "diff"))
        usage_error("This activity has no files to edit or compare. Use run to explore it.");
    if (command == "lint" && !item.lint)
        usage_error("This lesson has no lint command.");
}

// Resolve both learner commands and documentation examples without running them.
Action parse_action(const Course &course, QStringList args, bool interactive)
{
    const auto &lessons = course.lessons;
    if (args.empty())
        return {interactive ? "watch" : "show"};

    QString command;
    if (commands.contains(args.first()))
        command = args.takeFirst();
    else if (digits.match(args.first()).hasMatch()
             || std::ranges::find(lessons, args.first(), &Lesson::id) != lessons.end())
        command = interactive ? "tui" : "show";
    else
        usage_error("Unknown command '" + args.first() + "'. Try 'orrery --help'.");

    if (args.size() > 1 || ((command == "lessons" || command == "review" || command == "doctor") && !args.empty()))
        usage_error("Unexpected argument '" + args.last() + "'. Try 'orrery --help'.");
    const auto target = args.value(0);
    if (command == "docs") {
        if (course.docs.empty())
            usage_error("No guides available for " + course.name + ".");
        if (args.empty())
            return {command};
        const auto doc = std::ranges::find(course.docs, target, &Guide::name);
        if (doc == course.docs.end())
            usage_error("Unknown guide '" + target + "'. Try " + course.launcher() + " docs.");
        return {command, int(doc - course.docs.begin())};
    }
    if (command == "demo") {
        const auto demo = args.empty() ? course.demos.begin() : std::ranges::find(course.demos, target, &Demo::name);
        if (demo == course.demos.end())
            usage_error("No such demo. Try " + course.launcher() + " lessons.");
        return {command, int(demo - course.demos.begin())};
    }
    if (command == "complete" && args.empty())
        usage_error("Specify which activity to complete.");

    const bool verify = command == "verify" || command == "validate";
    if (args.empty())
        return {command, -1, verify};
    if (target == "all" && (verify || command == "check" || command == "reset"))
        return {command, -1, true};

    const auto item = std::ranges::find(lessons, target, &Lesson::id);
    const int index = item != lessons.end() ? int(item - lessons.begin())
                    : digits.match(target).hasMatch() ? target.toInt() - 1 : -1;
    if (index < 0 || index >= int(lessons.size()))
        usage_error("Choose a lesson id or number from 01 to " + lessons.back().number + ".");
    require_available(lessons[index], command);
    return {command, index};
}
