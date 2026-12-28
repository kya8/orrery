const frames = document.getElementById("frames");
const seconds = document.getElementById("seconds");

function refresh() {
    const duration = frames.valueAsNumber * seconds.valueAsNumber;
    document.getElementById("count").textContent = frames.value;
    document.getElementById("time").textContent = seconds.value + " s";
    document.getElementById("clock").textContent = String(duration);
    document.getElementById("meter").value = Math.min(duration, 240);
}

frames.addEventListener("input", refresh);
seconds.addEventListener("input", refresh);
refresh();
