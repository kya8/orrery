#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QPoint>
#include <QSize>
#include <QStringList>

#include <array>
#include <optional>
#include <signal.h>
#include <termios.h>

struct MouseEvent {
    enum class Kind { click, up, down };
    Kind kind;
    QPoint position; // Zero-based terminal cells.
};

std::optional<MouseEvent> mouse_event(QByteArrayView sequence);

// Owns the process's terminal and signal handlers for the duration of the TUI.
class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal &) = delete;
    Terminal &operator=(const Terminal &) = delete;

    void suspend();
    void resume();
    QSize size() const;
    void present(const QStringList &rows);
    QByteArray read_key();
    bool stop_requested() const;

private:
    static constexpr std::array handled_signals{SIGINT, SIGQUIT, SIGTERM, SIGHUP};
    std::array<struct sigaction, handled_signals.size()> saved_actions_{};
    termios original_{};
    bool active_ = false;
    QSize viewport_;
    QStringList previous_;
};
