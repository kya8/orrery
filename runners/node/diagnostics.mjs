import { isAbsolute, relative, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { stripVTControlCharacters } from "node:util";

function location(file, line, column) {
    const path = relative(process.cwd(), file.startsWith("file:") ? fileURLToPath(file) : file);
    if (!path || isAbsolute(path) || path.startsWith(".." + sep) || !Number(line) || !Number(column))
        return {};
    return { file: path.split(sep).join("/"), line: Number(line), column: Number(column) };
}

function source(block, prefix) {
    // Assertion stacks and Bun lint output both point at file:line:column.
    const frame = block.match(/^ +at (?:async )?(?:.+? \()?(.+\.\w+):(\d+):(\d+)\)?$/m);
    if (frame)
        return location(...frame.slice(1));

    // Node syntax errors show the path before the source line and caret.
    const syntax = prefix.match(/^(.+):(\d+)\n[^\n]*\n( *)\^+\s*$/m);
    return syntax ? location(syntax[1], syntax[2], syntax[3].length + 1) : {};
}

export function diagnostics(output) {
    const text = stripVTControlCharacters(output).replaceAll("\r\n", "\n");
    const types = /^(.+)\((\d+),(\d+)\): error (TS\d+): (.+(?:\n +.+)*)/gm;
    const items = [];
    for (const [, file, line, column, code, detail] of text.matchAll(types)) {
        const message = detail.replace(/\n +/g, " ");
        items.push({ severity: "error", code, message, ...location(file, line, column) });
    }
    if (items.length)
        return items;

    const headers = [...text.matchAll(/^ *(\w*Error|error|warn)(?: \[(\w+)\])?: (.+)$/gm)];
    for (const [i, header] of headers.entries()) {
        const [, kind, name, message] = header;
        const block = text.slice(header.index, headers[i + 1]?.index);
        const severity = kind === "warn" ? "warning" : "error";
        const rule = message.match(/ {2}([a-z0-9-]+)$/)?.[1];
        const code = name ?? (kind === "AssertionError" ? "ERR_ASSERTION" : rule ?? kind);
        const item = { severity, code, message, ...source(block, text.slice(0, header.index)) };
        if (kind === "AssertionError") {
            const expected = block.match(/^ +expected: (.+),$/m);
            const actual = block.match(/^ +actual: (.+),$/m);
            if (expected && actual) {
                item.expected = expected[1];
                item.actual = actual[1];
            }
        }
        const note = block.match(/^note: (.+)/m);
        if (note)
            item.hint = note[1];
        items.push(item);
    }
    return items;
}
