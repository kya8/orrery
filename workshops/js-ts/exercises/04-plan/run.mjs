import { read_plan } from "./plan.mts";

for (const message of [
    '{"frames":3,"seconds":20}',
    '{"frames":3,"seconds":"20"}',
    '{"frames":8,"seconds":30,"camera":"west"}',
    'null',
]) {
    const plan = read_plan(JSON.parse(message));
    console.log(message, "→", plan ?? "rejected");
}
