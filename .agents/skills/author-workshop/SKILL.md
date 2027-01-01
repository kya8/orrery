---
name: author-workshop
description: >-
  Design, author, review or maintain an interactive Orrery workshop.
  Use for curricula, exercises, examples, guides, hints, reference answers,
  checks, alternative implementations and technology runners. For requests
  to solve a lesson, use the learner commands.
---

# Orrery workshop author

Start at the repository root. Read the closest workshop's `workshop.json`
and `curriculum.md` alongside the [package format](references/format.md).
Use the requested language and reuse a suitable runner. Keep the course
self-contained after setup. Learners need no AI service.

## Design

Identify the audience, what they already know and what they should be
able to do independently by the end. Choose a project with results they
can see. Compare the observatory exposure meters in `qml` and `js-ts`.
The first teaches live bindings. The second separates a calculation from
its display. Pick activities that make the intended skill visible.

## Plan

Write `curriculum.md` as a durable teaching plan. Explain why the
sequence works. Under each `## <id>`, record the intended insight, a
likely misconception and an example that distinguishes the two. Include
enough reasoning for another author to revise the exercise later.

Map each lesson to one observable objective in `workshop.json`. Give it
a stable ID and an `activity` slug describing what the learner does.
Introduce each concept once and mark later practice with `reinforces`.
Keep lessons independently runnable even when the ideas build on one
another. Plan a capstone that combines earlier skills in a fresh task.

## Implement

Build one small interactive exercise at a time. Provide a runnable
example, checks and a clear way to observe the result. Choose completion
separately from the activity.

- `check` is the default. Write a reference solution and design a small
  edit. A starter may fail for an intended reason or already pass, as in
  a refactoring exercise. A passing starter still requires an edit.
- `confirm` suits prediction, exploration and reflection. Supply a
  working example and a concrete question learners can answer by running
  it. They confirm their own learning after comparing the results.

Check behavior on changed inputs and boundaries. In `js-ts` lesson
`budget`, nine 30-second exposures fill the meter but the clock must
still reach 270 seconds. A wrong answer that caps both readings exposes
the distinction. Report the failing input and what to reconsider.

For editable lessons, try a plausible wrong answer and a different valid
implementation. Save [variants](references/format.md#variants) that
demonstrate what the check accepts and rejects.
Test a particular technique only when the task explicitly teaches it.
Use injected events or clocks for timing. If varied inputs add coverage,
fix and report the seed and keep a small reproducible failing case.

## Explain

In `lesson.md`, invite a prediction, explain the idea with a different
small example, then state the task and how to see success. Write hints
in `hint.md` that progress from a question to a concrete next step.
Keep the answer available through the dedicated solution controls.
Use real workshop-qualified commands and Markdown lines under 80 columns.

For a new course, write two [guides](references/format.md#companion-guides).
Connect prior knowledge to the technology in one. Walk through a real
debugging session in the other. Give each a small experiment and links
to relevant lessons, demos and the other guide.

## Review

Run `./orrery <slug> review` to inspect the package without invoking a
runner. Read the code and checks before executing generated material.
Review the teaching separately. Work from the starter, task and first
hint. Can the intended audience predict a result, try one thing and
understand the feedback using only concepts introduced so far?

Trace each explanation against the program. Look for hidden prerequisites,
accidental spoilers and valid approaches the check rejects. Give a human
reviewer one concrete example per concern. Quote the relevant task line,
show the observed behavior and identify the reasoning step to evaluate.
For a self-assessed activity, what evidence helps the learner decide
whether their explanation was sound?

## Validate

After reviewing runner code, use `./orrery <slug> doctor` to inspect
tool versions, capabilities and missing dependencies. Follow the
[runner protocol](references/format.md#runner-protocol) for new runners.
Use `./orrery <slug> validate <id>` while iterating. Run the entire
workshop with every declared runner before finishing. On Windows use
`.\orrery.ps1`. Here is a sample session on macOS or Linux.

```sh
./orrery js-ts review
./orrery js-ts doctor
./orrery js-ts validate budget --json
./orrery js-ts -r node validate
./orrery js-ts -r bun validate
```

Inspect each variant's `matched` value and diagnostic. A rejected answer
should return `failed` with a teaching message. An `error` indicates a
problem with the setup, runner or package. Try examples, check guide
output with `--plain docs` and inspect navigation and wrapping in the TUI.
Use an isolated workspace for learner actions. Keep real learner copies
and progress untouched. Report what passed, what failed and any gaps.

## Maintain

Preserve lesson IDs and existing learner directories. When the sequence
changes, revisit concept order, curriculum entries, numbered references,
demos and guides. Turn a newly found misconception or rejected correct
answer into a regression case. Recheck the explanations and diagnostics
after changing a runner or dependency, then repeat validation.
