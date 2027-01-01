#include "lessons.hpp"
#include "files.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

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
    try {
        require_safe_path(path);
        if (!QFileInfo(path).size() || !changed_support(item).empty())
            return false;
        const auto digest = fingerprint(item);
        const auto record = contents(path);
        if (record == digest)
            return true;

        // Earlier versions included the full workspace prefix and grouped
        // files by extension. Keep directories inside the lesson significant.
        auto saved = record.trimmed().split('\n');
        const auto current = item.folder().toUtf8() + "/";
        const auto old = "local/exercises/" + item.name.toUtf8() + "/";
        for (auto &line : saved) {
            const auto start = line.indexOf(' ', line.indexOf(' ') + 1) + 1;
            const auto name = QByteArrayView(line).sliced(start);
            if (name.startsWith(current))
                line.remove(start, current.size());
            else if (name.startsWith(old))
                line.remove(start, old.size());
        }
        return !digest.isEmpty() && std::ranges::is_permutation(saved, digest.trimmed().split('\n'));
    } catch (const std::runtime_error &) {
        // A missing or unreadable file cannot establish a pass.
        return false;
    }
}

void record_progress(const Lesson &item, const QByteArray &digest)
{
    save_file(progress_path(item), digest);
}

void clear_progress(const Lesson &item)
{
    const auto path = progress_path(item);
    require_safe_path(path);
    QFile file(path);
    if (file.exists() && !file.remove())
        throw std::runtime_error((file.fileName() + ": " + file.errorString()).toStdString());
}

QString diff(const Lesson &item)
{
    QStringList output;
    for (const auto &file : item.files) {
        const auto local = item.folder() + "/" + file;
        require_safe_path(local);
        const auto reference = item.source + "/solution/" + file;
        const auto before = lines(local), after = lines(reference);
        if (before != after) {
            output << "--- " + local << "+++ " + reference;
            append_hunks(output, changes(before, after));
        }
    }
    return output.isEmpty() ? QString{} : output.join('\n') + '\n';
}
