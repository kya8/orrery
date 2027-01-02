#include "scaffold.hpp"
#include "commands.hpp"
#include "files.hpp"
#include "lessons.hpp"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {

const QStringList options{"template", "title", "completion", "dry-run"};

void require(bool condition, const QString &message)
{
    if (!condition)
        throw std::runtime_error(message.toStdString());
}

void require_unused(const QString &path)
{
    require_safe_path(path);
    require(!QFileInfo::exists(path), "Already exists: " + path);
}

void check_name(const QString &name, bool workshop)
{
    static const QRegularExpression device{"^(con|prn|aux|nul|com[1-9]|lpt[1-9])$"};
    static const QRegularExpression digits{"^[0-9]+$"};
    if (!valid_slug(name) || digits.match(name).hasMatch()
        || (workshop ? device.match(name).hasMatch() || !workshop_argument(name) : name == "all"))
        usage_error("Invalid or reserved " + QString(workshop ? "workshop name" : "lesson id")
                    + " '" + name + "'. Use lowercase words separated by hyphens.");
}

QString title_for(const QCommandLineParser &parser, QString slug)
{
    if (!parser.isSet("title")) {
        slug[0] = slug[0].toUpper();
        return slug.replace('-', ' ');
    }
    const auto title = parser.value("title");
    static const QRegularExpression control{R"([\p{Cc}\p{Zl}\p{Zp}])"};
    if (title.trimmed().isEmpty() || title.contains(control))
        usage_error("Use a nonempty, single-line title.");
    return title.trimmed();
}

struct Template {
    QString name;
    QJsonObject manifest;

    QString root() const { return "templates/" + name; }
    QJsonArray lessons() const { return manifest["lessons"].toArray(); }

    bool supports(const QJsonObject &course) const
    {
        const auto runners = manifest["runners"].toArray();
        for (const auto &runner : course["runners"].toArray()) {
            if (std::ranges::none_of(runners, [&](const QJsonValue &candidate) {
                    return candidate["name"] == runner[u"name"] && candidate["command"] == runner[u"command"];
                }))
                return false;
        }
        return manifest["runner_protocol"] == course["runner_protocol"];
    }
};

Template read_template(const QString &name)
{
    const auto path = "templates/" + name + "/workshop.json";
    require_safe_path(path);
    return {name, parse_manifest(contents(path), path)};
}

Template choose_template(const QString &requested, const QJsonObject &course)
{
    const auto names = workshops("templates");
    if (!requested.isEmpty()) {
        if (!names.contains(requested))
            usage_error("Unknown template '" + requested + "'. Try 'orrery templates'.");
        auto selected = read_template(requested);
        if (!course.empty() && !selected.supports(course))
            usage_error("The " + requested + " template does not support this workshop's runners.");
        return selected;
    }
    if (course.empty())
        usage_error("Choose a workshop template with --template NAME. Try 'orrery templates'.");

    std::vector<Template> matches;
    for (const auto &name : names) {
        auto candidate = read_template(name);
        if (candidate.supports(course))
            matches.push_back(std::move(candidate));
    }
    if (matches.empty())
        usage_error("No template supports this workshop's runners. Check templates/ and workshop.json.");
    if (matches.size() > 1)
        usage_error("Multiple templates support these runners. Choose one with --template NAME.");
    return std::move(matches.front());
}

// Keep the original files until the complete package has passed static review.
struct Plan {
    Sources create;
    Sources original;
    Sources update;

    void apply(const QString &workshop) const
    {
        QStringList files, folders, changed;
        try {
            for (const auto &[path, data] : create) {
                for (auto slash = path.indexOf('/'); slash >= 0; slash = path.indexOf('/', slash + 1)) {
                    const auto dir = path.left(slash);
                    if (!QFileInfo::exists(dir)) {
                        require(QDir().mkdir(dir), "Cannot create " + dir);
                        folders.prepend(dir);
                    }
                }
                QFile file(path);
                require(file.open(QIODevice::WriteOnly | QIODevice::NewOnly), "Cannot create " + path);
                files << path;
                require(file.write(data) == data.size() && file.flush(), "Cannot write " + path);
            }
            for (const auto &[path, data] : update) {
                require(contents(path) == original.at(path), path + " changed during scaffolding.");
                save_file(path, data);
                changed << path;
            }
            review_course(load_course(workshop));
        } catch (const std::exception &error) {
            // Leave concurrent edits intact, even if another file failed review.
            QStringList retained;
            for (const auto &path : changed + files) {
                try {
                    require_safe_path(path);
                    if (original.contains(path)) {
                        if (contents(path) == update.at(path))
                            save_file(path, original.at(path));
                        else
                            retained << path;
                    } else if (contents(path) != create.at(path) || !QFile::remove(path)) {
                        retained << path;
                    }
                } catch (const std::exception &) {
                    retained << path;
                }
            }
            for (const auto &dir : folders)
                QDir().rmdir(dir);
            if (!retained.empty())
                throw std::runtime_error((QString::fromUtf8(error.what()) + " Check remaining files: "
                                          + retained.join(", ")).toStdString());
            throw;
        }
    }
};

