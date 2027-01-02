#include "commands.hpp"
#include "lessons.hpp"
#include "files.hpp"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <stdexcept>

namespace {

void require(bool condition, const QString &message)
{
    if (!condition)
        throw std::runtime_error(message.toStdString());
}

QStringList strings(const QJsonObject &object, const QString &key)
{
    return object.value(key).toVariant().toStringList();
}

QString markdown(const QString &path)
{
    auto text = QString::fromUtf8(contents(path)).replace("\r\n", "\n");
    require(!text.section('\n', 1).trimmed().isEmpty(), "Missing content in " + path);
    return text.replace("./orrery", launcher);
}

void read_variants(Lesson &item, const QJsonObject &entry)
{
    if (entry.contains("wrong_failure"))
        item.variants.push_back({"wrong", entry["wrong_failure"].toString()});
    else
        require(source_files(item.source + "/wrong").empty(), item.name + " needs wrong_failure.");

    auto files = source_files(item.source + "/variants");
    for (const auto &value : entry["variants"].toArray()) {
        const auto variant = value.toObject();
        const auto name = variant["name"].toString();
        const auto path = "variants/" + name;
        require(std::ranges::find(item.variants, path, &Variant::path) == item.variants.end(),
                item.name + " has a duplicate variant " + name);
        item.variants.push_back({path, variant["failure"].toString()});
    }

    for (const auto &variant : item.variants) {
        const auto path = item.source + "/" + variant.path;
        const auto overrides = source_files(path);
        bool different = false;
        for (const auto &file : overrides) {
            require(item.files.contains(file), "Unexpected file in " + path + "/" + file);
            if (contents(path + "/" + file) != contents(item.source + "/solution/" + file))
                different = true;
            if (variant.path.startsWith("variants/"))
                files.removeOne(variant.path.section('/', 1) + "/" + file);
        }
        require(different, path + " must override at least one solution file.");
    }
    require(files.empty(), item.name + " has undeclared variant files: " + files.join(", "));
}

void read_inputs(Lesson &item, const QJsonObject &entry, const QStringList &resources)
{
    item.inputs = source_files(item.source, true);
    item.files = strings(entry, "files");
    item.shared = strings(entry, "shared");
    auto solution = source_files(item.source + "/solution");
    for (const auto &file : item.files)
        require(item.inputs.contains(file) && solution.removeOne(file),
                item.name + " needs a starter and solution for " + file);
    require(solution.isEmpty(), item.name + " has undeclared solution files: " + solution.join(", "));
    for (const auto &file : item.shared) {
        require(resources.contains(file), item.name + " needs shared/" + file);
        item.inputs << file;
    }
    require(!item.inputs.empty(), item.name + " needs runnable inputs.");
    QSet<QString> paths;
    for (const auto &file : item.inputs) {
        const auto key = file.toCaseFolded();
        require(!paths.contains(key), item.name + " has conflicting inputs at " + file);
        paths.insert(key);
    }
    for (const auto &file : item.inputs)
        for (auto i = file.indexOf('/'); i >= 0; i = file.indexOf('/', i + 1))
            require(!paths.contains(file.left(i).toCaseFolded()),
                    item.name + " uses a file as a folder in " + file);
    read_variants(item, entry);
}

Lesson read_lesson(const Course &course, const QJsonObject &entry, const QStringList &resources)
{
    Lesson item;
    item.number = QString::number(course.lessons.size() + 1).rightJustified(2, '0');
    item.id = entry["id"].toString();
    item.name = entry["name"].toString();
    item.source = course.root() + "/exercises/" + item.name;
    item.local = "local/" + course.root();
    item.chapter = entry["chapter"].toString();
    item.short_title = entry["short_title"].toString();
    item.activity = entry["activity"].toString();
    item.objective = entry["objective"].toString();
    item.failure = entry["failure"].toString();
    item.confirm = entry["completion"] == "confirm";
    item.console = entry["console"].toBool();
    item.lint = entry["lint"].toBool(true);

    read_inputs(item, entry, resources);
    item.reading = markdown(item.source + "/lesson.md");
    item.hints = markdown(item.source + "/hint.md");
    static const QRegularExpression heading{R"(^# (?:[0-9]+ · )?(.+))"};
    const auto title = heading.match(item.reading);
    item.title = title.captured(1).trimmed();
    require(!item.title.isEmpty(), item.source + "/lesson.md must start with # Title");
    item.reading.replace(0, title.capturedLength(), "# " + item.number + " · " + item.title);
    static const QRegularExpression hint_heading{R"(^#{1,2} [0-9]+ · )"};
    if (const auto match = hint_heading.match(item.hints); match.hasMatch())
        item.hints.replace(0, match.capturedLength(), "## " + item.number + " · ");
    item.task = lesson_task(item.source + "/lesson.md", item.reading);
    item.passed = passed(item);
    return item;
}

} // namespace

QStringList Course::runner_names() const
{
    QStringList names;
    for (const auto &runner : runners)
        names << runner.name;
    return names;
}

