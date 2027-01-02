---
name: author-workshop
description: >-
  Design, author, review or maintain an interactive Orrery workshop.
  Use for curricula, exercises, examples, guides, hints, reference answers,
  checks, alternative implementations and technology runners. For requests
  to solve a lesson, use the learner commands.
---

# Orrery workshop author

Start at the repository root. Read the [authoring guide][guide] and the
closest workshop's `workshop.json` and `curriculum.md`. Use the requested
language and reuse a suitable runner. Keep learning self-contained after
setup. Learners need no AI service.

## Design the learning sequence

Identify the audience, what they already know and what they should be
able to do independently by the end. Choose a project with visible
results. Compare the observatory exposure meters in `qml` and `js-ts`.
The first teaches live bindings. The second separates a calculation
from its display.

Give each lesson one observable objective. In `curriculum.md`, explain
why the sequence works. For each lesson, record the intended insight,
a likely misconception and an example that distinguishes them. Decide
which concepts are new and which the learner will practice again.
Keep lessons independently runnable. Plan a capstone that combines
earlier skills in a fresh task.

## Build one activity at a time

Use the [scaffolding commands][scaffold] when a matching template exists.
Inspect `--dry-run --json` before writing files. Adapt the copied lesson,
objectives, concept map, teaching notes, code and checks together.
Otherwise follow the [package layout][layout] directly.

Choose the interaction before choosing [completion][completion].

- For `check`, design a meaningful edit with a reference solution.
  Repair exercises can start with an intended failure. Refactoring
  exercises can start with working code.
- For `confirm`, give learners a working example and a concrete question
  they can answer by comparing their prediction with the result.

Invite a prediction in `lesson.md`, explain the idea with a different
example, then state the task and how to see success. Progress from a
question to a concrete next step in `hint.md`. Keep complete answers
behind the solution controls.

For a new course, write two [guides][guides]. Connect prior knowledge to
the technology in one. Walk through a debugging session in the other.
Include small experiments and link relevant lessons, demos and guides.

## Design feedback

Check changed inputs and boundaries. In JS/TS lesson `budget`, nine
30-second exposures fill the meter but the clock must still reach 270
seconds. A wrong answer that caps both readings exposes the distinction.
Report the failing input and what to reconsider.

Try a plausible wrong answer and a different valid implementation.
Save [variants][variants] that demonstrate what the check accepts and
rejects. Require a specific technique only when the task teaches it.
Use injected events or clocks for timing. For varied inputs, fix and
report the seed and keep a small reproducible failing case.

## Review and maintain

Follow [review and validation][validate]. Inspect the generated code
and runner commands before executing them. Check new runners against
the [protocol][protocol]. Validate each declared runner and inspect
the diagnostic and `matched` value for each variant.

Work from the starter, task and first hint. Can the intended audience
predict a result, try one thing and understand the feedback using only
concepts introduced so far? Trace explanations against the program.
Check for hidden prerequisites, spoilers and rejected valid approaches.
For each concern, quote the relevant task line, show the observed
behavior and identify the reasoning step to evaluate.

Use an isolated workspace for learner actions. Check examples and guide
output with `./orrery <slug> --plain docs <guide>`. Inspect navigation
and wrapping in the terminal UI. Preserve learner copies and progress.

Keep lesson IDs and folders stable. When the sequence changes, revisit
concept order, curriculum entries, course maps, numbered references,
demos and guides. Recheck feedback after dependency or runner changes.
Report what passed, what failed and any verification gaps.

[guide]: ../../../docs/authoring.md
[scaffold]: ../../../docs/authoring.md#scaffolding
[layout]: ../../../docs/authoring.md#package-layout
[completion]: ../../../docs/authoring.md#completion
[guides]: ../../../docs/authoring.md#companion-guides
[variants]: ../../../docs/authoring.md#variants
[validate]: ../../../docs/authoring.md#review-and-validate
[protocol]: ../../../docs/authoring.md#runner-protocol
