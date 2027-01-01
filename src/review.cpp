#include "commands.hpp"
#include "lessons.hpp"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>

#include <algorithm>
#include <stdexcept>

namespace {

[[noreturn]] void fail(const QString &path, const QString &message)
{
    throw std::runtime_error((path + ": " + message).toStdString());
}

struct Page {
    QString prose;
    QStringList blocks;
    QStringList examples;
    qsizetype task_line = -1;
};

// Keep fenced examples out of heading and link detection.
Page parse_page(const QString &path, const QString &text)
{
    static const QRegularExpression task{R"(^## (Task|Your task|Your edit|Edit .+)$)"};
    static const QRegularExpression marker{R"(^(`{3,}|~{3,})(.*)$)"};
    static const QStringList shells{"", "sh", "bash", "shell", "zsh", "powershell", "pwsh", "console"};
    Page page;
    QString fence, language, block;
    const auto lines = text.split('\n');
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const auto line = lines[i].trimmed();
        const auto match = marker.match(line);
        if (!fence.isEmpty()) {
            if (match.captured(1).startsWith(fence) && match.captured(2).isEmpty()) {
                page.blocks << block;
                if (shells.contains(language))
                    page.examples << block;
                block.clear();
                fence.clear();
            } else {
                block += line + '\n';
            }
        } else if (match.hasMatch()) {
            fence = match.captured(1);
            language = match.captured(2).simplified().section(' ', 0, 0).toLower();
        } else {
            if (page.task_line < 0 && task.match(line).hasMatch())
                page.task_line = i;
            page.prose += line + '\n';
        }
    }
    if (!fence.isEmpty())
        fail(path, "Unclosed code fence " + fence + language);
    return page;
}

Page read_page(const QString &path)
{
    // Review tracked examples before platform and runner substitutions.
    return parse_page(path, QString::fromUtf8(contents(path)));
}

void review_curriculum(const Course &course, const QString &path, const QString &prose)
{
    if (!prose.startsWith("# ") || prose.section('\n', 0, 0).size() <= 2)
        fail(path, "Start the curriculum with # Title.");

    QSet<QString> seen;
    const auto sections = prose.split("\n## ");
    for (const auto &section : sections.sliced(1)) {
        const auto key = section.section('\n', 0, 0).trimmed();
        if (std::ranges::find(course.lessons, key, &Lesson::id) == course.lessons.end())
            fail(path, "Unknown lesson in ## " + key);
        if (seen.contains(key))
            fail(path, "Duplicate section ## " + key);
        if (section.section('\n', 1).trimmed().isEmpty())
            fail(path, "Add teaching notes under ## " + key);
        seen.insert(key);
    }
    for (const auto &item : course.lessons)
        if (!seen.contains(item.id))
            fail(path, "Missing section ## " + item.id);
}

bool has_anchor(const QString &path, const QString &fragment)
{
    static const QRegularExpression heading{R"((?m)^#{1,6} +(.+)$)"};
    static const QRegularExpression punctuation{R"([^\p{L}\p{N}_ -])"};
    QSet<QString> seen;
    const auto prose = read_page(path).prose;
    for (const auto &match : heading.globalMatch(prose)) {
        const auto base = match.captured(1).toLower().remove(punctuation).replace(' ', '-');
        auto slug = base;
        for (int n = 1; seen.contains(slug); ++n)
            slug = base + '-' + QString::number(n);
        if (fragment == slug)
            return true;
        seen.insert(slug);
    }
    return false;
}

void review_link(const QString &path, const QString &link, bool protect_answer)
{
    const QUrl url(link);
    if (!url.isRelative() || link.startsWith("//"))
        return;
    auto target = url.path();
    if (target.isEmpty())
        target = path;
    else if (target.startsWith('/'))
        target.remove(0, 1); // Repository-relative link.
    else
        target = QFileInfo(path).dir().filePath(target);
    target = QDir::cleanPath(target);
    const auto parts = target.split('/');
    if (protect_answer && (parts.contains("solution") || parts.contains("variants")))
        fail(path, "Remove the link to the solution: " + link);
    if (target.startsWith("../") || !QFileInfo::exists(target))
        fail(path, "Broken local link: " + link);
    if (target.endsWith(".md", Qt::CaseInsensitive) && !url.fragment().isEmpty()
        && !has_anchor(target, url.fragment(QUrl::FullyDecoded)))
        fail(path, "No matching heading for " + link);
}

void review_links(const QString &path, const QString &prose, bool protect_answer)
{
    // Support inline destinations, images and reference-style links.
    static const QRegularExpression destination{
        R"((?m)(?:\[[^\]\n]*\]\(\s*|^\[[^\]\n]+\]:\s*)(?:<([^>\n]+)>|([^\s)]+)))"};
    for (const auto &match : destination.globalMatch(prose))
        review_link(path, match.captured(match.lastCapturedIndex()), protect_answer);

    static const QRegularExpression definition{R"((?m)^\[([^\]\n]+)\]:)"};
    static const QRegularExpression reference{R"(\[[^\]\n]+\]\[([^\]\n]+)\])"};
    QSet<QString> labels;
    for (const auto &match : definition.globalMatch(prose))
        labels.insert(match.captured(1).simplified().toLower());
    for (const auto &match : reference.globalMatch(prose))
        if (!labels.contains(match.captured(1).simplified().toLower()))
            fail(path, "Missing link definition for [" + match.captured(1) + "]");
}

