#pragma once

#include <QByteArray>
#include <QString>

namespace protocol {

int doctor();
int result(const QString &action, const QString &folder, int status, const QByteArray &transcript);
int error(const QString &message, const QByteArray &transcript);

} // namespace protocol