void prepare_prompts(Sources &files, const QString &dir, const QString &workshop, const QString &id,
                     const QString &title = {})
{
    for (const auto &suffix : {"/lesson.md", "/hint.md"}) {
        const auto path = dir + suffix;
        require(files.contains(path), "Missing template file for " + path);
        auto &text = files.at(path);
        text.replace("{{workshop}}", workshop.toUtf8()).replace("{{id}}", id.toUtf8());
    }
    const auto path = dir + "/lesson.md";
    auto &text = files.at(path);
    require(text.startsWith("# ") && text.contains('\n'), "Expected a title in " + path);
    if (!title.isEmpty())
        text.replace(0, text.indexOf('\n'), "# " + title.toUtf8() + (text.contains("\r\n") ? "\r" : ""));
    lesson_task(path, QString::fromUtf8(text));
}

// Match the two-space indentation of the tracked packages.
QByteArray formatted_json(const QJsonObject &object)
{
    auto lines = QJsonDocument(object).toJson().split('\n');
    for (auto &line : lines) {
        qsizetype spaces = 0;
        while (spaces < line.size() && line[spaces] == ' ')
            ++spaces;
        line.remove(0, spaces / 2);
    }
    return lines.join('\n');
}

void new_workshop(Plan &plan, const Template &source, const QString &name, const QString &title)
{
    const auto root = "workshops/" + name;
    require_unused(root);
    require_unused("local/" + root);
    for (const auto &file : source_files(source.root()))
        plan.create[root + "/" + file] = contents(source.root() + "/" + file);

    auto manifest = source.manifest;
    manifest["title"] = title;
    plan.create[root + "/workshop.json"] = formatted_json(manifest);
    for (const auto &lesson : source.lessons()) {
        const auto dir = root + "/exercises/" + lesson[u"name"].toString();
        prepare_prompts(plan.create, dir, name, lesson[u"id"].toString());
    }
    require(plan.create.contains(root + "/curriculum.md"), "Missing " + source.root() + "/curriculum.md");
    if (auto readme = plan.create.find(root + "/README.md"); readme != plan.create.end())
        readme->second.replace("{{workshop}}", name.toUtf8()).replace("{{title}}", title.toUtf8());
}

QJsonObject example(const Template &source, const QString &completion)
{
    for (const auto &lesson : source.lessons())
        if (lesson[u"completion"].toString("check") == completion)
            return lesson.toObject();
    usage_error("Template " + source.name + " has no " + completion + " lesson.");
}

QString next_folder(const QJsonArray &lessons, const QString &id)
{
    static const QRegularExpression prefix{"^([0-9]{2,})-"};
    QSet<int> used;
    for (const auto &lesson : lessons)
        used.insert(prefix.match(lesson[u"name"].toString()).captured(1).toInt());
    int number = int(lessons.size()) + 1;
    while (used.contains(number))
        ++number;
    return QString::number(number).rightJustified(2, '0') + "-" + id;
}

void adapt_concepts(QJsonObject &lesson, const QJsonArray &prior)
{
    QSet<QString> seen;
    for (const auto &entry : prior)
        for (const auto &topic : entry[u"introduces"].toArray())
            seen.insert(topic.toString());
    QJsonArray introduces;
    auto reinforces = lesson.value("reinforces").toArray();
    for (const auto &topic : lesson["introduces"].toArray())
        (seen.contains(topic.toString()) ? reinforces : introduces).append(topic);
    if (introduces.empty())
        lesson.remove("introduces");
    else
        lesson["introduces"] = introduces;
    if (!reinforces.empty())
        lesson["reinforces"] = reinforces;
}

