#include "runner.hpp"

#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVersionNumber>

#include <algorithm>

namespace {

Result decode(const QByteArray &bytes, const QString &errors, int exit_code)
{
    if (exit_code && bytes.trimmed().isEmpty() && !errors.trimmed().isEmpty())
        return Result::problem("The runner exited before reporting a result.", "runner.start",
                               Status::error, errors);
    QJsonParseError parse_error;
    const auto doc = QJsonDocument::fromJson(bytes, &parse_error);
    const auto data = doc.object();
    auto error = doc.isNull() ? "Invalid runner JSON: " + parse_error.errorString()
                              : runner_result_error(data);
    auto result = Result::from_json(data);
    if (error.isEmpty() && result.exit_code() != exit_code)
        error = "Runner exit code disagrees with its reported status.";
    if (error.isEmpty() && !result.ok() && result.diagnostics.empty())
        error = "A failing runner must provide a diagnostic.";
    if (error.isEmpty() && result.ok() && std::ranges::any_of(result.diagnostics, [](const QJsonValue &entry) {
            return entry["severity"] == "error";
        }))
        error = "A passing runner reported an error diagnostic.";
    if (!error.isEmpty())
        return Result::problem(error, "runner.protocol", Status::error, QString::fromUtf8(bytes) + errors);
    if (!errors.isEmpty())
        result.output += "\n" + errors;
    return result;
}

Result invoke(const QStringList &command, int protocol, const QStringList &args)
{
    const auto &action = args.first();
    const bool live = action == "run" || action == "demo";
    const bool structured = protocol == 2 && !live;
    QProcess process;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("ORRERY_PROTOCOL", QString::number(protocol));
    process.setProcessEnvironment(env);
    if (live)
        process.setProcessChannelMode(QProcess::ForwardedChannels);
    else if (!structured)
        process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(command.first(), command.mid(1) + args, QIODevice::ReadOnly);
    if (!process.waitForStarted(5000))
        return Result::problem(command.first() + ": " + process.errorString(), "runner.start");
    if (!process.waitForFinished(action == "doctor" ? 10000 : -1)) {
        process.kill();
        process.waitForFinished();
        return Result::problem(action + " timed out.", "runner.timeout");
    }
    const auto bytes = process.readAllStandardOutput();
    const auto errors = structured ? QString::fromUtf8(process.readAllStandardError()) : QString{};
    if (process.exitStatus() != QProcess::NormalExit)
        return Result::problem(command.first() + " terminated unexpectedly.", "runner.crash",
                               Status::error, QString::fromUtf8(bytes) + errors);
    if (structured)
        return decode(bytes, errors, process.exitCode());

    const auto log = QString::fromUtf8(bytes);
    if (process.exitCode())
        return Result::problem(action + " failed.", "runner.exit", Status::failed, log);
    return {Status::passed, action + " succeeded.", {}, log};
}

Result probe(const Course &course, const RunnerSpec &spec, QStringList &command)
{
    auto program = spec.command.first();
    if (program.contains('/')) {
        program = QFileInfo(program).absoluteFilePath();
#ifdef Q_OS_WIN
        if (QFileInfo(program).suffix().isEmpty())
            program += ".exe";
#endif
    }
    const auto path = QStandardPaths::findExecutable(program);
    if (path.isEmpty())
        return Result::problem(spec.command.first() + " not found. Check your installation and PATH.",
                               "runner.missing");
    command = spec.command;
    command.first() = path;
    if (!spec.minimum_version.isEmpty()) {
        QProcess version;
        version.setProcessChannelMode(QProcess::MergedChannels);
        version.start(path, {"--version"}, QIODevice::ReadOnly);
        if (!version.waitForFinished(3000)) {
            version.kill();
            version.waitForFinished();
            return Result::problem("--version failed for " + path, "runner.version");
        }
        static const QRegularExpression pattern{R"(^v?(\d+(?:\.\d+)*))"};
        const auto text = QString::fromUtf8(version.readAll()).trimmed();
        const auto actual = QVersionNumber::fromString(pattern.match(text).captured(1));
        if (version.exitStatus() != QProcess::NormalExit || version.exitCode() || actual.isNull())
            return Result::problem("Could not determine the version of " + path, "runner.version");
        if (actual.normalized() < QVersionNumber::fromString(spec.minimum_version).normalized())
            return Result::problem("Found " + actual.toString() + ", need " + spec.minimum_version
                                   + " or later.", "runner.version");
    }

    if (course.runner_protocol == 1)
        return {Status::passed, "Executable found. Protocol 1 has no dependency checks."};

    auto result = invoke(command, course.runner_protocol,
                         {"doctor", course.root(), spec.name, course.root(), "work"});
    if (!result.ok())
        return result;
    const auto actions = result.context["actions"].toArray();
    QStringList required{"check", "run"};
    if (!course.demos.empty())
        required << "demo" << "check-demo";
    if (std::ranges::any_of(course.lessons, &Lesson::lint))
        required << "lint";
    for (const auto &action : required)
        if (!actions.contains(action))
            return Result::problem("Runner does not advertise the required action '" + action + "'.",
                                   "runner.capability");
    return result;
}

// Discovery stops at the first usable candidate. Doctor also inspects the
// alternatives so learners can see how an explicit override would behave.
Result inspect(const Course &course, const QString &requested, QStringList *selected)
{
    QString choice;
    QJsonArray runners;
    QStringList lines;
    for (const auto &spec : course.runners) {
        if (!requested.isEmpty() && spec.name != requested)
            continue;
        QStringList command;
        auto report = probe(course, spec, command);
        report.context["runner"] = spec.name;
        if (!command.isEmpty())
            report.context["executable"] = command.first();
        if (choice.isEmpty() && report.ok()) {
            choice = spec.name;
            if (selected) {
                *selected = command;
                return report;
            }
        }
        runners.append(report.json());
        lines << "  " + spec.name + (report.ok() ? "  [ready]" : "  [unavailable]")
                 + (command.isEmpty() ? "" : "  " + command.first())
              << "    " + report.text(!report.ok()).trimmed().replace('\n', "\n    ");
        if (report.context.contains("actions"))
            lines << "    Actions  " + report.context["actions"].toVariant().toStringList().join(", ");
    }
    Result result = choice.isEmpty()
        ? Result::problem("No usable runner for " + course.name + ".", "runner.unavailable")
        : Result{Status::passed, course.name + "  ·  selected " + choice};
    if (choice.isEmpty() && !course.requirements.empty())
        lines << "  Requires  " + course.requirements.join(", ");
    result.output = lines.join('\n');
    result.context = {{"workshop", course.name}, {"runner_protocol", course.runner_protocol},
                      {"selected", choice}, {"runners", runners}};
    return result;
}

} // namespace

