#include "diagnostics.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLibraryInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>

#include <cstdio>
#include <stdexcept>

namespace {

// Capture the full transcript for protocol 2. Interactive previews stream
// directly to the terminal instead.
int run(const QString &program, const QStringList &args, QByteArray *log = nullptr)
{
    QProcess process;
    process.setProcessChannelMode(log ? QProcess::MergedChannels : QProcess::ForwardedChannels);
    process.start(program, args, QIODevice::ReadOnly);
    if (!process.waitForFinished(-1))
        throw std::runtime_error((program + ": " + process.errorString()).toStdString());
    if (log)
        *log += process.readAll();
    if (process.exitStatus() != QProcess::NormalExit)
        throw std::runtime_error((program + " terminated unexpectedly.").toStdString());
    return process.exitCode();
}

int check(const QString &build, const QString &id, QByteArray *transcript)
{
    QByteArray log;
    const int status = run("ctest", {"--test-dir", build, "--no-tests=error", "--output-on-failure",
                                     "-R", "^" + id + "-"}, transcript ? transcript : &log);
    if (!status || transcript)
        return status;

    // Strip the CTest summary while keeping Qt's file names and assertions.
    static const QRegularExpression summary{
        R"(^(Test project |Testing workshop$| +Start [0-9]+:|[0-9]+/[0-9]+ Test .*([*]Failed|Passed)))"};
    QTextStream output(stdout);
    for (const auto &line : QString::fromUtf8(log).replace("\r\n", "\n").split('\n')) {
        if (line.contains("% tests passed"))
            break;
        if (!line.isEmpty() && !summary.match(line).hasMatch())
            output << line << '\n';
    }
    return status;
}

int launch(const QString &build, const QString &target, const QStringList &args = {})
{
    auto file = QDir(build).absoluteFilePath("bin/" + target);
#ifdef Q_OS_WIN
    file += ".exe";
#endif
    return run(file, args);
}

int run_lesson(const QString &course, const QString &name, const QString &folder, const QString &build)
{
    QFile file(course + "/workshop.json");
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error(file.errorString().toStdString());
    const auto manifest = QJsonDocument::fromJson(file.readAll());
    for (const auto &lesson : manifest["lessons"].toArray()) {
        if (lesson[u"name"].toString() != name)
            continue;
        if (lesson[u"kind"].toString() != "preview")
            return launch(build, "lesson_" + name.section('-', 0, 0));
        qputenv("WORKSHOP_TITLE", manifest["title"].toString().toUtf8());
        return launch(build, "preview", {folder + "/Main.qml", QDir(build + "/qml").absolutePath()});
    }
    throw std::runtime_error("No matching Qt lesson in the manifest.");
}

int dispatch(const QStringList &args, QByteArray *transcript)
{
    if (args.size() != 5)
        throw std::runtime_error("Usage: qt-runner ACTION COURSE_DIR NAME FOLDER VARIANT");
    const auto &action = args[0], &course = args[1], &name = args[2], &folder = args[3], &variant = args[4];
    const bool demo = action == "demo" || action == "check-demo";
    if (!demo && action != "check" && action != "run" && action != "lint")
        throw std::runtime_error("Unknown Qt action.");
    const bool work = !demo && variant == "work";
    const auto root = "build/" + course;
    const auto build = demo ? root + "/solutions"
                     : work ? root + "/dev"
                            : QDir::cleanPath(folder + "/../..");
    const auto id = name.section('-', 0, 0);

    // Re-evaluate editable build scripts even if a copy preserved an older timestamp.
    if (!QFileInfo::exists(build + "/build.ninja") ||
        (work && QFileInfo::exists(course + "/exercises/" + name + "/solution/CMakeLists.txt"))) {
        QStringList options{"--preset", work ? "dev" : "solutions", "-B", build,
                            "--log-level=WARNING", "-DWORKSHOP_DIR:PATH=" + QDir(course).absolutePath()};
        if (work)
            options << "-DWORKSHOP_WORKSPACE:PATH=" + QFileInfo(folder).absolutePath();
        if (work || variant == "starter" || variant == "wrong" || variant.startsWith("variants/"))
            options << "-DWORKSHOP_PRESTAGED=ON";
        if (run("cmake", options, transcript))
            return 1;
    }

    const QStringList build_args{"--build", build, "--target"};
    if (action == "lint")
        return run("cmake", build_args + QStringList{"lint_" + id}, transcript);
    QByteArray log;
    if (run("cmake", build_args + QStringList{demo ? name : "prepare_" + id}, transcript ? transcript : &log)) {
        QTextStream(stderr) << QString::fromLocal8Bit(log);
        return 1;
    }
    if (action == "check")
        return check(build, id, transcript);
    if (action == "run")
        return run_lesson(course, name, folder, build);
    return action == "demo" ? launch(build, name) : 0;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments().mid(1);
    const auto action = args.value(0);
    const bool structured = qEnvironmentVariable("ORRERY_PROTOCOL") == "2" && action != "run" && action != "demo";
    if (qEnvironmentVariableIsEmpty("Qt6_ROOT"))
        qputenv("Qt6_ROOT", QLibraryInfo::path(QLibraryInfo::PrefixPath).toLocal8Bit());
    QByteArray transcript;
    try {
        if (structured && action == "doctor")
            return protocol::doctor();
        const int status = dispatch(args, structured ? &transcript : nullptr);
        return structured ? protocol::result(action, args[3], status, transcript) : status;
    } catch (const std::exception &error) {
        if (structured)
            return protocol::error(QString::fromUtf8(error.what()), transcript);
        QTextStream(stderr) << QString::fromUtf8(error.what()) << '\n';
        return 1;
    }
}
