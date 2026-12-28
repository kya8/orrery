#include "terminal.hpp"

#include <QWinEventNotifier>

#include <stdexcept>
#include <windows.h>

struct Terminal::Native {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD input_mode = 0;
    DWORD output_mode = 0;
    QWinEventNotifier reader;
};

bool Terminal::interactive()
{
    DWORD mode;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)
        && GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
}

Terminal::Terminal(Mode mode) : mode_(mode), native_(std::make_unique<Native>())
{
    if (!GetConsoleMode(native_->input, &native_->input_mode)
        || !GetConsoleMode(native_->output, &native_->output_mode))
        throw std::runtime_error("The workshop needs an interactive terminal.");

    native_->reader.setHandle(native_->input);
    QObject::connect(&native_->reader, &QWinEventNotifier::activated, [this] { read_input(); });
    resume();
    if (!active_)
        throw std::runtime_error("Use a terminal with virtual terminal input and output enabled.");
}

Terminal::~Terminal()
{
    suspend();
}

bool Terminal::enter_mode()
{
    const DWORD output = native_->output_mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (mode_ == Mode::full && !SetConsoleMode(native_->output, output))
        return false;

    DWORD input = native_->input_mode | ENABLE_EXTENDED_FLAGS | ENABLE_VIRTUAL_TERMINAL_INPUT;
    input &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_QUICK_EDIT_MODE);
    if (!SetConsoleMode(native_->input, input)) {
        if (mode_ == Mode::full)
            SetConsoleMode(native_->output, native_->output_mode);
        return false;
    }
    native_->reader.setEnabled(true);
    return true;
}

void Terminal::restore_mode()
{
    native_->reader.setEnabled(false);
    FlushConsoleInputBuffer(native_->input);
    SetConsoleMode(native_->input, native_->input_mode);
    if (mode_ == Mode::full)
        SetConsoleMode(native_->output, native_->output_mode);
}

QSize Terminal::size() const
{
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (!GetConsoleScreenBufferInfo(native_->output, &info))
        return {80, 24};
    const auto &window = info.srWindow;
    return {window.Right - window.Left + 1, window.Bottom - window.Top + 1};
}

void Terminal::write_all(QStringView text)
{
    // The wide APIs avoid changing the console's shared code pages.
    while (!text.isEmpty()) {
        DWORD written = 0;
        if (!WriteConsoleW(native_->output, text.data(), DWORD(text.size()), &written, nullptr) || !written) {
            stopping_ = true;
            return;
        }
        text = text.sliced(written);
    }
}

void Terminal::read_input()
{
    if (!active_)
        return;
    // The console also signals focus and resize events. Drain only queued
    // records so these events cannot block the Qt loop waiting for a key.
    DWORD count = 0;
    if (!GetNumberOfConsoleInputEvents(native_->input, &count)) {
        stopping_ = true;
        return;
    }
    if (!count)
        return;
    INPUT_RECORD records[256];
    if (!ReadConsoleInputW(native_->input, records, 256, &count)) {
        stopping_ = true;
        return;
    }

    // In VT input mode the console encodes keys and mouse reports as the
    // same escape sequences handled by the Unix terminal.
    QString text;
    for (DWORD i = 0; i < count; ++i) {
        if (records[i].EventType != KEY_EVENT)
            continue;
        const auto &key = records[i].Event.KeyEvent;
        if (key.bKeyDown && key.uChar.UnicodeChar)
            text += QString(key.wRepeatCount, QChar(char16_t(key.uChar.UnicodeChar)));
    }
    if (!text.isEmpty())
        dispatch(text.toUtf8());
}

bool Terminal::stop_requested() const
{
    return stopping_;
}

int Terminal::cell_width(char32_t cp)
{
    // The Windows CRT has no wcwidth. Allow for combining marks, East
    // Asian wide characters and emoji in filenames and compiler output.
    if (QChar::category(cp) == QChar::Mark_NonSpacing || cp == 0x200d)
        return 0;
    if ((cp >= 0x1100 && cp <= 0x115f) || (cp >= 0x2e80 && cp <= 0xa4cf)
        || (cp >= 0xac00 && cp <= 0xd7a3) || (cp >= 0xf900 && cp <= 0xfaff)
        || (cp >= 0xff01 && cp <= 0xff60) || (cp >= 0x1f300 && cp <= 0x1faff)
        || (cp >= 0x20000 && cp <= 0x3fffd))
        return 2;
    return 1;
}
