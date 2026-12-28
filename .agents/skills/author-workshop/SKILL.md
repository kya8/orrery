---
name: author-workshop
description: >-
  Create, extend or validate an interactive programming workshop in this
  repository. Use when authoring a curriculum, companion guides, exercises,
  hints, reference answers, checks or a new technology runner. To solve
  a lesson, use the learner commands instead.
---

# Orrery workshop author

Start at the repository root. Inspect the closest existing package in
`workshops/` and its `workshop.json`. Use the same language as the requested
course. Keep each workshop self-contained after setup.

## Design the progression

Identify what the learner already knows and the project they want to build.
Give each lesson one observable goal, a plausible mistake and a check that
distinguishes it. Reuse a setting, with fresh inputs and independent starters
so a learner can jump ahead. Reserve a final exercise for combining skills.
For examples, compare the exposure meters in `qml` and `js-ts`.

## Write companion guides

For a new course, add two short, independent guides under `docs/`. Connect
the learner's prior knowledge to the new technology in one. In the other,
walk through a real debugging session using the workshop's tools. Give
readers a prediction to make and a result they can reproduce. Link to
relevant lessons, demos and the other guide without revealing the answers.
Keep shared launcher instructions in the root README.

Follow the [guide format](references/format.md#companion-guides). Link the
guides from the workshop README and mention `./orrery <slug> docs` and
the **i** shortcut. When extending a course, revisit affected examples.

## Build a lesson

1. Implement the smallest complete solution first. Drive it with a runnable
   example. Check behavior across changed inputs, boundaries and at least one
   misconception. Prefer deterministic clocks or injected events over sleeps.
2. Derive a meaningful starter by leaving a small edit. Confirm it fails for
   the teaching reason. A missing tool or an unrelated crash is a broken
   exercise. Keep checks and shared inputs identical across variants.
3. In `lesson.md`, invite a prediction, teach the concept with a different
   small example, then specify the task and a way to observe success.
   In `hint.md`, progress from a conceptual nudge to concrete guidance.
   Keep Markdown lines under 80 characters. Use workshop-qualified commands.
4. Register the lesson in `workshops/<slug>/workshop.json`. Use the existing
   runner whenever possible. See [the format](references/format.md) for the
   fields, file layout and process contract. Keep course-specific decisions
   out of the launcher.

## Verify the result

Use `./orrery <slug> validate NN` while iterating and omit the number for
the final pass. Repeat with each declared runner, for example
`./orrery js-ts -r bun validate`. On Windows use `.\orrery.ps1`. This checks
the solution, starter and any wrong answer in isolated build directories.
Inspect negative diagnostics and try another valid approach if a check might
accidentally require one particular implementation. Run the example or demo
to assess the learner experience. Report missing prerequisites and any checks
you could not perform. Leave learner copies and progress untouched.

Check the guide list with `./orrery <slug> --plain docs` and open each
guide by name. Check relative links, example output and terminal wrapping.
In the TUI, use **i**, **Enter** and **Esc** to check navigation.
