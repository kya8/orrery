import { spawnSync } from "node:child_process";
import { existsSync, readdirSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const [action, , , folder, variant] = process.argv.slice(2);
const compiler = fileURLToPath(new URL("./node_modules/typescript/lib/tsc.js", import.meta.url));
const bun = Boolean(process.versions.bun);

function fail(message) {
    console.error("error:", message);
    process.exit(1);
}

if (!bun && Number(process.versions.node.split(".")[0]) < 24)
    fail("Use Node.js 24 or later.");

process.chdir(folder);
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

const files = inputs();
const browser = files.includes("index.html");

function execute(args, options = {}) {
    const { status, error, signal } = spawnSync(process.execPath, args, {
        stdio: "inherit", ...options,
    });
    if (error || signal)
        fail(error?.message ?? `Runtime terminated by ${signal}.`);
    if (status)
        process.exit(status);
}

function run(args, options) {
    execute(bun ? ["--no-install", "run", ...args] : args, options);
}

function type_check() {
    const sources = files.filter(file => file.endsWith(".mts"));
    if (sources.length === 0)
        return;
    if (!existsSync(compiler)) {
        const install = bun ? "bun install --cwd runners/node --frozen-lockfile" : "npm ci --prefix runners/node";
        fail(`Install the compiler from the repository root with ${install}.`);
    }
    run([compiler, "--strict", "--noEmit", "--erasableSyntaxOnly", "--target", "ES2023",
         "--module", "nodenext", "--allowImportingTsExtensions", "--skipLibCheck",
         "--pretty", "false", ...sources]);
}

switch (action) {
case "run":
case "demo":
    if (browser)
        console.log("Open in your browser and reload after edits:\n" + pathToFileURL(resolve("index.html")));
    else
        run(["./run.mjs"]);
    break;
case "lint":
    type_check();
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
    type_check();
    execute(bun ? ["--no-install", "test", "./check.mjs"] :
                  ["--test", "--test-timeout=5000", "--test-reporter=spec", "check.mjs"]);
    if (variant === "solution" && !browser)
        run(["./run.mjs"], { timeout: 5000, stdio: ["ignore", "ignore", "inherit"] });
    break;
default:
    fail(`Unknown JavaScript action '${action}'.`);
}