Runner::Runner(Course &course, const QString &requested)
    : course_(course), readiness_(inspect(course, requested, &command_))
{
    if (readiness_.ok())
        course.use_runner(readiness_.context["runner"].toString());
}

Result Runner::doctor(const Course &course, const QString &requested)
{
    return inspect(course, requested, nullptr);
}

Result Runner::lesson(const Lesson &item, const QString &action, const QString &variant)
{
    auto folder = item.folder();
    if (variant != "work") {
        const bool overlay = variant.startsWith("variants/");
        const auto tree = overlay ? "variants/" + item.id + "/" + variant.section('/', 1)
                                  : variant == "wrong" ? variant : variant + "s";
        const auto base = course_.build_root() + "/" + tree + "/answers/";
        // Some build systems configure all targets together. Supply a complete
        // isolated source tree before the first invocation for each variant.
        if (!staged_.contains(tree)) {
            for (const auto &other : course_.lessons)
                stage_answer(other, base + other.name,
                             overlay && other.id != item.id ? "solution" : variant);
            staged_ << tree;
        }
        folder = base + item.name;
    }
    auto result = invoke(command_, course_.runner_protocol, {action, course_.root(), item.name, folder, variant});
    result.context["lesson"] = item.id;
    result.context["variant"] = variant;
    return result;
}

Result Runner::demo(const Demo &item, bool check) const
{
    auto result = invoke(command_, course_.runner_protocol, {check ? "check-demo" : "demo", course_.root(),
                         item.name, course_.root() + "/demos/" + item.name, "solution"});
    result.context["demo"] = item.name;
    return result;
}

Result Runner::verify(const Lesson &item, bool validate)
{
    std::vector<Variant> cases{{"solution", {}}};
    if (validate && !item.confirm) {
        cases.push_back({"starter", item.failure});
        cases.insert(cases.end(), item.variants.begin(), item.variants.end());
    }

    QStringList notes;
    QJsonArray results;
    Result report{Status::passed, item.name};
    for (const auto &[variant, failure] : cases) {
        auto result = lesson(item, "check", variant);
        // Only legacy runners use unstructured console output as evidence.
        const bool matched = failure.isEmpty() ? result.ok()
            : result.status == Status::failed && (course_.runner_protocol == 1
                ? result.output.contains(failure) : result.mentions(failure));
        result.context["matched"] = matched;
        results.append(result.json());
        if (!matched) {
            if (result.ok())
                result = Result::problem("Unexpectedly passed.", "validation.unexpected-pass", Status::failed);
            else if (!failure.isEmpty() && result.status == Status::failed)
                result.summary = "Did not report “" + failure + "”. " + result.summary;
            report = std::move(result);
            report.summary = item.name + " (" + variant + ") " + report.summary;
            report.context["variant"] = variant;
            break;
        }
        notes << (item.confirm ? "example" : variant) + (failure.isEmpty() ? " passed" : " rejected");
    }
    if (report.ok())
        report.summary += "  ·  " + notes.join(", ");
    report.context["lesson"] = item.id;
    report.context["results"] = results;
    return report;
}
