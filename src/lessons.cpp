#include "lessons.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace {

QString progress_path(const Lesson &item)
{
    return item.local + "/progress/" + item.name;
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
    auto result = QString::fromUtf8(contents(path)).replace("\r\n", "\n").split('\n');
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

QStringList Lesson::edit_paths(int index) const
{
    QStringList paths;
    for (qsizetype i = 0; i < files.size(); ++i)
        if (index < 0 || index == i)
            paths << QDir::toNativeSeparators(folder() + "/" + files[i]);
    return paths;
}

Sources snapshot(const Lesson &item)
{
    const QDir folder(item.folder());
    Sources files;
    for (const auto &name : folder.entryList(QDir::Files | QDir::NoSymLinks))
        files.emplace(name, contents(folder.filePath(name)));
    return files;
}

QByteArray fingerprint(const Lesson &item)
{
    QByteArray digest;
    for (const auto &[name, data] : snapshot(item))
        digest += QByteArray::number(checksum(data)) + " " + QByteArray::number(data.size())
                  + " " + name.toUtf8() + "\n";
    return digest;
}

bool passed(const Lesson &item)
{
    const auto path = progress_path(item);
    if (!QFileInfo(path).size())
        return false;
    try {
        const auto digest = fingerprint(item);
        auto saved = contents(path).trimmed().split('\n');
        // Older cksum records include the workspace path and may be grouped
        // by extension. Only the file names within this lesson matter.
        for (auto &line : saved) {
            if (const auto slash = line.lastIndexOf('/'); slash >= 0) {
                const auto space = line.lastIndexOf(' ', slash);
                line.remove(space + 1, slash - space);
            }
        }
        return !digest.isEmpty() && std::ranges::is_permutation(saved, digest.trimmed().split('\n'));
    } catch (const std::runtime_error &) {
        // A missing or unreadable file cannot establish a pass.
        return false;
    }
}

void record_progress(const Lesson &item, const QByteArray &digest)
{
    if (!QDir().mkpath(item.local + "/progress"))
        throw std::runtime_error("Cannot create the progress folder.");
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

namespace {

void copy_inputs(const Lesson &item, const QString &folder, const QString &variant, bool overwrite)
{
    if (!QDir().mkpath(folder))
        throw std::runtime_error(("Cannot create " + folder).toStdString());
    for (const auto &name : item.inputs) {
        const auto target = folder + "/" + name;
        if (!overwrite && QFileInfo::exists(target))
            continue;
        const auto wrong = item.source + "/wrong/" + name;
        QString source = item.source + "/" + name;
        if (variant == "wrong" && QFileInfo::exists(wrong))
            source = wrong;
        else if ((variant == "solution" || variant == "wrong") && item.files.contains(name))
            source = item.source + "/solution/" + name;

        const auto data = contents(source);
        if (QFileInfo::exists(target) && contents(target) == data)
            continue;
        QSaveFile file(target);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
            throw std::runtime_error((target + ": " + file.errorString()).toStdString());
    }
}

} // namespace

void stage(const Lesson &item, bool reset)
{
    copy_inputs(item, item.folder(), "work", reset);
    if (reset)
        clear_progress(item);
}

void stage_answer(const Lesson &item, const QString &folder, const QString &variant)
{
    // Reconcile generated answers only. A deleted check must never run from
    // an earlier validation. Starter resets always preserve extra user files.
    QDir destination(folder);
    for (const auto &file : destination.entryList(QDir::Files)) {
        if (!item.inputs.contains(file) && !destination.remove(file))
            throw std::runtime_error(("Cannot remove stale " + destination.filePath(file)).toStdString());
    }
    copy_inputs(item, folder, variant, true);
}

QString diff(const Lesson &item)
{
    QStringList output;
    for (const auto &file : item.files) {
        const auto local = item.folder() + "/" + file;
        const auto reference = item.source + "/solution/" + file;
        const auto before = lines(local), after = lines(reference);
        if (before != after) {
            output << "--- " + local << "+++ " + reference;
            append_hunks(output, changes(before, after));
        }
    }
    return output.isEmpty() ? QString{} : output.join('\n') + '\n';
}
