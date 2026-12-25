# Lab 3.1 — Why Global Data is needed

Importance: Level 1 — Must master. Status: next lesson.

Goal: explain why ordinary writable global variables are unsuitable before relocation, why persistent boot state needs explicitly reserved accessible memory, and how that state can be shared across functions. Connect to MiniBoot startup and the Phase 2 examination R1.

Study automatic object lifetime, explicit storage reservation versus initialization, pointer passing versus register-bound pointer. Use a focused prediction exercise and open-ended explanation; no duplicate hardware test. Actual teaching payload follows in Lab 3.2; register convention and target GD tracing follow in Labs 3.3–3.4.

Acceptance: independently explain the storage/lifetime/access distinction and why moving SP protects reserved GD from normal downward stack growth. Carry Phase 2 review items into relevant labs. See [Phase 2 notes](../phase02/NOTES.md).
