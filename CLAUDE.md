# Perkkari

Perkkari is a macOS Audio Unit instrument that plays simple pop percussion parts
in time with the song. It synthesizes every sound. PLAN.md is the full
specification. Read it before you start any phase.

## How to work
- Work on one phase at a time, in the order PLAN.md gives. Finish its
  "Done when" list before you move on.
- At every "Stop for listening", build the listening page, tell me where it is,
  and wait for my ratings.
- You cannot hear. Never claim that something sounds good. Report measurements
  and say what I should listen for.
- If a measurement and my ears disagree, my ears win. Update the recipe and the
  table in PLAN.md.
- Ask me before you change the plan, the plugin codes or the pattern format.

## Hard rules
- The plugin contains no audio recordings. A test fails the build if an audio
  file enters the plugin target.
- src/engine and src/dsp never include JUCE headers.
- The audio thread never allocates, locks, logs or reads files.
- All randomness comes from a hash of take, lane, bar, step and stroke.
- Every pattern and preset passes tools/lint/check_library.py.
- Read parameters from content/. Do not hard-code patterns, presets or recipes.

## Commands to create in Phase 0 and keep working
- make build      build the AU and install it
- make test       unit tests and the library checker
- make validate   auval and pluginval
- make listen     render sounds and build the listening page

## Working without a Mac
On Linux, make build and make test cover the shared code and the unit tests. The
Audio Unit itself is built, validated and packed into an installer by
.github/workflows/build.yml on a GitHub Mac. The repository is public, so Mac
minutes are free. Get the Linux tests green before you push. Never commit
reference recordings; /references/ is ignored by git.

## Interface text
Use sentence case and plain words. Name things by what the user gets.
