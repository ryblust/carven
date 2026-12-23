# Compare two versions of a running example

**Status** · Exploration

## Summary

Let a learner edit a movement rule, pause a running example and find the
first input for which the two versions disagree. Build on the
[Playground host](../website/src/playground/README.md) and its existing
pricing and scene examples.

## Design

Start with a trajectory. A Carven function returns a bounded set of samples
when its parameters change. The browser interpolates those samples, draws
the scene and owns playback, pause and reduced motion preferences. Preserve
the phase when the formula changes.

For a moving object, let the host own the state and input queue. A Carven
step receives the current state and input and returns the next state.
Advance on a fixed logical clock with one request in flight. Measure batches
of steps against single calls. Drawing frames can run independently.

Prepare an edit in a separate session. Validate the entry signature, state
shape and first result before switching at a step boundary. Ignore results
from superseded edits. A failed edit leaves the last working version available.
Release old sessions and bound memory, execution and message sizes.

## Validation

1. Start two sessions with fixed sources, SDK, initial state, time step and
   events. Supply identical recorded time, randomness and host responses.
2. Compare state, results and failures at each logical step. Pause together,
   advance one step or jump to the first difference. Show the input and
   the two source locations.
3. Replay the differing step from the same prior state. Let the author pick
   the intended result and export a small regression test.
4. Switch rapidly, submit invalid edits, exhaust the budget and close the
   page. Check that late replies cannot change the active version and that
   workers release their resources.

In a two-session bounce experiment both versions started at height 180 with
zero velocity. Step 13 first differed. For the same input `(24, -24, 0)`
they returned `(0, 36)` and `(0, 20)`. Use that step to check the comparison
independently of rendering speed. Require a useful second example before
generalizing the scene components.
