#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QPoint>
#include <QSize>
#include <QStringList>
#include <QStringView>

#include <functional>
#include <memory>
#include <optional>

struct MouseEvent {
    enum class Kind { click, up, down };
    Kind kind;
    QPoint position; // Zero-based terminal cells.
};

std::optional<MouseEvent> mouse_event(QByteArrayView sequence);

// Owns the terminal modes and input notifier for the duration of the TUI.
class Terminal {
public:
    enum class Mode { full, plain };

    static bool interactive();
    static int cell_width(char32_t cp);
    explicit Terminal(Mode mode = Mode::full);
    ~Terminal();
    Terminal(const Terminal &) = delete;
    Terminal &operator=(const Terminal &) = delete;

    void suspend();
    void resume();
    QSize size() const;
    void present(const QStringList &rows);
    void on_input(std::function<void(QByteArray)> callback);
    bool stop_requested() const;

private:
    struct Native;
    const Mode mode_;
    std::unique_ptr<Native> native_;
    bool enter_mode();
    void restore_mode();
    void write_all(QStringView text);
    void read_input();
    void dispatch(QByteArray input);

    std::function<void(QByteArray)> callback_;
    bool active_ = false;
    bool stopping_ = false;
    QSize viewport_;
    QStringList previous_;
};
