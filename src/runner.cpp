#include "runner.hpp"

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QTextStream>
#include <QVersionNumber>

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
    return invoke({action, course_.root(), item.name, folder, variant}, log);
}

int Runner::demo(const Demo &item, bool check) const
{
    return invoke({check ? "check-demo" : "demo", course_.root(), item.name,
                   course_.root() + "/demos/" + item.name, "solution"});
}

bool Runner::verify(const Lesson &item, bool validate)
{
    QTextStream out(stdout);
    const auto check = [&](const QString &variant, const QString &failure = {}) {
        QByteArray log;
        const auto status = lesson(item, "check", variant, &log);
        const auto output = QString::fromUtf8(log);
        if (failure.isEmpty() ? status == 0 : (status != 0 && output.contains(failure)))
            return true;

        out << "\n" << item.name << " (" << variant << ") ";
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
    out << (item.confirm ? "example passed" : "solution passed");
    if (validate && !item.confirm) {
        if (!check("starter", item.failure))
            return false;
        out << (item.failure.isEmpty() ? ", starter passed" : ", starter rejected");
        for (const auto &variant : item.variants) {
            if (!check(variant.path, variant.failure))
                return false;
            out << ", " << variant.path << (variant.failure.isEmpty() ? " passed" : " rejected");
        }
    }
    out << Qt::endl;
    return true;
}