void Course::use_runner(const QString &selected)
{
    runner_name = selected;
    const auto prefix = QString(::launcher) + " " + name;
    const auto replacement = launcher();
    if (prefix == replacement)
        return;

    // Preserve explicit runner comparisons in the lesson.
    const QRegularExpression command(QRegularExpression::escape(prefix) + R"((?= [a-z0-9]))");
    for (auto &item : lessons)
        for (auto *text : {&item.reading, &item.hints, &item.task})
            text->replace(command, replacement);
}

QStringList Course::arguments() const
{
    QStringList args{name};
    if (!runner_name.isEmpty())
        args << "--runner" << runner_name;
    return args;
}

QString Course::launcher() const
{
    // The TUI always pins its child processes. Keep single-runner examples
    // short unless the shell would otherwise select an incompatible runner.
    if (runners.size() == 1 && qEnvironmentVariableIsEmpty("ORRERY_RUNNER"))
        return QString(::launcher) + " " + name;
    return (QStringList{::launcher} + arguments()).join(' ');
}

bool valid_slug(const QString &value)
{
    static const QRegularExpression pattern{R"(^[a-z0-9]+(-[a-z0-9]+)*\z)"};
    return pattern.match(value).hasMatch();
}

QStringList workshops(const QString &directory)
{
    QStringList names;
    const QDir packages(directory);
    for (const auto &name : packages.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
        if (valid_slug(name) && packages.exists(name + "/workshop.json"))
            names << name;
    return names;
}

QJsonObject parse_manifest(const QByteArray &data, const QString &path)
{
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(data, &error);
    require(!document.isNull(), path + ": " + error.errorString());
    require(document.isObject(), path + " must contain a JSON object.");
    const auto config = document.object();
    validate_manifest(config, path);
    return config;
}

Course load_course(const QString &name)
{
    require(workshops().contains(name), "Unknown workshop '" + name + "'. Try " + launcher + " workshops.");
    require(workshop_argument(name), "Reserved workshop name: " + name);
    Course result;
    result.name = name;
    const auto path = result.root() + "/workshop.json";
    const auto config = parse_manifest(contents(path), path);
    result.runner_protocol = config["runner_protocol"].toInt();
    result.title = config["title"].toString();
    result.audience = config["audience"].toString();
    result.prerequisites = strings(config, "prerequisites");
    result.objectives = strings(config, "objectives");
    result.requirements = strings(config, "requires");
    for (const auto &entry : config["runners"].toArray()) {
        const auto data = entry.toObject();
        const auto runner = data["name"].toString();
        require(!result.runner_names().contains(runner), path + " has duplicate runner " + runner);
        result.runners.push_back({runner, strings(data, "command"), data["minimum_version"].toString()});
    }

    const QDir docs(result.root() + "/docs");
    for (const auto &file : docs.entryList({"*.md"}, QDir::Files | QDir::NoSymLinks, QDir::Name)) {
        const auto id = file.chopped(3);
        if (!valid_slug(id))
            continue;
        const auto reading = markdown(docs.filePath(file));
        const auto title = reading.section('\n', 0, 0).mid(2).trimmed();
        require(reading.startsWith("# ") && !title.isEmpty(), docs.filePath(file) + " needs a # Title.");
        result.docs.push_back({id, title, reading});
    }

    QSet<QString> names;
    QByteArray reserved = "qjkglnersvxhodt";
    if (!result.docs.empty())
        reserved += 'i';
    for (const auto &entry : config.value("demos").toArray()) {
        const auto data = entry.toObject();
        Demo demo{data["name"].toString(), data["title"].toString(), data["key"].toString().toUtf8()};
        require(valid_slug(demo.name) && !names.contains(demo.name)
                    && QDir(result.root() + "/demos/" + demo.name).exists(),
                "Missing or duplicate demo " + demo.name);
        require(demo.key.size() == 1 && demo.key[0] >= 'a' && demo.key[0] <= 'z'
                    && !reserved.contains(demo.key), "Invalid or reserved demo key for " + demo.name);
        names.insert(demo.name);
        reserved += demo.key;
        result.demos.push_back(demo);
    }
    const auto resources = source_files(result.root() + "/shared");
    QSet<QString> ids, folders, concepts;
    for (const auto &entry : config["lessons"].toArray()) {
        const auto data = entry.toObject();
        const auto id = data["id"].toString();
        const auto folder = data["name"].toString();
        require(!ids.contains(id), path + " has duplicate lesson id " + id);
        require(!folders.contains(folder), path + " has duplicate lesson folder " + folder);
        ids.insert(id);
        folders.insert(folder);
        for (const auto &topic : strings(data, "reinforces"))
            require(concepts.contains(topic), id + " reinforces " + topic + " before it is introduced.");
        for (const auto &topic : strings(data, "introduces")) {
            require(!concepts.contains(topic), id + " reintroduces " + topic + ". Use reinforces.");
            concepts.insert(topic);
        }
        result.lessons.push_back(read_lesson(result, data, resources));
    }
    return result;
}
