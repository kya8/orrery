#include "lessons.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace {

QString text(const QString &path)
{
    return QString::fromUtf8(contents(path)).replace("\r\n", "\n");
}

QString progress_path(const Lesson &item)
{
    return "local/progress/" + item.name;
}

// Match the POSIX cksum records saved by earlier workshop versions.
std::uint32_t checksum(QByteArrayView data)
{
    std::uint32_t crc = 0;
    const auto update = [&](unsigned char byte) {
        crc ^= std::uint32_t{byte} << 24;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc << 1) ^ (crc & 0x80000000u ? 0x04c11db7u : 0u);
    };
    for (unsigned char byte : data)
        update(byte);
    for (auto length = data.size(); length; length >>= 8)
        update(static_cast<unsigned char>(length));
    return ~crc;
}

QStringList lines(const QString &path)
{
    auto result = text(path).split('\n');
    if (result.last().isEmpty())
        result.removeLast();
    else
        result.last() += "\n\\ No newline at end of file";
    return result;
}

// The exercise answers are small. A longest common subsequence table gives
// a minimal line edit script without requiring a platform's diff utility.
QStringList changes(const QStringList &before, const QStringList &after)
{
    const auto n = before.size(), m = after.size();
    std::vector<int> lengths((n + 1) * (m + 1));
    const auto common = [&](qsizetype i, qsizetype j) -> int & {
        return lengths[i * (m + 1) + j];
    };
    for (auto i = n; i-- > 0;)
        for (auto j = m; j-- > 0;)
            common(i, j) = before[i] == after[j] ? 1 + common(i + 1, j + 1)
                                                  : std::max(common(i + 1, j), common(i, j + 1));

    QStringList result;
    for (qsizetype i = 0, j = 0; i < n || j < m;) {
        if (i < n && j < m && before[i] == after[j]) {
            result << " " + before[i++];
            ++j;
        } else if (j == m || (i < n && common(i + 1, j) >= common(i, j + 1))) {
            result << "-" + before[i++];
        } else {
            result << "+" + after[j++];
        }
    }
    return result;
}

void append_hunks(QStringList &output, const QStringList &edits)
{
    // Merge changes whose three lines of context on each side overlap.
    constexpr qsizetype context = 3;
    qsizetype left = 0, right = 0;
    for (qsizetype i = 0; i < edits.size();) {
        auto change = i;
        while (change < edits.size() && edits[change].startsWith(' '))
            ++change;
        if (change == edits.size())
            break;
        const auto first = std::max(i, change - context);
        left += first - i;
        right += first - i;
        auto end = change + 1;
        for (auto j = end; j < edits.size() && j < end + 2 * context; ++j)
            if (!edits[j].startsWith(' '))
                end = j + 1;
        end = std::min(end + context, edits.size());
        const auto block = edits.mid(first, end - first);
        const auto a = left, b = right;
        for (const auto &line : block) {
            left += !line.startsWith('+');
            right += !line.startsWith('-');
        }
        output << QString("@@ -%1,%2 +%3,%4 @@")
                      .arg(a + (a != left)).arg(left - a).arg(b + (b != right)).arg(right - b);
        output << block;
        i = end;
    }
}

} // namespace

QByteArray contents(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error((path + ": " + file.errorString()).toStdString());
    const auto data = file.readAll();
    if (file.error() != QFileDevice::NoError)
        throw std::runtime_error((path + ": " + file.errorString()).toStdString());
    return data;
}

std::vector<Lesson> course()
{
    std::vector<Lesson> lessons;
    const QRegularExpression task_heading{"\n## (Your edit|Edit )"};
    for (const auto &name : QDir("exercises").entryList({"[0-9][0-9]-*"}, QDir::Dirs, QDir::Name)) {
        const auto root = "exercises/" + name + "/";
        auto &item = lessons.emplace_back();
        item.name = name;
        item.reading = text(root + "lesson.md").replace("./learn", launcher);
        item.hints = text(root + "hint.md").replace("./learn", launcher);
        item.title = item.reading.section('\n', 0, 0).section(" · ", 1);
        item.task = item.reading.mid(std::max<qsizetype>(0, item.reading.indexOf(task_heading)));
        item.files = QDir(root + "solution").entryList(QDir::Files, QDir::Name);
        item.passed = passed(item);
    }
    if (lessons.empty())
        throw std::runtime_error("Run the workshop from its project directory.");
    return lessons;
}

Sources snapshot(const Lesson &item)
{
    const QDir folder(item.folder());
    Sources files;
    for (const auto &name : folder.entryList({"*.qml", "*.cpp", "*.hpp", "*.txt"}, QDir::Files))
        files.emplace(name, contents(folder.filePath(name)));
    return files;
}

QByteArray fingerprint(const Lesson &item)
{
    QByteArray digest;
    for (const auto &[name, data] : snapshot(item))
        digest += QByteArray::number(checksum(data)) + " " + QByteArray::number(data.size())
                  + " " + item.folder().toUtf8() + "/" + name.toUtf8() + "\n";
    return digest;
}

bool passed(const Lesson &item)
{
    const auto path = progress_path(item);
    if (!QFileInfo(path).size())
        return false;
    // The shell grouped files by extension, while snapshot sorts by name.
    try {
        const auto digest = fingerprint(item);
        return !digest.isEmpty() && std::ranges::is_permutation(
            contents(path).trimmed().split('\n'), digest.trimmed().split('\n'));
    } catch (const std::runtime_error &) {
        // A missing or unreadable file cannot establish a pass.
        return false;
    }
}

void record_progress(const Lesson &item, const QByteArray &digest)
{
    if (!QDir().mkpath("local/progress"))
        throw std::runtime_error("Cannot create local/progress.");
    QSaveFile file(progress_path(item));
    if (!file.open(QIODevice::WriteOnly) || file.write(digest) != digest.size() || !file.commit())
        throw std::runtime_error((file.fileName() + ": " + file.errorString()).toStdString());
}

void clear_progress(const Lesson &item)
{
    QFile file(progress_path(item));
    if (file.exists() && !file.remove())
        throw std::runtime_error((file.fileName() + ": " + file.errorString()).toStdString());
}

void stage(const Lesson &item, bool reset)
{
    QProcess cmake;
    cmake.setProcessChannelMode(QProcess::MergedChannels);
    cmake.start("cmake", {"-DLESSON=" + item.name, reset ? "-DRESET_LESSON=ON" : "-DRESET_LESSON=OFF",
                          "-P", "cmake/Lessons.cmake"});
    if (!cmake.waitForFinished())
        throw std::runtime_error(cmake.errorString().toStdString());
    if (cmake.exitStatus() != QProcess::NormalExit || cmake.exitCode() != 0)
        throw std::runtime_error(cmake.readAll().toStdString());
    if (reset)
        clear_progress(item);
}

QString diff(const Lesson &item)
{
    QStringList output;
    for (const auto &file : item.files) {
        const auto local = item.folder() + "/" + file;
        const auto reference = "exercises/" + item.name + "/solution/" + file;
        const auto before = lines(local), after = lines(reference);
        if (before != after) {
            output << "--- " + local << "+++ " + reference;
            append_hunks(output, changes(before, after));
        }
    }
    return output.isEmpty() ? QString{} : output.join('\n') + '\n';
}
