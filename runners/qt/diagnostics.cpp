#include "diagnostics.hpp"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QVersionNumber>

#include <cstdio>

namespace protocol {
namespace {

QJsonObject diagnostic(const QString &code, const QString &message, const QString &severity = "error")
{
    return {{"code", "qt." + code}, {"severity", severity}, {"message", message}};
}

int report(const QString &status, const QString &summary, const QJsonArray &diagnostics,
           const QByteArray &transcript = {}, bool doctor = false)
{
    QJsonObject body{{"protocol", 2}, {"status", status}, {"summary", summary},
                     {"diagnostics", diagnostics}, {"output", QString::fromUtf8(transcript)}};
    if (doctor)
        body["actions"] = QJsonArray{"check", "run", "lint", "demo", "check-demo"};
    const auto json = QJsonDocument(body).toJson(QJsonDocument::Compact);
    std::fwrite(json.constData(), 1, json.size(), stdout);
    std::fputc('\n', stdout);
    return status == "passed" ? 0 : status == "failed" ? 1 : 2;
}

QJsonObject probe(const QString &tool, QVersionNumber minimum = {}, const QStringList &paths = {})
{
    const auto executable = QStandardPaths::findExecutable(tool, paths);
    const auto requirement = tool + (minimum.isNull() ? "" : " " + minimum.toString() + "+");
    auto failure = diagnostic(tool, requirement + " is unavailable.");
    failure["hint"] = paths.empty() ? "Install " + requirement + " and add it to PATH."
                                   : "Install the Qt QML tools in your desktop kit.";
    if (executable.isEmpty())
        return failure;

    QProcess process;
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(executable, {"--version"}, QIODevice::ReadOnly);
    if (!process.waitForFinished(1200)) {
        process.kill();
        process.waitForFinished();
        return failure;
    }
    static const QRegularExpression version{R"(\b\d+\.\d+(?:\.\d+)?\b)"};
    const auto text = version.match(QString::fromUtf8(process.readAll())).captured();
    const auto number = QVersionNumber::fromString(text);
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() || number.isNull())
        return failure;
    if (number < minimum) {
        failure["message"] = "Found " + tool + " " + text + ", need " + requirement + ".";
        return failure;
    }
    return diagnostic(tool, tool + " " + text + " at " + executable, "info");
}

void location(QJsonObject &item, const QDir &folder, QString path, int line, int column = 0)
{
    if (path.startsWith("file:"))
        path = QUrl(path).toLocalFile();
    path = QDir::fromNativeSeparators(path);
    // CMake prints repository-relative paths. Qt Test usually uses absolute
    // paths, and compilers can refer directly to the exercise's local files.
    if (QDir::isAbsolutePath(path) || !folder.exists(path))
        path = folder.relativeFilePath(QFileInfo(path).absoluteFilePath());
    if (!path.startsWith("../") && !QDir::isAbsolutePath(path) && folder.exists(path)) {
        item["file"] = path;
        if (line > 0)
            item["line"] = line;
        if (column > 0)
            item["column"] = column;
    }
}

QJsonArray parse_diagnostics(const QDir &folder, const QString &output)
{
    static const QRegularExpression test{R"(^FAIL!\s*:\s*\S+\(\)\s*(.*))"};
    static const QRegularExpression value{R"(^(Actual|Expected)\s*\(.*\)\s*:\s*(.+))"};
    static const QRegularExpression loc{R"(^Loc: \[(.+)\((\d+)\)\])"};
    static const QRegularExpression source{
        R"(^(?:(Warning|Error): )?(.+?):(\d+)(?:[:,](\d+))?:\s*(?:(warning|fatal error|error|note): )?(.+))"};
    static const QRegularExpression msvc{R"(^(.+)\((\d+)(?:,(\d+))?\):\s*(error|warning|fatal error) (.+))"};
    static const QRegularExpression cmake{R"(^CMake Error at (.+):(\d+).*)"};

    QJsonArray items;
    QJsonObject assertion;
    const auto lines = output.split('\n');
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const auto line = lines[i].trimmed();
        if (const auto match = test.match(line); match.hasMatch()) {
            if (!assertion.empty())
                items.append(assertion);
            assertion = diagnostic("assertion", match.captured(1).isEmpty() ? line : match.captured(1));
        } else if (const auto match = value.match(line); !assertion.empty() && match.hasMatch()) {
            assertion[match.captured(1).toLower()] = match.captured(2);
        } else if (const auto match = loc.match(line); !assertion.empty() && match.hasMatch()) {
            location(assertion, folder, match.captured(1), match.captured(2).toInt());
            items.append(assertion);
            assertion = {};
        } else if (const auto match = source.match(line); match.hasMatch()) {
            const bool warning = match.captured(1) == "Warning" || match.captured(5) == "warning";
            const auto severity = warning ? "warning" : match.captured(5) == "note" ? "info" : "error";
            auto item = diagnostic(match.captured(2).endsWith(".qml") ? "qml" : "compiler",
                                   match.captured(6), severity);
            location(item, folder, match.captured(2), match.captured(3).toInt(), match.captured(4).toInt());
            // A failed import reports the test's call site first, followed
            // by the syntax error in the learner's component.
            if (item["file"].toString().startsWith("tst_"))
                continue;
            if (!items.contains(item))
                items.append(item);
        } else if (const auto match = msvc.match(line); match.hasMatch()) {
            auto item = diagnostic("compiler", match.captured(5), match.captured(4) == "warning" ? "warning" : "error");
            location(item, folder, match.captured(1), match.captured(2).toInt(), match.captured(3).toInt());
            items.append(item);
        } else if (const auto match = cmake.match(line); match.hasMatch()) {
            const auto detail = lines.value(i + 1).trimmed();
            auto item = diagnostic("configure", detail.isEmpty() ? line : detail);
            location(item, folder, match.captured(1), match.captured(2).toInt());
            items.append(item);
        } else if (line.startsWith("No :/") || line.startsWith("Expected ")) {
            items.append(diagnostic("check", line));
        }
    }
    if (!assertion.empty())
        items.append(assertion);
    return items;
}

} // namespace

