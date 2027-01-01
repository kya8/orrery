#pragma once

#include <QByteArray>
#include <QStringList>

bool valid_relative_path(const QString &path);
QStringList source_files(const QString &folder, bool lesson_root = false);

// Workspace paths are relative to the repository root.
void require_safe_path(const QString &path);
void save_file(const QString &path, const QByteArray &data);
