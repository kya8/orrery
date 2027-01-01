#pragma once

#include <QJsonArray>
#include <QJsonObject>

// Only learner failures can satisfy a workshop's negative examples.
enum class Status { passed = 0, failed = 1, error = 2 };

struct Result {
    Status status;
    QString summary;
    QJsonArray diagnostics;
    QString output;
    QJsonObject context;

    bool ok() const { return status == Status::passed; }
    int exit_code() const { return static_cast<int>(status); }
    QJsonObject json() const;
    QString headline() const;
    QString text(bool include_output) const;
    bool mentions(const QString &message) const;

    static Result problem(const QString &message, const QString &code,
                          Status status = Status::error, const QString &output = {});
    static Result from_json(const QJsonObject &data);
};

QString runner_result_error(const QJsonObject &result);
