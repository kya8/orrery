#include "lessons.hpp"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <stdexcept>

namespace {

void require(bool condition, const QString &message)
{
    if (!condition)
        throw std::runtime_error(message.toStdString());
}

bool slug(const QString &value)
{
    static const QRegularExpression pattern{"^[a-z0-9]+(-[a-z0-9]+)*$"};
    return pattern.match(value).hasMatch();
}

QString field(const QJsonObject &object, const QString &key, const QString &context)
{
    const auto value = object.value(key).toString().trimmed();
    require(!value.isEmpty(), context + " needs a nonempty '" + key + "'.");
    return value;
}

QStringList strings(const QJsonObject &object, const QString &key, const QString &context)
{
    QStringList list;
    for (const auto &item : object.value(key).toArray()) {
        require(!item.toString().trimmed().isEmpty(), context + " has an invalid '" + key + "' entry.");
        list << item.toString();
    }
    require(!list.empty(), context + " needs a nonempty '" + key + "' array.");
    return list;
}

QString markdown(const QString &path)
{
    auto text = QString::fromUtf8(contents(path)).replace("\r\n", "\n");
    require(!text.section('\n', 1).trimmed().isEmpty(), "Missing content in " + path);
    return text.replace("./orrery", launcher);
}

Lesson read_lesson(const Course &course, const QJsonObject &entry)
{
    Lesson item;
    const auto id = QString::number(course.lessons.size() + 1).rightJustified(2, '0');
    item.name = field(entry, "name", "Lesson " + id);
    require(id.size() == 2 && item.name.startsWith(id + "-") && slug(item.name),
            "Expected a lesson named " + id + "-<slug>, got " + item.name);
    item.source = course.root() + "/exercises/" + item.name;
    item.local = "local/" + course.root();
    if (entry.contains("chapter"))
        item.chapter = field(entry, "chapter", item.name);
    if (entry.contains("short_title"))
        item.short_title = field(entry, "short_title", item.name);
    item.failure = field(entry, "failure", item.name);
    if (entry.contains("wrong_failure"))
        item.wrong_failure = field(entry, "wrong_failure", item.name);
    for (const auto key : {"console", "lint"})
        require(!entry.contains(key) || entry.value(key).isBool(), item.name + " needs a boolean " + key);
    item.console = entry.value("console").toBool();
    item.lint = entry.value("lint").toBool(true);

    item.reading = markdown(item.source + "/lesson.md");
    item.hints = markdown(item.source + "/hint.md");
    const auto prefix = "# " + id + " · ";
    item.title = item.reading.section('\n', 0, 0).mid(prefix.size()).trimmed();
    require(item.reading.startsWith(prefix) && !item.title.isEmpty(),
            item.source + "/lesson.md must start with " + prefix + "<title>");
    static const QRegularExpression task_heading{"\n## (Your edit|Edit )"};
    const auto start = item.reading.indexOf(task_heading);
    require(start >= 0 && !item.reading.mid(start + 1).section('\n', 1).trimmed().isEmpty(),
            "Missing task in " + item.source + "/lesson.md (use ## Your edit)");
    item.task = item.reading.mid(start + 1);

    item.inputs = QDir(item.source).entryList(QDir::Files | QDir::NoSymLinks);
    item.inputs.removeAll("lesson.md");
    item.inputs.removeAll("hint.md");
    item.files = strings(entry, "files", item.name);
    auto solution = QDir(item.source + "/solution").entryList(QDir::Files | QDir::NoSymLinks);
    for (const auto &file : item.files)
        require(item.inputs.contains(file) && solution.removeOne(file),
                item.name + " needs a starter and solution for " + file);
    require(solution.isEmpty(), item.name + " has undeclared solution files: " + solution.join(", "));
    const auto wrong = QDir(item.source + "/wrong").entryList(QDir::Files | QDir::NoSymLinks);
    require(wrong.isEmpty() == item.wrong_failure.isEmpty(),
            item.name + " must supply wrong/ and wrong_failure together.");
    for (const auto &file : wrong)
        require(item.files.contains(file), "Unexpected file in " + item.source + "/wrong/" + file);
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

QStringList workshops()
{
    QStringList names;
    const QDir packages("workshops");
    for (const auto &name : packages.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
        if (slug(name) && packages.exists(name + "/workshop.json"))
            names << name;
    return names;
}

Course load_course(const QString &name)
{
    require(workshops().contains(name), "Unknown workshop '" + name + "'. Try " + launcher + " workshops.");
    Course result;
    result.name = name;
    const auto path = result.root() + "/workshop.json";
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(contents(path), &error);
    require(!document.isNull(), path + ": " + error.errorString());
    require(document.isObject(), path + " must contain a JSON object.");
    const auto config = document.object();
    result.title = field(config, "title", path);
    for (const auto &entry : config.value("runners").toArray()) {
        const auto data = entry.toObject();
        RunnerSpec spec;
        spec.name = field(data, "name", path);
        require(slug(spec.name) && !result.runner_names().contains(spec.name),
                "Invalid or duplicate runner '" + spec.name + "' in " + path);
        spec.command = strings(data, "command", path);
        if (data.contains("minimum_version")) {
            spec.minimum_version = field(data, "minimum_version", path);
            static const QRegularExpression version{R"(^[0-9]+(\.[0-9]+)*$)"};
            require(version.match(spec.minimum_version).hasMatch(),
                    "Invalid minimum_version for " + spec.name + " in " + path);
        }
        result.runners.push_back(spec);
    }
    require(!result.runners.empty(), path + " needs a nonempty runners array.");
    if (config.contains("requires"))
        result.requirements = strings(config, "requires", path);

    const QDir docs(result.root() + "/docs");
    for (const auto &file : docs.entryList({"*.md"}, QDir::Files | QDir::NoSymLinks, QDir::Name)) {
        const auto id = file.chopped(3);
        if (!slug(id))
            continue;
        const auto reading = markdown(docs.filePath(file));
        const auto title = reading.section('\n', 0, 0).mid(2).trimmed();
        require(reading.startsWith("# ") && !title.isEmpty(), docs.filePath(file) + " needs a # Title.");
        result.docs.push_back({id, title, reading});
    }

    require(!config.contains("demos") || config.value("demos").isArray(), path + " needs a demos array.");
    QSet<QString> names;
    QByteArray reserved = "qjkglnersvxhodt";
    if (!result.docs.empty())
        reserved += 'i';
    for (const auto &entry : config.value("demos").toArray()) {
        const auto data = entry.toObject();
        Demo demo{field(data, "name", path), field(data, "title", path), field(data, "key", path).toUtf8()};
        require(slug(demo.name) && !names.contains(demo.name)
                    && QDir(result.root() + "/demos/" + demo.name).exists(),
                "Missing or duplicate demo " + demo.name);
        require(demo.key.size() == 1 && demo.key[0] >= 'a' && demo.key[0] <= 'z'
                    && !reserved.contains(demo.key), "Invalid or reserved demo key for " + demo.name);
        names.insert(demo.name);
        reserved += demo.key;
        result.demos.push_back(demo);
    }
    for (const auto &entry : config.value("lessons").toArray())
        result.lessons.push_back(read_lesson(result, entry.toObject()));
    require(!result.lessons.empty(), path + " needs a nonempty lessons array.");
    return result;
}
