#include "runner.hpp"

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QTextStream>
#include <QVersionNumber>

#include <algorithm>
#include <stdexcept>

namespace {

QString probe_version(const QString &program, const QString &minimum)
{
    if (minimum.isEmpty())
        return {};

    QProcess probe;
    probe.setProcessChannelMode(QProcess::MergedChannels);
    probe.start(program, {"--version"}, QIODevice::ReadOnly);
    if (!probe.waitForFinished(3000)) {
        probe.kill();
        probe.waitForFinished();
        return "--version failed";
    }
    const auto output = QString::fromUtf8(probe.readAll()).trimmed();
    static const QRegularExpression version{R"(^v?(\d+(?:\.\d+)*))"};
    const auto actual = QVersionNumber::fromString(version.match(output).captured(1));
    if (probe.exitStatus() != QProcess::NormalExit || probe.exitCode() || actual.isNull())
        return "could not determine version";
    if (actual.normalized() < QVersionNumber::fromString(minimum).normalized())
        return "found " + actual.toString() + ", need " + minimum + " or later";
    return {};
}

} // namespace

Runner::Runner(Course &course, const QString &requested) : course_(course)
{
    QStringList errors;
    for (const auto &spec : course.runners) {
        if (!requested.isEmpty() && spec.name != requested)
            continue;
        auto program = spec.command.first();
        if (program.contains('/')) {
            program = QFileInfo(program).absoluteFilePath();
#ifdef Q_OS_WIN
            if (QFileInfo(program).suffix().isEmpty())
                program += ".exe";
#endif
        }
        const auto path = QStandardPaths::findExecutable(program);
        if (path.isEmpty()) {
            errors << spec.name + ": " + spec.command.first() + " not found";
            continue;
        }
        if (const auto reason = probe_version(path, spec.minimum_version); !reason.isEmpty()) {
            errors << spec.name + ": " + reason;
            continue;
        }
        command_ = spec.command;
        command_.first() = path;
        course.use_runner(spec.name);
        return;
    }
    throw std::runtime_error(("No usable runner for " + course.name + ". " + errors.join(". ") + ".").toStdString());
}

int Runner::invoke(const QStringList &args, QByteArray *log) const
{
    auto command = command_;
    const auto program = command.takeFirst();
    QProcess process;
    process.setProcessChannelMode(log ? QProcess::MergedChannels : QProcess::ForwardedChannels);
    process.start(program, command + args, QIODevice::ReadOnly);
    if (!process.waitForFinished(-1))
        throw std::runtime_error((program + ": " + process.errorString()).toStdString());
    if (log)
        *log = process.readAll();
    if (process.exitStatus() != QProcess::NormalExit)
        throw std::runtime_error((program + " terminated unexpectedly.").toStdString());
    return process.exitCode();
}

int Runner::lesson(const Lesson &item, const QString &action, const QString &variant, QByteArray *log)
{
    auto folder = item.folder();
    if (variant != "work") {
        const auto tree = variant == "wrong" ? variant : variant + "s";
        const auto base = course_.build_root() + "/" + tree + "/answers/";
        // Some build systems configure all targets together. Supply a complete
        // isolated source tree before the first invocation for each variant.
        if (!staged_.contains(variant)) {
            for (const auto &other : course_.lessons)
                stage_answer(other, base + other.name, variant);
            staged_ << variant;
        }
        folder = base + item.name;
    }
    return invoke({action, course_.root(), item.name, folder, variant}, log);
}

int Runner::demo(const Demo &item, bool check) const
{
    return invoke({check ? "check-demo" : "demo", course_.root(), item.name,
                   course_.root() + "/demos/" + item.name, "solution"});
}

namespace {

// Check the inline commands a learner is invited to copy, without running them.
void check_references(const Course &course, const Lesson &item)
{
    const QRegularExpression command("`" + QRegularExpression::escape(course.launcher())
                                     + R"( ([a-z]+) ([^\s`]+)`)");
    const QStringList numbered{"edit", "show", "watch", "check", "hint", "run", "lint", "diff",
                               "reset", "solution", "verify", "validate"};
    const QStringList batch{"check", "verify", "validate", "reset"};
    const auto text = item.reading + "\n" + item.hints;
    for (const auto &match : command.globalMatch(text)) {
        const auto action = match.captured(1), target = match.captured(2);
        if (action == "demo" && std::ranges::find(course.demos, target, &Demo::name) != course.demos.end())
            continue;
        if (action == "docs" && std::ranges::find(course.docs, target, &Guide::name) != course.docs.end())
            continue;
        if (target == "all" && batch.contains(action))
            continue;
        static const QRegularExpression number{"^[0-9]{1,2}$"};
        const int id = target.toInt();
        if (numbered.contains(action) && number.match(target).hasMatch() && id > 0
            && id <= int(course.lessons.size()) && (action != "lint" || course.lessons[id - 1].lint))
            continue;
        throw std::runtime_error((item.name + " has an invalid command: " + match.captured()).toStdString());
    }
}

} // namespace

bool Runner::verify(const Lesson &item, bool validate)
{
    if (validate)
        check_references(course_, item);
    QTextStream out(stdout);
    const auto check = [&](const QString &variant, const QString &failure = {}) {
        QByteArray log;
        const auto status = lesson(item, "check", variant, &log);
        const auto output = QString::fromUtf8(log);
        if (failure.isEmpty() ? status == 0 : (status != 0 && output.contains(failure)))
            return true;

        out << item.name << " (" << variant << ") ";
        if (failure.isEmpty())
            out << "failed";
        else if (status == 0)
            out << "unexpectedly passed";
        else
            out << "did not report “" << failure << "”";
        out << '\n' << output << Qt::endl;
        return false;
    };

    out << "Checking " << item.name << " … " << Qt::flush;
    if (!check("solution"))
        return false;
    if (validate && !check("starter", item.failure))
        return false;
    const bool wrong = validate && !item.wrong_failure.isEmpty();
    if (wrong && !check("wrong", item.wrong_failure))
        return false;
    out << "solution passed";
    if (validate)
        out << (wrong ? ", starter and wrong answer rejected" : ", starter rejected");
    out << Qt::endl;
    return true;
}
