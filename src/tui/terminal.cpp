#include "terminal.hpp"

#include <algorithm>
#include <charconv>
#include <utility>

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

void Terminal::resume()
{
    if (active_)
        return;
    if (!enter_mode()) {
        stopping_ = true;
        return;
    }

    active_ = true;
    if (mode_ == Mode::plain)
        return;
    viewport_ = {};
    // Alternate screen, hidden cursor, no wrapping and bracketed paste.
    // Request SGR coordinates before enabling button and wheel reports.
    write_all(u"\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[?2004h\x1b[?1006h\x1b[?1000h");
}

void Terminal::suspend()
{
    if (!active_)
        return;
    if (mode_ == Mode::full)
        write_all(u"\x1b[?1000l\x1b[?1006l\x1b[0m\x1b[?2004l\x1b[?7h\x1b[?25h\x1b[?1049l");
    restore_mode();
    active_ = false;
}

void Terminal::present(const QStringList &rows)
{
    if (!active_ || mode_ == Mode::plain)
        return;

    QString frame;
    if (const auto current = size(); viewport_ != current) {
        viewport_ = current;
        previous_.clear();
        frame = QStringLiteral("\x1b[0m\x1b[2J");
    }

    const auto count = std::min<qsizetype>(viewport_.height(), std::max(rows.size(), previous_.size()));
    for (qsizetype i = 0; i < count; ++i) {
        if (i < previous_.size() && i < rows.size() && rows[i] == previous_[i])
            continue;
        frame += "\x1b[" + QString::number(i + 1) + ";1H\x1b[0m\x1b[2K";
        if (i < rows.size())
            frame += rows[i];
    }
    if (!frame.isEmpty()) {
        frame += "\x1b[0m";
        write_all(frame);
    }
    previous_ = rows;
}

void Terminal::on_input(std::function<void(QByteArray)> callback)
{
    callback_ = std::move(callback);
}

void Terminal::dispatch(QByteArray input)
{
    if (input.contains('\x03') || input.contains('\x04') || input.contains('\x1c')) {
        stopping_ = true;
        return;
    }
    if (callback_)
        callback_(std::move(input));
}