// Keep existing key order, whitespace and line endings. Only accept an insertion
// if parsing it yields exactly the intended manifest, including any later keys.
QByteArray append_lesson(const QByteArray &data, QJsonObject manifest, const QJsonObject &lesson)
{
    auto lessons = manifest["lessons"].toArray();
    lessons.append(lesson);
    manifest["lessons"] = lessons;
    const QByteArray newline = data.contains("\r\n") ? "\r\n" : "\n";
    auto entry = formatted_json(lesson).trimmed();
    entry.replace("\n", newline + "    ");
    for (auto i = data.lastIndexOf(']'); i > 0; i = data.lastIndexOf(']', i - 1)) {
        auto end = i;
        while (end > 0 && QByteArrayView(" \n\r\t").contains(data[end - 1]))
            --end;
        if (end == 0 || data[end - 1] != '}')
            continue;
        auto candidate = data;
        candidate.insert(end, "," + newline + "    " + entry);
        if (QJsonDocument::fromJson(candidate).object() == manifest)
            return candidate;
    }
    throw std::runtime_error("Could not append to the lessons array in workshop.json.");
}

QByteArray teaching_notes(const Template &source, const QString &example_id, const QString &id)
{
    const auto path = source.root() + "/curriculum.md";
    require_safe_path(path);
    auto text = QString::fromUtf8(contents(path)).replace("\r\n", "\n");
    for (const auto &section : text.split("\n## ").sliced(1))
        if (section.section('\n', 0, 0).trimmed() == example_id)
            return ("\n## " + id + "\n\n" + section.section('\n', 1).trimmed() + "\n").toUtf8();
    throw std::runtime_error((path + " needs a section for " + example_id).toStdString());
}

void new_lesson(Plan &plan, const Template &source, const QString &name, const QJsonObject &manifest,
                const QString &id, const QString &title, const QString &completion)
{
    const auto root = "workshops/" + name;
    const auto prior = manifest["lessons"].toArray();
    for (const auto &entry : prior)
        if (entry[u"id"] == id)
            usage_error("Lesson '" + id + "' already exists in " + name + ".");

    auto lesson = example(source, completion);
    const auto example_id = lesson["id"].toString();
    const auto folder = next_folder(prior, id);
    const auto src = source.root() + "/exercises/" + lesson["name"].toString();
    const auto dest = root + "/exercises/" + folder;
    require_safe_path(src);
    require_unused(dest);
    require_unused("local/" + dest);
    require_unused("local/" + root + "/progress/" + folder);
    for (const auto &file : source_files(src))
        plan.create[dest + "/" + file] = contents(src + "/" + file);
    prepare_prompts(plan.create, dest, name, id, title);
    for (const auto &shared : lesson.value("shared").toArray()) {
        const auto file = "/shared/" + shared.toString();
        require_safe_path(source.root() + file);
        require_safe_path(root + file);
        const auto data = contents(source.root() + file);
        if (QFileInfo::exists(root + file))
            require(contents(root + file) == data, "Conflicting shared input: " + root + file);
        else
            plan.create[root + file] = data;
    }

    lesson["id"] = id;
    lesson["name"] = folder;
    lesson.remove("short_title");
    adapt_concepts(lesson, prior);
    const auto config = root + "/workshop.json";
    plan.update[config] = append_lesson(plan.original.at(config), manifest, lesson);
    const auto curriculum = root + "/curriculum.md";
    auto notes = teaching_notes(source, example_id, id);
    auto current = plan.original.at(curriculum);
    if (!current.endsWith('\n'))
        notes.prepend('\n');
    if (current.contains("\r\n"))
        notes.replace("\n", "\r\n");
    plan.update[curriculum] = current + notes;
}

} // namespace

void configure_scaffolding(QCommandLineParser &parser)
{
    parser.addOption({"template", "Select a workshop template.", "name"});
    parser.addOption({"title", "Set the workshop or lesson title.", "title"});
    parser.addOption({"completion", "Choose check or confirm.", "mode"});
    parser.addOption({"dry-run", "Preview changes without writing files."});
}

void reject_scaffold_options(const QCommandLineParser &parser)
{
    for (const auto &key : options)
        if (parser.isSet(key))
            usage_error("Use --" + key + " with new workshop or new lesson.");
}

