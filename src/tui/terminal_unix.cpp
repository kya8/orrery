#include "terminal.hpp"

#include <QSocketNotifier>

#include <array>
#include <cerrno>
#include <csignal>
#include <cwchar>
#include <stdexcept>
#include <string_view>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace {
volatile std::sig_atomic_t interrupted = 0;
constexpr std::array handled_signals{SIGINT, SIGQUIT, SIGTERM, SIGHUP};

void request_stop(int)
{
    interrupted = 1;
}
} // namespace

struct Terminal::Native {
    termios original{};
    std::array<struct sigaction, handled_signals.size()> saved_actions{};
    QSocketNotifier reader{STDIN_FILENO, QSocketNotifier::Read};
};

bool Terminal::interactive()
{
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
}

Terminal::Terminal(Mode mode) : mode_(mode), native_(std::make_unique<Native>())
{
    if (!interactive() || tcgetattr(STDIN_FILENO, &native_->original) != 0)
        throw std::runtime_error("The workshop needs an interactive terminal.");

    QObject::connect(&native_->reader, &QSocketNotifier::activated, [this] { read_input(); });
    interrupted = 0;
    struct sigaction action{};
    sigemptyset(&action.sa_mask);
    action.sa_handler = request_stop;
    for (size_t i = 0; i < handled_signals.size(); ++i)
        sigaction(handled_signals[i], &action, &native_->saved_actions[i]);
    resume();
}

Terminal::~Terminal()
{
    suspend();
    for (size_t i = 0; i < handled_signals.size(); ++i)
        sigaction(handled_signals[i], &native_->saved_actions[i], nullptr);
}

bool Terminal::enter_mode()
{
    auto mode = native_->original;
    mode.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    mode.c_iflag &= ~(IXON | ICRNL | INLCR | IGNCR);
    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) != 0)
        return false;
    native_->reader.setEnabled(true);
    return true;
}

void Terminal::restore_mode()
{
    native_->reader.setEnabled(false);
    // Discard pending shortcut keys before returning control to the shell.
    while (tcsetattr(STDIN_FILENO, TCSAFLUSH, &native_->original) != 0 && errno == EINTR) {}
}

QSize Terminal::size() const
{
    winsize window{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0 || !window.ws_col || !window.ws_row)
        return {80, 24};
    return {window.ws_col, window.ws_row};
}

void Terminal::write_all(QStringView text)
{
    const auto bytes = text.toUtf8();
    std::string_view data(bytes.constData(), bytes.size());
    while (!data.empty()) {
        const auto count = write(STDOUT_FILENO, data.data(), data.size());
        if (count > 0)
            data.remove_prefix(count);
        else if (count == 0 || errno != EINTR) {
            stopping_ = true;
            break;
        }
    }
}

void Terminal::read_input()
{
    if (!active_)
        return;
    char bytes[256];
    const auto count = read(STDIN_FILENO, bytes, sizeof bytes);
    if (count <= 0) {
        if (count == 0 || (errno != EINTR && errno != EAGAIN))
            stopping_ = true;
        return;
    }
    const QByteArray input{bytes, count};
    if (input.contains('\x1a')) { // Restore the shell before stopping on Ctrl-Z.
        suspend();
        raise(SIGSTOP);
        resume();
        dispatch({}); // Redraw after a foreground resume.
        return;
    }
    dispatch(input);
}

bool Terminal::stop_requested() const
{
    return interrupted || stopping_;
}

int Terminal::cell_width(char32_t cp)
{
    const int width = ::wcwidth(static_cast<wchar_t>(cp));
    return width < 0 ? 1 : width;
}
