# Plan: the project keys, save, overwrite and delete

Written 2026-12-02, after 0.8.0. A look at the panel's shortcuts as create, read, update and delete found three gaps
in the projects (docs/PLAN-projects.md P3): saving over a project never asks, an empty project can't be saved with the
load gesture as an empty snapshot can, and a project can be deleted only over USB. The owner asked for a plan for these
three. They are small changes to `core/ui.c` and `app/app.c`, with no new flash, no new state version and no change to
the project format.

## What there is now

| | Snapshots (SAVE + a white key) | Projects (SAVE + F#, G#, A#, C#) |
|---|---|---|
| Create | SAVE + key on an empty one | SAVE + EDIT + key |
| Read | SAVE + key | SAVE + key, with the tape stopped; `LOAD P2? AGAIN` over changed work |
| Update | SAVE + EDIT + key, no question | SAVE + EDIT + key, no question |
| Delete | none | the companion page's Delete, or `base/tools/fm1_companion.py rm` (both ask nothing on the FM-1) |

`proj_key` in `core/ui.c` takes the gesture; `h1_proj_take` hands the port a save (1) or a load (2), and
`h1_proj_done` gives the result back as a toast. `app/app.c` does the flash work: `proj_step` for saves and loads,
`app_file_delete` for the companion's delete (it zeroes the magic of every copy of the project, 4 bytes a slot).

## Owner decisions

Decided 2026-12-02: the owner took all four as recommended.

1. **Who gets asked before a save over a project.** Saving back to the project you loaded or last saved (the one
   you're working in) is the common case, and a question every time would get in the way. **Recommended:** ask
   `SAVE OVER P2? AGAIN` only when the project holds something and it isn't the one you're in; save at once
   otherwise. The other choice is to ask whenever the project holds something.
2. **The delete gesture.** It has to be hard to do by accident and easy to remember. **Recommended: SAVE + REC +
   the key**, then `DELETE P2? AGAIN` (the same keys within three seconds), since REC already means clear (hold REC
   clears a track). Press SAVE first: REC pressed with SAVE held does nothing else (no take, no clear, no CLEAR ALL).
   Other choices: SAVE + EDIT + the key held two seconds, or only from the companion page (then step 3 is just the
   README).
3. **Snapshots too.** **Recommended:** the same gesture empties a snapshot (SAVE + REC + a white key, `CLEAR SNAP 3?
   AGAIN`), so the two banks work alike. The overwrite question (step 1) stays projects-only: a snapshot is small and
   quick to set again.
4. **The release.** **Recommended:** 0.8.1, on its own, with the FM-1 checked as for 0.8.0. **Owner, 2026-12-03:**
   released with WIND as 0.9.0 instead, the FM-1 checked on CI's 0.9.0-test first.

## Steps

- [x] **K1. SAVE + key on an empty project saves** (`proj_key`, `core/ui.c`).
  - An empty project (`proj_have` bit clear) takes SAVE + key as a save: `SAVING P2`, then `P2 SAVED`, as SAVE +
    EDIT + key does now. A full one loads as before.
  - It saves while the tape plays, as SAVE + EDIT does, but not while a take goes in (`RECORDING`).
  - **Host tests:** `tests/projpanel.txt`: SAVE + G# on an empty P2 saves it (`proj.2`, the toast said); again, it
    loads P2 (the question first if the work changed); SAVE + EDIT + G# still saves.
- [x] **K2. A question before saving over another project** (decision 1).
  - `core/ui.c` keeps the project you're in: `proj_cur`, set when a save or a load of a project is done (`h1_proj_done`
    kinds 1 and 2), -1 at the start, after CLEAR ALL, and when that project is deleted. A computer writing a project
    (kind 3) doesn't change it.
  - SAVE + EDIT + key on a project that holds something and isn't `proj_cur`: `SAVE OVER P3? AGAIN`; the same keys
    within three seconds save, anything else keeps it, as the load's question does (`proj_ask`, a second field for
    the kind asked). On `proj_cur` or an empty project it saves at once.
  - HOME's top bar or the SAVE lights could show `proj_cur`; left out of this plan (the lights already show which
    projects hold something).
  - **Host tests:** `tests/projpanel.txt`: save P1, then SAVE + EDIT + F# saves at once; SAVE + EDIT + G# over a
    full P2 asks, and the next key played keeps P2 (its bytes unchanged, `proj_same`); asked and pressed again within
    three seconds, it saves; after three seconds it asks again. A load makes that project `proj_cur`.
  - Done (`0e5cf2a`): as planned, and the load's and the save's questions are told apart (`proj_ask_save`), so one
    never confirms the other. A computer writing the project you're in also leaves you in none (it no longer holds
    what plays). Tests: `tests/projpanel.txt` cases 13 to 15 (CLEAR ALL too), `tests/projfiles.py`.