Result list_templates()
{
    QStringList lines;
    QJsonArray templates;
    for (const auto &name : workshops("templates")) {
        const auto source = read_template(name);
        const auto title = source.manifest["title"].toString();
        QStringList runners, modes;
        for (const auto &runner : source.manifest["runners"].toArray())
            runners << runner[u"name"].toString();
        for (const auto &lesson : source.lessons())
            modes << lesson[u"completion"].toString("check");
        modes.removeDuplicates();
        lines << "  " + name.leftJustified(12) + title + "  ·  " + runners.join(", ") + "  ·  " + modes.join(", ");
        templates.append(QJsonObject{{"name", name}, {"title", title}, {"runners", QJsonArray::fromStringList(runners)},
                                     {"completion", QJsonArray::fromStringList(modes)}});
    }
    if (!lines.empty())
        lines << "" << QString("Run '%1 new workshop <slug> --template <name>' to create a workshop.").arg(launcher);
    return {Status::passed, lines.empty() ? "No templates found in templates/." : "Workshop templates",
            {}, lines.join('\n'), {{"templates", templates}}};
}

Result scaffold(const QCommandLineParser &parser, const QString &workshop, const QStringList &args)
{
    const bool create = args.value(1) == "workshop";
    if (args.size() != 3 || (!create && args[1] != "lesson") || (create && !workshop.isEmpty()))
        usage_error("Usage: orrery new workshop SLUG --template NAME or orrery WORKSHOP new lesson ID");
    if (parser.isSet("runner"))
        usage_error("Use --template to select a scaffold. No runner is invoked.");
    for (const auto &key : options)
        if (key != "dry-run" && parser.isSet(key) && (parser.values(key).size() != 1 || parser.value(key).isEmpty()))
            usage_error("Specify one value for --" + key + ".");
    const auto mode = parser.isSet("completion") ? parser.value("completion") : QString("check");
    if (create && parser.isSet("completion"))
        usage_error("Use --completion with new lesson. A new workshop includes all template lessons.");
    if (mode != "check" && mode != "confirm")
        usage_error("Choose --completion check or --completion confirm.");

    auto name = create ? args[2] : workshop;
    if (!create && name.isEmpty())
        name = qEnvironmentVariable("ORRERY_WORKSHOP");
    if (name.isEmpty())
        usage_error("Choose a workshop on the command line or set ORRERY_WORKSHOP.");
    check_name(name, true);
    if (!create)
        check_name(args[2], false);
    const auto title = title_for(parser, args[2]);
    const auto root = "workshops/" + name;
    Plan plan;
    QJsonObject manifest;
    if (!create) {
        const auto config = root + "/workshop.json";
        const auto curriculum = root + "/curriculum.md";
        require_safe_path(config);
        require_safe_path(curriculum);
        review_course(load_course(name));
        plan.original[config] = contents(config);
        plan.original[curriculum] = contents(curriculum);
        manifest = parse_manifest(plan.original.at(config), config);
    }
    const auto source = choose_template(parser.value("template"), manifest);
    if (create)
        new_workshop(plan, source, name, title);
    else
        new_lesson(plan, source, name, manifest, args[2], title, mode);

    const bool preview = parser.isSet("dry-run");
    QStringList created, updated, lines;
    for (const auto &[path, data] : plan.create) {
        require_unused(path);
        created << path;
        lines << "  + " + path;
    }
    for (const auto &[path, data] : plan.update) {
        updated << path;
        lines << "  ~ " + path;
    }
    if (!preview) {
        plan.apply(name);
        const auto command = QString(launcher) + " " + name;
        lines << "" << "Adapt the examples, then review the code before running it."
              << "  " + command + " review" << "  " + command + " validate" + (create ? QString{} : " " + args[2]);
    }
    QJsonObject context{{"workshop", name}, {"template", source.name}, {"dry_run", preview},
                        {"created", QJsonArray::fromStringList(created)}, {"updated", QJsonArray::fromStringList(updated)}};
    if (!create) {
        context["lesson"] = args[2];
        context["completion"] = mode;
    }
    const auto summary = QString(preview ? "Would create " : "Created ") + args[1] + " " + args[2]
                         + " from " + source.name + ".";
    return {Status::passed, summary, {}, lines.join('\n'), context};
}
