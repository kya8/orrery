import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { test } from "node:test";

const { scripts } = JSON.parse(readFileSync(new URL("./package.json", import.meta.url), "utf8"));

test("each package script selects a runtime and an entry point", () => {
    assert.match(scripts.observe, /^node\s+(?:\.\/)?run\.mjs$/, "Keep the Node preview.");
    assert.match(scripts["observe:bun"], /^bun\s+run\s+(?:\.\/)?run\.mjs$/, "Keep the Bun preview.");
    assert.match(scripts.test, /^node\s+--test\s+(?:\.\/)?observation\.test\.mjs$/,
        "Use Node's test runner for the test script.");
    assert.match(scripts["test:bun"], /^bun\s+test\s+(?:\.\/)?observation\.test\.mjs$/,
        "Use Bun's test runner for the test:bun script.");

    // Only the validated test file runs. No shell, package manager or script hooks.
    const bun = Boolean(process.versions.bun);
    const args = scripts[bun ? "test:bun" : "test"].trim().split(/\s+/).slice(1);
    if (bun) args.unshift("--no-install");
    const env = { ...process.env };
    delete env.NODE_TEST_CONTEXT;
    const result = spawnSync(process.execPath, args, {
        cwd: import.meta.dirname, env, encoding: "utf8", timeout: 3000,
    });
    const output = result.stdout + result.stderr;
    assert.equal(result.status, 0, result.error?.message ?? output);
    assert.match(output, /leftover seconds/, "Run the observation tests.");
});
