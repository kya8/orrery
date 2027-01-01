import { spawnSync } from "node:child_process";
import { existsSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { diagnostics } from "./diagnostics.mjs";

const [action, , , folder, variant] = process.argv.slice(2);
const compiler = fileURLToPath(new URL("./node_modules/typescript/lib/tsc.js", import.meta.url));
const bun = Boolean(process.versions.bun);
const install = bun ? "bun install --cwd runners/node --frozen-lockfile" : "npm ci --prefix runners/node";
const install_hint = "From the repository root run " + install + ".";
const structured = process.env.ORRERY_PROTOCOL === "2"
    && ["check", "check-demo", "lint", "doctor"].includes(action);
let output = "";
const items = [];

function finish(status, summary) {
    const result = { protocol: 2, status, summary, diagnostics: items, output };
    if (action === "doctor")
        result.actions = ["check", "run", "lint", "demo", "check-demo"];
    // Flush even a large report before exiting a nested compiler/test invocation.
    writeFileSync(1, JSON.stringify(result) + "\n");
    process.exit({ passed: 0, failed: 1, error: 2 }[status]);
}

function fail(message, code = "js.setup", hint) {
    if (structured) {
        items.push({ severity: "error", code, message, hint });
        finish("error", message);
    }
    console.error("error:", hint ? message + " " + hint : message);
    process.exit(1);
}

function inputs(dir = ".") {
    const files = [];
    for (const entry of readdirSync(dir, { withFileTypes: true })) {
        if (entry.name.startsWith("."))
            continue;
        const path = dir === "." ? entry.name : dir + "/" + entry.name;
        if (entry.isFile())
            files.push(path);
        else if (entry.isDirectory() && !["node_modules", "build", "dist"].includes(entry.name))
            files.push(...inputs(path));
    }
    return files;
}

function run_args(args) {
    return bun ? ["--no-install", "run", ...args] : args;
}

function doctor(files) {
    const runtime = bun ? "Bun " + process.versions.bun : "Node.js " + process.versions.node;
    items.push({ severity: "info", code: "js.runtime", message: runtime + " at " + process.execPath });
    if (files.some(file => file.endsWith(".mts"))) {
        if (!existsSync(compiler))
            fail("TypeScript is missing.", "js.typescript", install_hint);
        const pkg = JSON.parse(readFileSync(new URL("./package.json", import.meta.url), "utf8"));
        const required = pkg.dependencies.typescript;
        const probe = spawnSync(process.execPath, run_args([compiler, "--version"]), {
            encoding: "utf8", timeout: 2500, env: { ...process.env, NODE_DISABLE_COMPILE_CACHE: "1" },
        });
        const actual = probe.stdout?.match(/^Version (\S+)/)?.[1];
        if (probe.status !== 0 || !actual)
            fail("Cannot run the TypeScript compiler.", "js.typescript", install_hint);
        if (actual !== required)
            fail(`Found TypeScript ${actual}, need ${required}.`, "js.typescript", install_hint);
        items.push({ severity: "info", code: "js.typescript", message: "TypeScript " + actual });
    }
    if (files.some(file => file.endsWith("/index.html")))
        items.push({ severity: "info", code: "js.browser", message: "Open HTML previews in a browser." });
    finish("passed", runtime + " is ready.");
}

function execute(args, options = {}) {
    const result = spawnSync(process.execPath, args, {
        stdio: "inherit", ...options,
        ...(structured && { stdio: "pipe", encoding: "utf8" }),
    });
    const log = structured ? (result.stdout ?? "") + (result.stderr ?? "") : "";
    output += log;
    if (result.error || result.signal)
        fail(result.error?.message ?? `Runtime terminated by ${result.signal}.`, "js.process");
    if (structured && (result.status || action === "lint"))
        items.push(...diagnostics(log));
    if (!result.status)
        return;
    if (!structured)
        process.exit(result.status);
    const error = items.find(item => item.severity === "error");
    if (!error)
        fail(`Runtime exited with status ${result.status}. See the output for details.`, "js.process");
    finish("failed", error.message);
}

function run(args, options) {
    execute(run_args(args), options);
}

function type_check(files) {
    const sources = files.filter(file => file.endsWith(".mts"));
    if (sources.length === 0)
        return;
    if (!existsSync(compiler))
        fail("TypeScript is missing.", "js.typescript", install_hint);
    run([compiler, "--strict", "--noEmit", "--erasableSyntaxOnly", "--target", "ES2023",
         "--module", "nodenext", "--allowImportingTsExtensions", "--skipLibCheck",
         "--pretty", "false", ...sources]);
}

function main() {
    if (!bun && Number(process.versions.node.split(".")[0]) < 24)
        fail("Use Node.js 24 or later.", "js.runtime");

    process.chdir(folder);
    const files = inputs();
    const browser = files.includes("index.html");
    if (structured && action === "doctor")
        doctor(files);

    switch (action) {
    case "run":
    case "demo":
        if (browser)
            console.log("Open in your browser and reload after edits:\n" + pathToFileURL(resolve("index.html")));
        else
            run(["./run.mjs"]);
        break;
    case "lint":
        type_check(files);
        if (bun) {
            execute(["lint", "--no-script", ...files.filter(file => /\.m?[jt]s$/.test(file))]);
        } else {
            for (const file of files.filter(file => /\.m?js$/.test(file)))
                execute(["--check", file]);
        }
        break;
    case "check":
    case "check-demo":
        if (!browser && !files.includes("run.mjs"))
            fail("This example needs run.mjs or index.html.");
        if (!files.includes("check.mjs"))
            fail("Missing check.mjs.");
        type_check(files);
        execute(bun ? ["--no-install", "test", "./check.mjs"] :
                      ["--test", "--test-timeout=5000", "--test-reporter=spec", "check.mjs"]);
        if (variant === "solution" && !browser)
            run(["./run.mjs"], { timeout: 5000, stdio: ["ignore", "ignore", "inherit"] });
        break;
    default:
        fail(`Unknown JavaScript action '${action}'.`);
    }
    if (structured)
        finish("passed", action === "lint" ? "Lint passed." : "Checks passed.");
}

try {
    main();
} catch (error) {
    fail(error.message);
}