void review_blocks(const QString &path, const QStringList &blocks, const Lesson &item)
{
    for (const auto &file : item.files) {
        const auto answer = QString::fromUtf8(contents(item.source + "/solution/" + file)).trimmed();
        const auto starter = QString::fromUtf8(contents(item.source + "/" + file));
        if (answer.isEmpty() || answer.simplified() == starter.simplified())
            continue;
        for (const auto &block : blocks)
            if (block.trimmed() == answer
                || (answer.contains('\n') && block.simplified().contains(answer.simplified())))
                fail(path, "Use an example instead of the complete solution for " + file);
    }
}

void review_command(const Course &course, const QString &path, const QString &example)
{
    const auto where = path + " (" + example + ")";
    QCommandLineParser parser;
    configure_parser(parser);
    if (!parser.parse(example.split(' ')))
        fail(where, parser.errorText());
    auto args = parser.positionalArguments();
    if (parser.isSet("help") || parser.isSet("version") || args.empty() || args.first() == "help")
        return;
    if (args.first() == "workshops" && args.size() == 1)
        return;
    if (args.takeFirst() != course.name)
        fail(where, "Use the workshop name " + course.name + " in this command.");
    if (parser.isSet("runner") && !course.runner_names().contains(parser.value("runner")))
        fail(where, "Unknown runner. Choose " + course.runner_names().join(" or ") + ".");
    if (!args.empty() && args.last() == "NN")
        args.last() = "01";
    try {
        if (parser.isSet("json"))
            require_json_command(args.value(0));
        parse_action(course, args, false);
    } catch (const std::invalid_argument &error) {
        fail(where, QString::fromUtf8(error.what()));
    }
}

void review_examples(const Course &course, const QString &path, Page &page)
{
    static const QRegularExpression code{R"(`([^`]+)`)"};
    for (const auto &match : code.globalMatch(page.prose))
        page.examples << match.captured(1).simplified();
    page.prose.replace(code, "code");

    // Inspect literal invocations only. Do not evaluate shell expressions.
    static const QRegularExpression command{R"((?:^|\s)((?:\.[/\\])?orrery(?:\.ps1|\.exe)?(?=\s|$)[^|;&<>#]*))"};
    for (auto example : page.examples) {
        if (!example.contains("orrery"))
            continue;
        example.replace("\\\n", " ").replace("`\n", " ");
        for (const auto &line : example.split('\n'))
            for (const auto &match : command.globalMatch(line.section('#', 0, 0)))
                review_command(course, path, match.captured(1).simplified());
    }
}

void review_page(const Course &course, const QString &path, const Lesson *item = nullptr)
{
    auto page = read_page(path);
    if (path == course.root() + "/curriculum.md")
        review_curriculum(course, path, page.prose);
    review_examples(course, path, page);
    review_links(path, page.prose, path != course.root() + "/curriculum.md");
    if (item && !page.blocks.empty())
        review_blocks(path, page.blocks, *item);
}

void review_folders(const QString &path, const auto &entries)
{
    for (const auto &folder : QDir(path).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (std::ranges::none_of(entries, [&](const auto &entry) { return entry.name == folder; }))
            fail(path + "/" + folder, "Unregistered folder. Check workshop.json.");
}

} // namespace

QString lesson_task(const QString &path, const QString &text)
{
    const auto start = parse_page(path, text).task_line;
    if (start < 0)
        fail(path, "Missing task. Use ## Task.");
    const auto task = text.section('\n', start);
    if (task.section("\n## ", 0, 0).section('\n', 1).trimmed().isEmpty())
        fail(path, "Add instructions under the task heading.");
    return task;
}

void review_course(const Course &course)
{
    const auto root = course.root() + "/";
    review_folders(root + "exercises", course.lessons);
    review_folders(root + "demos", course.demos);
    for (const auto &file : QDir(root + "docs").entryList({"*.md"}, QDir::Files))
        if (std::ranges::find(course.docs, file.chopped(3), &Guide::name) == course.docs.end())
            fail(root + "docs/" + file, "Use a regular Markdown file named <slug>.md.");
    review_page(course, root + "curriculum.md");
    if (QFileInfo::exists(root + "README.md"))
        review_page(course, root + "README.md");
    for (const auto &item : course.lessons) {
        if (!item.confirm && std::ranges::all_of(item.files, [&](const auto &file) {
                return contents(item.source + "/" + file) == contents(item.source + "/solution/" + file);
            }))
            fail(item.source, "The starter is identical to the entire reference answer.");
        review_page(course, item.source + "/lesson.md", &item);
        review_page(course, item.source + "/hint.md", &item);
    }
    for (const auto &doc : course.docs)
        review_page(course, root + "docs/" + doc.name + ".md");
    for (const auto &demo : course.demos) {
        const auto readme = root + "demos/" + demo.name + "/README.md";
        if (QFileInfo::exists(readme))
            review_page(course, readme);
    }
}
