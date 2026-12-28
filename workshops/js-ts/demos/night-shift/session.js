class Session {
    static budget = 240;
    queue = [];
    elapsed = 0;
    captured = 0;
    last = "";

    // The form supplies a name and positive whole numbers.
    add(target, frames, seconds) {
        this.queue.push({ target, frames, seconds });
    }

    step() {
        const job = this.queue[0];
        if (!job) return;

        this.last = job.target;
        this.elapsed += job.seconds;
        this.captured += 1;
        if (--job.frames === 0) this.queue.shift();
    }

    get duration() {
        return this.queue.reduce((sum, job) => sum + job.frames * job.seconds, this.elapsed);
    }

    get fill() {
        return Math.min(1, this.duration / Session.budget);
    }
}

// Classic scripts work on file://. The Node checks require the same class.
if (typeof module !== "undefined") module.exports = Session;
