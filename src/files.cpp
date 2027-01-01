#include "files.hpp"
#include "lessons.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryDir>

#include <algorithm>
#include <stdexcept>

namespace {

[[noreturn]] void fail(const QString &message)
{
    throw std::runtime_error(message.toStdString());
}

bool is_link(const QFileInfo &entry)
{
    return entry.isSymLink() || entry.isJunction();
}

void reject_link(const QFileInfo &entry)
{
    if (is_link(entry))
        fail("Refusing to follow a symbolic link: " + entry.filePath());
}

// Keep generated dependency and build trees out of the on-save scan.
// A workshop can still supply its own inputs in directories with these names.
bool generated(const QString &name, const QString &path, const Lesson &item)
{
    static const QStringList ignored{"node_modules", "build", "dist", "target", "__pycache__", "CMakeFiles"};
    return ignored.contains(name) && std::ranges::none_of(item.inputs, [&](const QString &file) {
        return file.startsWith(path + "/");
    });
}

void collect(QStringList &files, const QDir &folder, const QString &prefix,
             bool lesson_root, const Lesson *workspace)
{
    static const QStringList reserved{"lesson.md", "hint.md", "solution", "wrong", "variants"};
    const auto entries = folder.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System);
    for (const auto &entry : entries) {
        const auto name = entry.fileName();
        if (name.startsWith('.') || (workspace && is_link(entry)))
            continue;
        if (!workspace)
            reject_link(entry);
        if (lesson_root && reserved.contains(name))
            continue;
        const auto path = prefix + name;
        if (!valid_relative_path(path)) {
            if (workspace)
                continue;
            fail("Invalid workshop path: " + entry.filePath());
        }
        if (entry.isDir()) {
            if (workspace && generated(name, path, *workspace))
                continue;
            collect(files, QDir(entry.filePath()), path + "/", false, workspace);
        } else if (entry.isFile()) {
            files << path;
        } else if (!workspace) {
            fail("Expected a regular file: " + entry.filePath());
        }
    }
}

QString input_path(const Lesson &item, const QString &name, const QString &variant)
{
    if (variant != "work" && variant != "starter") {
        if (variant != "solution") {
            const auto overlay = item.source + "/" + variant + "/" + name;
            if (QFileInfo::exists(overlay))
                return overlay;
        }
        if (item.files.contains(name))
            return item.source + "/solution/" + name;
    }
    if (item.shared.contains(name))
        return QDir::cleanPath(item.source + "/../../shared/" + name);
    return item.source + "/" + name;
}

void copy_inputs(const Lesson &item, const QString &folder, const QString &variant, bool overwrite)
{
    for (const auto &name : item.inputs) {
        const auto target = folder + "/" + name;
        require_safe_path(target);
        const QFileInfo current(target);
        if (current.exists() && !current.isFile())
            fail("Expected a regular file: " + target);
        if (current.exists() && !overwrite)
            continue;
        const auto data = contents(input_path(item, name, variant));
        if (!current.exists() || contents(target) != data)
            save_file(target, data);
    }
}

// A stale check or helper can influence a later validation. Prune only the
// isolated answer directory, including obsolete files in its subdirectories.
void prune_answers(const QDir &dir, const QString &prefix, const QStringList &inputs)
{
    const auto entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System | QDir::Hidden);
    for (const auto &entry : entries) {
        reject_link(entry);
        const auto name = prefix + entry.fileName();
        if (entry.isDir()) {
            const QDir child(entry.filePath());
            prune_answers(child, name + "/", inputs);
            if (child.isEmpty() && !dir.rmdir(entry.fileName()))
                fail("Cannot remove stale directory " + entry.filePath());
        } else if (!inputs.contains(name) && !QFile::remove(entry.filePath())) {
            fail("Cannot remove stale file " + entry.filePath());
        }
    }
}

} // namespace

bool valid_relative_path(const QString &path)
{
    // Use portable slash-separated names in manifests, snapshots and CMake.
    static const QRegularExpression invalid{R"([\\:;\x00-\x1f])"};
    if (path.contains(invalid))
        return false;
    for (const auto &part : path.split('/'))
        if (part.isEmpty() || part.startsWith('.') || part.endsWith('.') || part.endsWith(' '))
            return false;
    return true;
}

void require_safe_path(const QString &path)
{
    if (!valid_relative_path(path))
        fail("Invalid workspace path: " + path);
    for (auto slash = path.indexOf('/'); slash >= 0; slash = path.indexOf('/', slash + 1))
        reject_link(QFileInfo(path.left(slash)));
    reject_link(QFileInfo(path));
}

QStringList source_files(const QString &folder, bool lesson_root)
{
    const QFileInfo root(folder);
    reject_link(root);
    if (root.exists() && !root.isDir())
        fail("Expected a directory: " + folder);
    QStringList files;
    collect(files, QDir(folder), {}, lesson_root, nullptr);
    files.sort();
    return files;
}

Sources snapshot(const Lesson &item)
{
    require_safe_path(item.folder());
    const QDir folder(item.folder());
    QStringList names;
    collect(names, folder, {}, false, &item);
    Sources files;
    for (const auto &name : names)
        files.emplace(name, contents(folder.filePath(name)));
    return files;
}

void save_file(const QString &path, const QByteArray &data)
{
    require_safe_path(path);
    if (!QDir().mkpath(QFileInfo(path).path()))
        fail("Cannot create the parent directory for " + path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        fail(path + ": " + file.errorString());
}

void stage(const Lesson &item, bool reset)
{
    copy_inputs(item, item.folder(), "work", reset);
    if (reset)
        clear_progress(item);
}

QStringList changed_support(const Lesson &item)
{
    QStringList changed;
    for (const auto &file : item.inputs) {
        if (item.files.contains(file))
            continue;
        const auto path = item.folder() + "/" + file;
        require_safe_path(path);
        if (!QFileInfo::exists(path) || contents(path) != contents(input_path(item, file, "work")))
            changed << file;
    }
    return changed;
}

QString refresh_support(const Lesson &item)
{
    stage(item);
    const auto changed = changed_support(item);
    if (changed.isEmpty())
        return {};

    // Local support files may contain experiments. Save all of them before
    // replacing any, keeping the backup outside the watched directory.
    const auto root = item.local + "/backups";
    require_safe_path(root);
    if (!QDir().mkpath(root))
        fail("Cannot create " + root);
    QTemporaryDir backup(root + "/" + item.name + "-XXXXXX");
    if (!backup.isValid())
        fail(backup.errorString());
    backup.setAutoRemove(false);
    const auto folder = QDir::current().relativeFilePath(backup.path());
    for (const auto &file : changed)
        save_file(folder + "/" + file, contents(item.folder() + "/" + file));
    for (const auto &file : changed)
        save_file(item.folder() + "/" + file, contents(input_path(item, file, "work")));
    clear_progress(item);
    return folder;
}

void stage_answer(const Lesson &item, const QString &folder, const QString &variant)
{
    if (!folder.startsWith("build/") || !folder.endsWith("/answers/" + item.name))
        fail("Invalid answer directory: " + folder);
    require_safe_path(folder);
    if (variant != "solution" && variant != "starter" && variant != "wrong"
        && !(variant.startsWith("variants/") && valid_relative_path(variant)))
        fail("Invalid lesson variant: " + variant);
    prune_answers(QDir(folder), {}, item.inputs);
    copy_inputs(item, folder, variant, true);
}
