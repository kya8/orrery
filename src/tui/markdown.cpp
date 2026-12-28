#include "markdown.hpp"

#include <QRegularExpression>

#include <utility>

namespace {

void append(Line &line, const QString &text, Tone tone = Tone::text, bool bold = false)
{
    auto &spans = line.spans;
    if (!spans.empty() && spans.back().tone == tone && spans.back().bold == bold)
        spans.back().text += text;
    else
        spans.push_back({text, tone, bold});
}

// Keep a command or a short expression together, including adjacent punctuation.
void paragraph(std::vector<Line> &out, QString text, int width,
               const QString &marker = {}, bool heading = false)
{
    // Keep link labels readable in the terminal. Plain output retains the URLs.
    static const QRegularExpression link{R"(\[([^\]]+)\]\([^)]+\))"};
    text.replace(link, "\\1");
    static const QRegularExpression words{R"((?:`[^`]+`|\*\*[^*]+\*\*|\S)+)"};
    const int marker_width = cell_width(marker);
    const int indent = marker_width < width ? marker_width : 0;
    int used = indent;
    const auto wrap = [&] {
        out.emplace_back();
        if (indent)
            append(out.back(), QString(indent, ' '));
        used = indent;
    };
    out.emplace_back();
    if (indent)
        append(out.back(), marker, Tone::cyan, true);

    for (const auto &match : words.globalMatch(text)) {
        auto word = match.captured();
        const bool code = word.contains('`');
        const bool bold = heading || word.contains("**");
        if (code)
            word.remove('`');
        if (bold)
            word.remove("**");

        const auto tone = code ? Tone::cyan : bold ? Tone::bright : Tone::text;
        if (used > indent && used + 1 + cell_width(word) > width)
            wrap();
        else if (used > indent) {
            append(out.back(), " ", heading ? Tone::bright : Tone::text, heading);
            ++used;
        }
        // A path or identifier may itself exceed the width of a narrow pane.
        while (word.size() > width - indent) {
            append(out.back(), word.left(width - indent), tone, bold);
            word.remove(0, width - indent);
            wrap();
        }
        append(out.back(), word, tone, bold);
        used += cell_width(word);
    }
}

void code_line(std::vector<Line> &out, QString line, int width)
{
    // Shared lexical cues for fenced code examples.
    static const QRegularExpression tokens{
        R"((//.*)|("[^"]*"|'[^']*'|`[^`]*`)|)"
        R"((\b(?:readonly|required|property|signal|function|int|real|bool|string|return|const|true|false|)"
        R"(async|await|export|import|let|type|interface|number|boolean|unknown|null|undefined)\b)|)"
        R"((\b\d+(?:\.\d+)?\b|--[\w-]+)|)"
        R"((\b\w+(?=\s*\()|\b[A-Z]\w*\b)|(\b\w+(?=:(?!:)))|.)"};
    static constexpr Tone colors[] = {Tone::text, Tone::muted, Tone::green, Tone::violet,
                                      Tone::yellow, Tone::cyan, Tone::bright};

    line.replace('\t', "    ");
    do {
        auto count = line.size();
        if (count > width) {
            const auto space = line.lastIndexOf(' ', width - 1);
            count = space > width / 2 ? space + 1 : width;
        }
        auto &row = out.emplace_back();
        row.code = true;
        for (const auto &match : tokens.globalMatch(line.left(count)))
            append(row, match.captured(), colors[match.lastCapturedIndex()]);
        line.remove(0, count);
    } while (!line.isEmpty());
}

} // namespace

std::vector<Line> markdown(const QString &source, int width)
{
    static const QRegularExpression marker{R"(^(?:-|\d+\.) )"};
    std::vector<Line> out;
    if (width <= 0)
        return out;

    QString block, prefix;
    const auto flush = [&] {
        if (!block.isEmpty())
            paragraph(out, block, width, prefix);
        block.clear();
        prefix.clear();
    };

    bool fenced = false;
    bool gap = false;
    for (const auto &raw : source.split('\n')) {
        const auto text = raw.trimmed();
        if (text.startsWith("```")) {
            flush();
            fenced = !fenced;
            gap = !out.empty();
        } else if (fenced) {
            if (std::exchange(gap, false))
                out.emplace_back();
            code_line(out, raw, width);
        } else if (text.isEmpty()) {
            if (!block.isEmpty()) {
                flush();
                gap = true;
            }
        } else if (text.startsWith('#')) {
            flush();
            if (text.startsWith("##") && !text.endsWith("· Hints")) {
                if (!out.empty())
                    out.emplace_back();
                paragraph(out, text.section(' ', 1), width, "▎ ", true);
            }
            gap = false;
        } else {
            if (std::exchange(gap, false))
                out.emplace_back();
            if (const auto item = marker.match(text); item.hasMatch()) {
                flush();
                prefix = text.front() == '-' ? QString("• ") : item.captured();
                block = text.mid(item.capturedEnd());
            } else {
                if (!block.isEmpty())
                    block += ' ';
                block += text;
            }
        }
    }
    flush();
    return out;
}
