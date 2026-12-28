#include "job.hpp"

#include <QSignalBlocker>

#ifdef Q_OS_WIN
#include <windows.h>

#include <cstddef>
#include <vector>

struct Job::WindowsJob {
    HANDLE handle = CreateJobObjectW(nullptr, nullptr);
    std::vector<std::byte> storage;
    STARTUPINFOEXW startup{};

    bool initialize()
    {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!handle || !SetInformationJobObject(handle, JobObjectExtendedLimitInformation,
                                                 &limits, sizeof(limits)))
            return false;

        // Attach at creation so even an immediately spawned child belongs to the job.
        SIZE_T size = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
        storage.resize(size);
        auto *attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        if (!size || !InitializeProcThreadAttributeList(attributes, 1, 0, &size))
            return false;
        startup.lpAttributeList = attributes;
        return UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST,
                                         &handle, sizeof(handle), nullptr, nullptr);
    }

    ~WindowsJob()
    {
        if (startup.lpAttributeList)
            DeleteProcThreadAttributeList(startup.lpAttributeList);
        if (handle)
            CloseHandle(handle);
    }
};
#else
#include <signal.h>
#endif

Job::Job()
{
    setProcessChannelMode(MergedChannels);
    setStandardInputFile(nullDevice());
#ifdef Q_OS_WIN
    setCreateProcessArgumentsModifier([this](CreateProcessArguments *args) {
        auto &info = group_->startup;
        info.StartupInfo = *args->startupInfo;
        info.StartupInfo.cb = sizeof(info);
        args->startupInfo = &info.StartupInfo;
        args->flags |= EXTENDED_STARTUPINFO_PRESENT;
    });
    connect(this, &QProcess::finished, this, [this] { group_.reset(); });
#else
    setUnixProcessParameters(UnixProcessFlag::CreateNewSession);
#endif
}

Job::~Job()
{
    stop();
}

void Job::start(const QString &program, const QStringList &arguments)
{
    stop();
#ifdef Q_OS_WIN
    group_ = std::make_unique<WindowsJob>();
    if (!group_->initialize()) {
        setErrorString(QStringLiteral("Cannot create Windows job (error %1).").arg(GetLastError()));
        group_.reset();
        emit errorOccurred(FailedToStart);
        return;
    }
#endif
    QProcess::start(program, arguments, ReadOnly);
}

void Job::stop()
{
    const QSignalBlocker block(this);
#ifdef Q_OS_WIN
    group_.reset(); // Closing the last handle terminates all outstanding processes.
#else
    if (state() == Starting)
        waitForStarted(500);
    const auto pid = static_cast<pid_t>(processId());
    if (pid > 0) {
        ::kill(-pid, SIGTERM);
        if (waitForFinished(500))
            return;
        ::kill(-pid, SIGKILL);
    }
#endif
    if (state() != NotRunning)
        waitForFinished(500);
}

bool launch_editor(const QStringList &files)
{
    auto command = QProcess::splitCommand(qEnvironmentVariable("VISUAL", qEnvironmentVariable("EDITOR")));
#ifdef Q_OS_WIN
    if (command.isEmpty()) {
        for (const auto &file : files)
            if (!QProcess::startDetached("notepad.exe", {file}))
                return false;
        return true;
    }
#else
    if (command.isEmpty())
        command << "vi";
#endif
    const auto program = command.takeFirst();
    command += files;
    QProcess editor;
    editor.setInputChannelMode(QProcess::ForwardedInputChannel);
    editor.setProcessChannelMode(QProcess::ForwardedChannels);
#ifdef Q_OS_WIN
    editor.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
        args->flags &= ~CREATE_NO_WINDOW;
    });
#endif
    editor.start(program, command);
    return editor.waitForFinished(-1) && editor.exitStatus() == QProcess::NormalExit
        && editor.exitCode() == 0;
}
