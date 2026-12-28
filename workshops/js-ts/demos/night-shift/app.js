const element = id => document.getElementById(id);
const form = element("job");
const frame_count = element("frames");
const seconds = element("seconds");
let session;
let timer = null;

function preview() {
    element("count").value = frame_count.value;
    element("time").value = `${seconds.value} s`;
    const duration = frame_count.valueAsNumber * seconds.valueAsNumber;
    element("add").textContent = `Add to queue  +${duration} s`;
}

function render_job({ target, frames, seconds }, index) {
    const row = element("row").content.firstElementChild.cloneNode(true);
    row.querySelector("strong").textContent = target;
    row.querySelector(".duration").textContent = `${frames} × ${seconds} s`;
    const dots = row.querySelector(".dots");
    for (let i = 0; i < frames; ++i) dots.append(document.createElement("span"));

    const remove = row.querySelector("button");
    remove.setAttribute("aria-label", `Remove job ${index + 1}, ${target}`);
    remove.addEventListener("click", () => {
        session.queue.splice(index, 1);
        render();
    });
    return row;
}

function render() {
    const { queue, captured, elapsed, last, duration, fill } = session;
    const next = queue[0];
    if (!next) pause();

    element("status").textContent = next
        ? `${timer ? "Capturing" : "Up next"} · ${next.target} · ${next.seconds} s`
        : "Idle · Queue empty";
    for (const star of document.querySelectorAll(".star")) {
        star.classList.toggle("next", star.dataset.target === next?.target);
    }

    element("total").textContent = `${duration} s`;
    element("limit").textContent = `${Session.budget} s`;
    element("planned").style.width = `${fill * 100}%`;
    element("elapsed").style.width = `${Math.min(1, elapsed / Session.budget) * 100}%`;
    element("captured").textContent = `${elapsed} s captured`;
    element("remaining").textContent = `${duration - elapsed} s queued`;
    const balance = Session.budget - duration;
    element("balance").classList.toggle("over", balance < 0);
    element("balance").textContent = balance < 0 ? `${-balance} s over` : `${balance} s free`;

    element("queue").replaceChildren(...queue.map(render_job));
    element("log").textContent = captured
        ? `Last frame · ${last}   /   Captured · ${captured}`
        : "Take one frame with Step or run the queue with Auto.";
    element("auto").textContent = timer ? "Pause" : "Auto";
    element("auto").disabled = !next;
    element("step").disabled = !next || timer !== null;
}

function pause() {
    clearInterval(timer);
    timer = null;
}

function capture_frame() {
    session.step();
    render();
}

function reset_session() {
    pause();
    session = new Session();
    session.add("Vega", 3, 20);
    session.add("Rigel", 2, 30);
    form.reset();
    preview();
    render();
}

form.addEventListener("input", preview);
form.addEventListener("submit", event => {
    event.preventDefault();
    session.add(element("target").value, frame_count.valueAsNumber, seconds.valueAsNumber);
    render();
});
element("reset").addEventListener("click", reset_session);
element("step").addEventListener("click", capture_frame);
element("auto").addEventListener("click", () => {
    if (timer) pause();
    else timer = setInterval(capture_frame, 1000);
    render();
});
reset_session();
