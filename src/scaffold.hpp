#pragma once

#include "result.hpp"

#include <QCommandLineParser>

void configure_scaffolding(QCommandLineParser &parser);
void reject_scaffold_options(const QCommandLineParser &parser);
Result list_templates();
Result scaffold(const QCommandLineParser &parser, const QString &workshop, const QStringList &args);
