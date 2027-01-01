#include "result.hpp"

#include <algorithm>

namespace {

QString diagnostic_text(const QJsonObject &diagnostic)
{
    auto location = diagnostic["file"].toString();
    for (const auto key : {"line", "column"})
        if (!location.isEmpty() && diagnostic.contains(key))
            location += ":" + QString::number(diagnostic[key].toInt());
    return (location.isEmpty() ? QString{} : location + "  ·  ") + diagnostic["message"].toString();
}

} // namespace

Result Result::problem(const QString &message, const QString &code, Status status, const QString &output)
{
    const QJsonObject diagnostic{{"severity", "error"}, {"message", message}, {"code", code}};
    return {status, message, {diagnostic}, output};
}

Result Result::from_json(const QJsonObject &data)
{
    const auto status = data["status"].toString();
    Result result{status == "passed" ? Status::passed : status == "failed" ? Status::failed : Status::error,
                  data["summary"].toString(), data["diagnostics"].toArray(), data["output"].toString()};
    for (const auto key : {"actions", "hint_command"})
        if (data.contains(key))
            result.context[key] = data[key];
    return result;
}

QJsonObject Result::json() const
{
    auto data = context;
    data["protocol"] = 2;
    data["status"] = ok() ? "passed" : status == Status::failed ? "failed" : "error";
    data["summary"] = summary;
    data["diagnostics"] = diagnostics;
    data["output"] = output;
    return data;
}

QString Result::headline() const
{
    for (const auto &value : diagnostics)
        if (value[u"severity"] == "error")
            return diagnostic_text(value.toObject());
    return summary;
}

QString Result::text(bool include_output) const
{
    QStringList lines{summary};
    for (const auto &value : diagnostics) {
        const auto diagnostic = value.toObject();
        auto line = diagnostic_text(diagnostic);
        if (diagnostic["message"].toString() == summary)
            lines[0] = line;
        else
            lines << line;
        if (diagnostic.contains("expected"))
            lines << "  Expected  " + diagnostic["expected"].toString();
        if (diagnostic.contains("actual"))
            lines << "  Actual    " + diagnostic["actual"].toString();
        if (diagnostic.contains("hint"))
            lines << "  " + diagnostic["hint"].toString();
    }
    if (include_output && !output.trimmed().isEmpty() && !lines.contains(output.trimmed()))
        lines << "" << output;
    if (context.contains("hint_command"))
        lines << "Keep going  ·  " + context["hint_command"].toString();
    return lines.join('\n');
}

bool Result::mentions(const QString &message) const
{
    return summary.contains(message) || std::ranges::any_of(diagnostics, [&](const QJsonValue &diagnostic) {
        return diagnostic["message"].toString().contains(message);
    });
}
