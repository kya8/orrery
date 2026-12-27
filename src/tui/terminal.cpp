#include "terminal.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <stdexcept>
#include <string_view>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {
volatile sig_atomic_t stopping = 0;

void request_stop(int)
{
    stopping = 1;
}

void write_all(std::string_view data)
{
    while (!data.empty()) {
        const auto count = write(STDOUT_FILENO, data.data(), data.size());
        if (count > 0)
            data.remove_prefix(count);
        else if (count == 0 || errno != EINTR) {
            stopping = 1;
            break;
        }
    }
}
} // namespace

std::optional<MouseEvent> mouse_event(QByteArrayView sequence)
{
    int button, column, row;
    if (sequence.startsWith("\x1b[<")) {
        // SGR sends decimal fields. Only uppercase M reports a press.
        auto cursor = sequence.begin() + 3;
        const auto end = sequence.end();
        const auto field = [&](int &value, char delimiter) {
            if (cursor == end || *cursor == '-')
                return false;
            const auto [next, error] = std::from_chars(cursor, end, value);
            if (error != std::errc{} || next == end || *next != delimiter)
                return false;
            cursor = next + 1;
            return true;
        };
        if (!field(button, ';') || !field(column, ';') || !field(row, 'M') || cursor != end)
            return std::nullopt;
    } else if (sequence.startsWith("\x1b[M") && sequence.size() == 6) {
        // Terminals without SGR encode each field in one byte, offset by 32.
        button = static_cast<unsigned char>(sequence[3]) - 32;
        column = static_cast<unsigned char>(sequence[4]) - 32;
        row = static_cast<unsigned char>(sequence[5]) - 32;
    } else {
        return std::nullopt;
    }
    if (column < 1 || row < 1)
        return std::nullopt;
    const QPoint position{column - 1, row - 1};
    switch (button) {
    case 0: return MouseEvent{MouseEvent::Kind::click, position};
    case 64: return MouseEvent{MouseEvent::Kind::up, position};
    case 65: return MouseEvent{MouseEvent::Kind::down, position};
    default: return std::nullopt;
    }
}

Terminal::Terminal()
{
    if (!isatty(STDOUT_FILENO) || tcgetattr(STDIN_FILENO, &original_) != 0)
        throw std::runtime_error("The workshop needs an interactive terminal.");

    stopping = 0;
    struct sigaction action{};
    sigemptyset(&action.sa_mask);
    action.sa_handler = request_stop;
    for (size_t i = 0; i < handled_signals.size(); ++i)
        sigaction(handled_signals[i], &action, &saved_actions_[i]);
    resume();
}

Terminal::~Terminal()
{
    suspend();
    for (size_t i = 0; i < handled_signals.size(); ++i)
        sigaction(handled_signals[i], &saved_actions_[i], nullptr);
}

void Terminal::resume()
{
    if (active_)
        return;

    auto mode = original_;
    mode.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    mode.c_iflag &= ~(IXON | ICRNL | INLCR | IGNCR);
    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) != 0) {
        stopping = 1;
        return;
    }

    active_ = true;
    viewport_ = {};
    // Alternate screen, hidden cursor, no wrapping and bracketed paste.
    // Request SGR coordinates before enabling button and wheel reports.
    write_all("\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[?2004h\x1b[?1006h\x1b[?1000h");
}

void Terminal::suspend()
{
    if (!active_)
        return;
    write_all("\x1b[?1000l\x1b[?1006l");
    // Discard any pending shortcut keys before returning control to the shell.
    while (tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_) != 0 && errno == EINTR) {}
    write_all("\x1b[0m\x1b[?2004l\x1b[?7h\x1b[?25h\x1b[?1049l");
    active_ = false;
}

QSize Terminal::size() const
{
    winsize window{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0 || !window.ws_col || !window.ws_row)
        return {80, 24};
    return {window.ws_col, window.ws_row};
}

void Terminal::present(const QStringList &rows)
{
    if (!active_)
        return;

    QByteArray frame;
    if (const auto current = size(); viewport_ != current) {
        viewport_ = current;
        previous_.clear();
        frame = "\x1b[0m\x1b[2J";
    }

    const auto count = std::min<qsizetype>(viewport_.height(), std::max(rows.size(), previous_.size()));
    for (qsizetype i = 0; i < count; ++i) {
        if (i < previous_.size() && i < rows.size() && rows[i] == previous_[i])
            continue;
        frame += "\x1b[" + QByteArray::number(i + 1) + ";1H\x1b[0m\x1b[2K";
        if (i < rows.size())
            frame += rows[i].toUtf8();
    }
    if (!frame.isEmpty()) {
        frame += "\x1b[0m";
        write_all(frame);
    }
    previous_ = rows;
}

QByteArray Terminal::read_key()
{
    char bytes[256];
    const auto count = read(STDIN_FILENO, bytes, sizeof bytes);
    if (count <= 0) {
        if (count == 0 || (errno != EINTR && errno != EAGAIN))
            stopping = 1;
        return {};
    }
    const QByteArray input{bytes, count};
    if (input.contains('\x03') || input.contains('\x04') || input.contains('\x1c')) {
        stopping = 1;
        return {};
    }
    if (input.contains('\x1a')) { // Restore the shell before stopping on Ctrl-Z.
        suspend();
        raise(SIGSTOP);
        resume();
        return {};
    }
    return input;
}

bool Terminal::stop_requested() const
{
    return stopping;
}
