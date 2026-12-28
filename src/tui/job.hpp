#pragma once

#include <QProcess>

#include <memory>

// Each build or preview owns a separate process tree, including grandchildren.
class Job final : public QProcess {
public:
    Job();
    ~Job() override;

    void start(const QString &program, const QStringList &arguments);
    void stop();

private:
#ifdef Q_OS_WIN
    struct WindowsJob;
    std::unique_ptr<WindowsJob> group_;
#endif
};

bool launch_editor(const QStringList &files);