int doctor()
{
    const QDir kit(qEnvironmentVariable("Qt6_ROOT"));
    const bool linked = kit == QDir(QLibraryInfo::path(QLibraryInfo::PrefixPath));
    const auto lib = linked ? QLibraryInfo::path(QLibraryInfo::LibrariesPath) : kit.filePath("lib");
    const auto bin = linked ? QLibraryInfo::path(QLibraryInfo::BinariesPath) : kit.filePath("bin");
    const auto libexec = linked ? QLibraryInfo::path(QLibraryInfo::LibraryExecutablesPath) : kit.filePath("libexec");
    QJsonArray items{probe("cmake", {3, 25}), probe("ctest", {3, 25}), probe("ninja"),
                     probe("qmllint", {6, 8}, {bin, libexec})};
    QStringList missing;
    for (const auto module : {"Quick", "QuickControls2", "QuickTest", "Test", "QmlTools"}) {
        const auto name = QString("Qt6") + module;
        if (!QFileInfo::exists(lib + "/cmake/" + name + "/" + name + "Config.cmake"))
            missing << name;
    }
    if (missing.empty()) {
        items.append(diagnostic("kit", "Qt Quick, Controls, Test and QML tools at " + kit.path(), "info"));
    } else {
        auto item = diagnostic("kit", "Missing " + missing.join(", ") + " in " + kit.path());
        item["hint"] = "Install the Qt 6.8+ desktop development components and set Qt6_ROOT to the kit.";
        items.append(item);
    }
    for (const auto &item : items)
        if (item[u"severity"] == "error")
            return report("error", item[u"message"].toString(), items, {}, true);
    return report("passed", "Qt workshop tools are ready.", items, {}, true);
}

int error(const QString &message, const QByteArray &transcript)
{
    return report("error", message, {diagnostic("setup", message)}, transcript);
}

int result(const QString &action, const QString &folder, int status, const QByteArray &transcript)
{
    const auto output = QString::fromUtf8(transcript);
    auto items = parse_diagnostics(QDir(folder), output);
    if (!status)
        return report("passed", "Qt " + action + " passed.", items, transcript);

    if (output.contains("No tests were found") || output.contains("Could not find executable")
        || output.contains("Could not find a package configuration file")
        || output.contains("CMAKE_CXX_COMPILER not set") || output.contains("Could NOT find Qt6")
        || output.contains("No CMAKE_CXX_COMPILER could be found"))
        return error("Qt setup is incomplete. Check the build tools and Qt kit with doctor.", transcript);
    if (items.empty())
        items.append(diagnostic("build", "Qt " + action + " failed. See the output for details."));
    for (const auto &item : items)
        if (item[u"severity"] == "error")
            return report("failed", item[u"message"].toString(), items, transcript);
    return report("failed", items.first()[u"message"].toString(), items, transcript);
}

} // namespace protocol
