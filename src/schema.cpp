#include "lessons.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <stdexcept>

namespace {

// Interpret only the keywords used by the embedded Orrery schema. Never
// load a manifest's $schema URI or resolve external references at runtime.
QString mismatch(const QJsonObject &definitions, const QJsonValue &rule,
                 const QJsonValue &value, const QString &path)
{
    if (rule.isBool())
        return rule.toBool() ? QString{} : path + " is not allowed here.";
    const auto spec = rule.toObject();
    if (spec.contains("$ref")) {
        const auto name = spec["$ref"].toString().section('/', -1);
        return mismatch(definitions, definitions[name], value, path);
    }
    if (spec.contains("const") && value != spec["const"])
        return path + " must be " + spec["const"].toVariant().toString() + ".";
    if (spec.contains("enum") && !spec["enum"].toArray().contains(value))
        return path + " must be one of " + spec["enum"].toVariant().toStringList().join(", ") + ".";

    const auto type = spec["type"].toString();
    if ((type == "object" && !value.isObject()) || (type == "array" && !value.isArray())
        || (type == "string" && !value.isString()) || (type == "boolean" && !value.isBool()))
        return path + " must have type " + type + ".";
    if (type == "integer" && (!value.isDouble() || value.toInt() < spec["minimum"].toInt()))
        return path + " must be a positive integer.";
    if (spec.contains("pattern")) {
        const auto pattern = spec["pattern"].toString();
        if (!QRegularExpression(pattern).match(value.toString()).hasMatch())
            return path + " must match " + pattern + ".";
    }
    if (value.isArray()) {
        const auto items = value.toArray();
        if (items.size() < spec["minItems"].toInt())
            return path + " must not be empty.";
        if (spec.contains("maxItems") && items.size() > spec["maxItems"].toInt())
            return path + " must be empty.";
        QSet<QString> seen;
        for (qsizetype i = 0; spec.contains("items") && i < items.size(); ++i) {
            const auto where = path + "[" + QString::number(i) + "]";
            if (auto error = mismatch(definitions, spec["items"], items[i], where); !error.isEmpty())
                return error;
            if (spec["uniqueItems"].toBool()) {
                const auto text = items[i].toString();
                if (seen.contains(text))
                    return where + " duplicates '" + text + "'.";
                seen.insert(text);
            }
        }
    }
    if (value.isObject()) {
        const auto object = value.toObject();
        for (const auto &key : spec["required"].toArray())
            if (!object.contains(key.toString()))
                return path + " needs '" + key.toString() + "'.";
        const auto properties = spec["properties"].toObject();
        for (auto it = object.begin(); it != object.end(); ++it) {
            const auto where = path + "." + it.key();
            if (!properties.contains(it.key())) {
                if (!spec["additionalProperties"].toBool(true))
                    return where + " is an unknown field.";
                continue;
            }
            if (auto error = mismatch(definitions, properties[it.key()], it.value(), where); !error.isEmpty())
                return error;
        }
        QStringList errors;
        for (const auto &alternative : spec["anyOf"].toArray()) {
            const auto error = mismatch(definitions, alternative, value, path);
            if (error.isEmpty()) {
                errors.clear();
                break;
            }
            errors << error;
        }
        if (!errors.isEmpty())
            return errors.join(" Or ");
        if (spec.contains("if")) {
            const bool match = mismatch(definitions, spec["if"], value, path).isEmpty();
            return mismatch(definitions, spec[match ? "then" : "else"], value, path);
        }
    }
    return {};
}

} // namespace

void validate_manifest(const QJsonObject &manifest, const QString &path)
{
    static const auto schema = QJsonDocument::fromJson(contents(":/schema/workshop.schema.json")).object();
    if (schema.isEmpty())
        throw std::runtime_error("Invalid built-in workshop schema.");
    const auto error = mismatch(schema["$defs"].toObject(), schema, manifest, path);
    if (!error.isEmpty())
        throw std::runtime_error(error.toStdString());
}

QString runner_result_error(const QJsonObject &result)
{
    static const auto schema = QJsonDocument::fromJson(contents(":/schema/runner-result.schema.json")).object();
    if (schema.isEmpty())
        throw std::runtime_error("Invalid built-in runner result schema.");
    return mismatch(schema["$defs"].toObject(), schema, result, "Runner result");
}
