import { trace } from "./camera/trace.mjs";

for (const wait of [false, true])
    console.log(wait ? "Wait first  " : "Report first", (await trace(wait)).join(" → "));