- [x] **K3. Delete on the panel** (decisions 2 and 3).
  - `core/ui.c`: with SAVE held, REC pressed takes no tap and no hold (`btn_fired[H1_BTN_REC] = 3`). SAVE + REC +
    a project's key asks `DELETE P2? AGAIN`; again within three seconds, `h1_proj_take` gives a delete (kind 3). An
    empty project says `P2 EMPTY`.
  - `app/app.c`: a delete asked from the panel runs `app_file_delete` on the main loop, once no save of that project
    is waiting or under way (a save queued for it is dropped: the delete is the later ask). It may run while the tape
    plays: it writes 4 bytes a copy, as the companion's delete does. `h1_proj_done(4, p, ok)` gives `P2 DELETED` or
    `P2 NOT DELETED`, said by the screen reader.
  - A computer's write to that project under way (`fw`): the panel wins, as with a save (the write is given up).
  - Snapshots: SAVE + REC + a white key asks `CLEAR SNAP 3? AGAIN`, then posts `EV_SNAP_CLEAR`, which zeroes
    `st.snap[i]` (`used` 0) and marks the settings changed.
  - `core/h1.h`: kind 3 of `h1_proj_take` and kind 4 of `h1_proj_done` documented; the host commands of `app/app.c`
    (`proj rm N`) stay for the tests.
  - **Host tests:** `tests/projpanel.txt`: SAVE + REC + A# over a full P3 asks; again deletes it (`proj.3` -1, the
    toast said, the light out); a restart keeps it deleted; REC with SAVE held arms nothing and clears nothing (the
    tape's events unchanged, no CLEAR ALL?). `tests/projects.txt`: a delete while a save of the same project waits.
    A snapshot check in `tests/projpanel.txt`: SAVE + REC + a white key empties that snapshot only.
  - Done: as planned. REC pressed with SAVE held (or SAVE with REC held, before REC did anything) takes neither
    button's tap or hold, and the question asked survives it. The questions share one helper (`proj_answered`), each
    of its own kind, so none answers another. Tests: `tests/projpanel.txt` cases 16 to 20 (SAVE + REC held 3.3 s
    leaves the tape as it was; a save and then a delete of P4 asked together end with P4 deleted), `tests/projfiles.py`
    (a delete while a computer writes that project).
- [x] **K4. Docs.** README and CHANGELOG with 0.9.0; the site's hotkeys, FAQ and manual with 1.0.0.
  - README: the Projects section (empty projects save with SAVE + key, the question over another project, delete on
    the panel and on the companion page), the hotkey table's SAVE rows, and SAVE + REC.
  - The site's manual (`tools/build_site.py`), the CHANGELOG's next section, and PRODUCT.md if the shortcut list there
    changes.
- [x] **K5. On the FM-1.** With the owner's OK and the working tape saved to a free project first, as for 0.8.0:
  each gesture, its toast as the screen reader says it, the lights, a delete through a power cycle, and SAVE + REC
  doing nothing to the tape. PERF while a delete runs with the tape playing (LATE 0 expected: 4 bytes a copy).
  - Done 2026-12-03 on CI's 0.8.1-test (`08a3865`, image 563,688 B; FM-1_4122000801), no crash recorded. Only P3,
    empty before, was saved to and deleted; P1, P2 and P4 saw the questions only and stayed the same to the byte (the
    companion's `get` against a backup). The screen reader said each step:
    - SAVE + A# on the empty P3: `SAVING P3`, `P3 SAVED` (K1).
    - SAVE + REC held 3.3 s, then a key: nothing said, no take, the working tape the same notes per track (K3).
    - SAVE + EDIT + F#: `SAVE OVER P1? AGAIN`, a key kept it; SAVE + REC + F#: `DELETE P1? AGAIN`, a key kept it;
      SAVE + EDIT + A# (P3, the project in hand): saved at once (K2, K3).
    - Snapshots: SAVE + REC + each white key said `SNAP n EMPTY` but for snapshot 4 (`CLEAR SNAP 4? AGAIN`, kept); the
      empty snapshot 1 saved, then cleared (`SNAP 1 CLEARED`) and empty again.
    - P3 deleted with the tape playing: `DELETE P3? AGAIN`, `P3 DELETED`; PERF before and after 58% average, 66% peak,
      LATE 0; then `P3 EMPTY`.
    - Not done on the FM-1: a delete through a power cycle (the same `app_file_delete` as the companion's delete,
      kept through a restart in `tests/projects.txt` and on the FM-1 in P5).

## Costs

A few hundred bytes of code (`proj_key`'s two questions, the delete's ask, `EV_SNAP_CLEAR`) and a few bytes of RAM
(`proj_cur`, the asked kind). The image has 18 KB free (563,112 of 581,564 B) and SRAM 664 B past its 8 KB spare:
nothing here needs SRAM beyond a few bytes.

## Not in this plan

- Showing what a project holds (tempo, bars, engines) while SAVE is held: a larger screen change, worth its own plan.
- An undo for a load: the fifth slot is the spare that keeps saves power-safe, so it can't simply hold the work from
  before a load.
- A question before saving over a snapshot, and the other confirmations' wording (`TAP REC`, `TURN AGAIN`,
  `AGAIN`), left as they are.
