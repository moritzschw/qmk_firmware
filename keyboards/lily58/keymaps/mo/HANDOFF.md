# QMK / Lily58 `mo` handoff for t3-code

Prepared 2026-11-20; updated 2026-12-04 after item 9e. Read this first, then read [AGENTS.md](AGENTS.md) in full. That file is the detailed audit, stable issue register, ordered checklist, decisions, and historical verification record. This handoff is a continuation snapshot; inspect the live checkout before acting.

## Start here

The user wants to modernize and repair their personal QMK fork without breaking current behavior. Work **one focused fix at a time**: inspect the implementation, discuss and agree on the next small plan, implement when requested, verify it, document it, and stop before the next fix. Do not treat the backlog as authorization to implement everything.

Item 11 removes disabled controls. The last German symbol change was checklist **9e**, replacing the existing Lower-layer `KC_LPRN` / `KC_RPRN` with `DE_LPRN` / `DE_RPRN` for `(` / `)` on the prioritized German host layout. It is source-implemented and tested with native report checks; hardware acceptance is pending. The earlier Caps Word repairs (8a–8c) are also already implemented. No next keyboard fix has been agreed. Other symbols remain separate work; discuss the next small scope with the user.

The parent pull/rebase task is complete. Live inspection for 9a found unrelated changes to `TODO.md`; these were preserved.

## Paths, hardware, and agreed direction

- Parent workspace: `/home/moarch/stowdot`.
- QMK submodule: `/home/moarch/stowdot/Documents/kbd/qmk_firmware`.
- Personal keymap: `keyboards/lily58/keymaps/mo` within QMK. This is the user's intended keymap; do not substitute another Lily58 keymap.
- Exact target: `lily58/rev1`, keymap `mo`, `CONVERT_TO=helios`. Right-side master; Helios uses the RP2040 converter implementation. Two OLEDs configured at 270 degrees.
- German host layout and German QWERTZ come first. Linux, Windows, and macOS are eventual targets. Live device identity, installed firmware, saved EEPROM, and host behavior have not been read or verified.
- Preserve existing bindings, layer IDs, EEPROM interpretation, timing, custom icons, and useful features while repairing individual defects. Tapping term is 175 ms, quick-tap term 100 ms; one-shot timeout 5,000 ms with double-tap locking.
- Auto Shift and Autocorrect remain disabled. Their controls and indicators have been removed.
- Alternative layouts and ergonomic redesign are deferred. Dvorak currently duplicates QWERTY; do not describe it as a finished layout.
- Eventually update QMK on an isolated branch and move personal code to external userspace. Retain the custom key-lock callback patch while needed; the user chose this over an adapter reading undocumented core state. The upstream update is now source-integrated on `integration/lily58-mo-upstream`; see INTEGRATION.md. Userspace migration has not happened.
- No firmware was flashed or keyboard EEPROM reset. The user authorized the December 4 reviewed QMK commit and push to their own fork; see the submission section below. Do not flash, reset, or perform further pushes incidentally. Inspect and preserve all existing uncommitted work.

## Git state at handoff

Parent dotfiles repository:

- Branch `main`; the rebase completed successfully and no unmerged entries remain.
- HEAD `4d3252e` (`qmk wtf`), preceded by `59f9b8d` (`hyprsunset in waybar`) and `a801fb7` (`update nvim`).
- Last checked: two commits ahead of cached `origin/main`; nothing pushed. No fresh remote query was made for this handoff.
- The interrupted rebase had already replayed its commits; `git rebase --continue` finished it. Do not restart that rebase or redo its conflict resolution.

QMK submodule:

- Detached HEAD `a57eb19539968aab4b97f5c52c564920301e313c` (`update oneshot`). Parent gitlink already points there.
- Earlier custom commits: `6e1e0292bc` personal keymap and `77dd1106a3` key-lock callbacks.
- Before this handoff, three tracked files had uncommitted changes: `AGENTS.md`, `config.h`, and `keymap.c` in the `mo` directory. They contain the accumulated approved repairs, not disposable scratch work. This handoff adds `HANDOFF.md` and a documentation pointer.
- During rebase completion, the binary diff of all tracked QMK working-tree changes had SHA-256 `860459f1b421ddfe877765ca4a9b45bd956f0c100668e7a710e4e139a354583c` both before and after. This is historical preservation evidence; the new documentation changes alter that checksum.
- The audit's original clean checkout and cached remote references in AGENTS.md are historical, not today's checkout or verified current upstream.

Start any continuation with `git status` in both repositories and review the existing diff. Do not reset, checkout over changes, run `git submodule update`, or stash/commit them just to obtain a clean tree. No new code commit was made for the accumulated later fixes.

## Repairs already implemented

All items below still need their documented physical acceptance checks. An unchecked box in AGENTS.md does not mean the source repair is absent.

| Checklist / issues | Current behavior |
|---|---|
| 1 / INPUT-03 | One-shot On/Off uses QMK `oneshot_enable()` / `oneshot_disable()` and reads the actual state. This repair is already in commit `a57eb19539`. |
| 3 / INPUT-01 | `eeconfig_init_user()` selects persistent `_QWERTZ` (layer 2, mask 4) for fresh/reset EEPROM. Valid saved layouts survive normal boot. |
| 4 / INPUT-06, INPUT-07, OLED-02 | Every OLED update derives layout flags from the highest bit of QMK's default-layer mask, including on the secondary half. Removed the duplicate state global and incorrect default-layer callback. |
| 5 / INPUT-05 | Existing base selectors use `PDF(...)`, applying and persisting on release. QWERTY and the Dvorak placeholder are preserved as-is. |
| 6a / INPUT-08 | Startup one-shot indicator follows QMK's restored setting. Legacy custom EEPROM bit remains in place for compatibility and existing writes. |
| 7 + 6b / INPUT-09, INPUT-08 | Caps Word saves permission rather than active capitalization. On allows activation without starting it; Off stops and blocks it. Normal boot restores permission but ends capitalization; reset permits it but remains inactive. |
| 8a / INPUT-10 | `DE_DOT` continues Caps Word without adding Shift: `ABC.DEF`. Explicit colon retains its shifted output and terminates. |
| 8b / INPUT-10 | `DE_SS` continues without adding Shift: `AßB`, preserving lowercase `ß`. Do not expand to `SS` or substitute `ẞ`. |
| 8c / INPUT-10 | Explicit `DE_UNDS` continues without adding Shift: `A_B`. Its encoded Shift still produces `_`; no binding was added. |
| 9a / INPUT-02 | Lower's existing `@` position now uses `DE_AT` (AltGr+Q), replacing US `KC_AT` (Shift+2, German `"`). Other symbols are unchanged. |
| 9b / INPUT-02 | Lower's existing `#` position now uses `DE_HASH` (unshifted `KC_NUHS`), replacing US `KC_HASH` (Shift+3, German `§`). The earlier `@` repair and other positions are preserved. |
| 9c / INPUT-02 | Lower's existing `&` position now uses `DE_AMPR` (Shift+6), replacing `KC_AMPR` (Shift+7, German `/`). |
| 9d / INPUT-02 | Lower's existing `*` position now uses `DE_ASTR` (Shift+`KC_RBRC`), replacing `KC_ASTR` (Shift+8, German `(`). |
| 9e / INPUT-02 | Lower's parentheses now use `DE_LPRN` / `DE_RPRN` (Shift+8/9), replacing Shift+9/0 (German `)` / `=`). |

Caps Word implementation details worth preserving:

- `BOTH_SHIFTS_TURNS_ON_CAPS_WORD` was removed from config; `CAPS_WORD_INVERT_ON_SHIFT` remains.
- The user handler gates activation using saved permission and regular plus one-shot modifiers equaling exactly both Shifts. Native toggle events pass to QMK only when permitted and bypass that gesture check.
- Ordinary Backspace falls through to the gesture check; the existing Shift+Backspace-to-Delete interception remains for separate review.
- OLED permission and active capitalization flags remain distinct.
- `DE_SS == KC_MINS`; Shift would make `?`. Item 8b moved this basic keycode out of the shifted group into an explicit unshifted `DE_SS` case.
- Explicit `DE_QUES == KC_UNDS` still continues through the existing case. Do not remove that case as an assumed German underscore cleanup.
- `DE_MINS == KC_SLSH` still receives Shift during Caps Word, producing German underscore and continuing capitalization. This was tested and retained.
- Explicit `DE_UNDS == S(DE_MINS)` now continues via its own callback case; QMK retains its encoded Shift. It differs from `KC_UNDS`. There is no direct `DE_UNDS` binding in the current keymap.

## Open work and deliberate deferrals

Keep the 36 issue IDs in AGENTS.md stable; do not renumber them or create duplicate IDs. Its 24-step checklist remains the ordering reference. Split grouped items into one concrete fix before implementation.

- **INPUT-04 is explicitly deferred by the user.** Automatic OS handling misuses `tap_code16(CG_SWAP/CG_NORM)` and the macOS/iOS branch falls through. The user also reported a single intermittent lowercase `z` immediately on connection without a press. Likely source cause: `CG_NORM` (`0x701C`) truncates to HID `KC_Y`, yielding German `z`. This matches the symptom but has not been reproduced on hardware. Keep it recorded together with OS adaptation; do not fix it opportunistically.
- INPUT-10: source repairs for period, sharp S, and explicit underscore are implemented. Hardware acceptance remains pending. Preserve question-mark continuation, colon termination, and hyphen conversion.
- INPUT-02: `@`, `#`, `&`, `*`, and `(`/`)` are source-repaired in 9a–9e, with hardware acceptance pending. The symbol layer still mixes German aliases and US symbols; audit and repair the remaining symbols one agreed scope at a time.
- INPUT-08 / INPUT-11: item 11 is source-implemented. Verify Fn and OLED behavior on hardware.
- INPUT-12: verify Shift+Backspace with regular, weak, and one-shot modifiers and both release orders before changing it.
- LOCK-01–04: multi-key lock status, missing callback declarations/documentation, one-shot modifier translation, and latent cancellation semantics. Preserve the callback extension; distinguish inherited defects from local patch defects. Cancellation has no observed call sites and needs a contract before repair.
- OLED-01: OLED-disabled build fails; behavior callbacks/state are coupled to display compilation. OLED-02's layout-state repair is already implemented with checklist 4; do not duplicate it.
- OLED-03–11: feedback timing, macro playback indicator semantics, double brightness adjustment, off/wake policy, renderer declaration mismatch, overflow/layout, animation policy, privacy history lifecycle, German key history. Handle individually; several need user design decisions or hardware checks.
- MAINT-01–05: real license attribution, personal-target CI, durable custom tests, placeholder leader help, unused/unfinished configuration.
- HOST-01–03: German macOS punctuation/Option and shortcuts, desktop lock action, programmable/media/system actions need host verification.
- Later: isolated upstream modernization retaining required callbacks; external userspace migration; separate OLED presentation and ergonomic work. Alternative layouts remain deferred.

## Verification and artifacts

Run from the QMK root:

```sh
qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios
make test:basic test:caps_word
git diff --check
```

Latest recorded result after 9e: Helios build passed; 61 basic tests passed, with 5 existing layer tests skipped. All 31 custom review checks passed, including all six repaired symbols and the prior callbacks. The original parentheses bindings failed exactly the two new checks. The 47 standard Caps Word tests were freshly rerun and passed. Known linker warning: serial compilation of two LTO jobs. Standard suites use QMK's own test setup; they do not by themselves test this custom keymap.

`lily58_rev1_mo_helios.uf2` exists at the QMK root, size 108,032 bytes. It was rebuilt after 9e; the new candidate checksum is:

```text
f45d74ef8a44fa329c4c596fd4bc13e45cc3e1efa49918ba1a90c2a9c4fc29bd
```

That is a source candidate, not a verified copy of installed firmware. Do not assume a future build has the same hash.

A temporary custom QMK native target previously passed **18 tests** using extracted actual keymap callbacks, real QMK Caps Word, report/modifier handling, matrix fixtures, timers, EEPROM emulation, and tap dances. Unrelated display/private controls and disabled-feature setters were stubbed. Coverage:

- Permission On/Off persistence and activation gating, exact modifier masks including one-shot Shift and Backspace, native toggle delegation.
- Startup with either permission value inactive; reset enabled but inactive.
- Uppercase output, Shift inversion, termination, timeout, real Shift tap dances enabled/disabled.
- Exact `ABC.DEF` reports, colon termination, inactive period with either permission.
- Exact `AßB` reports, explicit `?` continuation, inactive `ß` with either permission, retained German hyphen-to-underscore behavior.

Negative checks detected the original bugs: before the period fix, 13 passed/1 failed; before the sharp-S fix, 17 passed/1 failed. Earlier repairs also had temporary focused harnesses, detailed in AGENTS.md.

**The temporary harness is no longer present.** Checked at handoff: `/tmp/lily58-caps-word-check.py`, `/tmp/lily58-caps-word-custom.log`, and `/tmp/lily58-caps-word-native.log` are absent. These were never added as repository tests. Recreate relevant tests or propose a durable target if needed; do not claim those old runs were freshly reproduced. Those historical 18 tests were not rerun for 8c. A fresh focused target passed 14 checks for active/inactive underscore, hyphen, period, sharp S, question mark, colon, and space. Before the patch, 13 passed and explicit underscore continuation failed. The extracted actual callback ran against QMK's real Caps Word engine with Shift inversion and matrix/report fixtures; custom permission/startup/tap-dance callbacks were not included. The target was historically preserved temporarily at `/tmp/mo-underscore-native-target`, with before/after/build/suite logs at `/tmp/mo-underscore-{before,after,build,suites}.log`. It was removed from the repository; no durable test target was added. See item 8c in AGENTS.md for rerun instructions.

Historically, the 9a native target was preserved temporarily at `/tmp/mo-at-native-target`, with logs `/tmp/mo-at-{before,after,build,basic}.log`. It extracts the actual Lower `@` entry, holds layer 6, verifies right Alt+Q, checks modifier release, and verifies an ordinary letter after leaving Lower. It uses real QMK core processing, not the full custom keymap callbacks or host character translation. No durable repository test was added. See AGENTS.md item 9a for rerun instructions.

Historically, the 9b target was preserved temporarily at `/tmp/mo-hash-native-target`, with logs `/tmp/mo-hash-{before,after,build,basic}.log`. It extracts the actual Lower `#` binding, verifies unshifted `KC_NUHS`, modifier release, and normal typing after leaving Lower. See AGENTS.md item 9b for rerun instructions.

On December 3, the temporary 8c, 9a, and 9b targets above were absent. Recreate them if needed; those runs remain historical. The new 9c target is temporarily available at `/tmp/mo-ampersand-native-target`, with logs `/tmp/mo-ampersand-{before,after,build,basic}.log`. It extracts Lower's actual `&` binding, verifies Shift+6, modifier release, and normal typing after leaving Lower. See AGENTS.md item 9c for rerun instructions.

The 9d target is temporarily available at `/tmp/mo-asterisk-native-target`, with logs `/tmp/mo-asterisk-{before,after,build,basic}.log`. It extracts Lower's actual `*` binding, verifies Shift+`KC_RBRC`, modifier release, and normal typing after leaving Lower. See AGENTS.md item 9d for rerun instructions.

Known historical checks still failing: `qmk compile ... -e OLED_ENABLE=no` (renderer references OLED APIs) and `qmk lint -kb lily58/rev1 -km mo` (missing license headers). Do not broaden a small fix to repair these incidentally.

Physical acceptance remains open for all recent changes: German typing and symbols, permission/activation/reconnect, persistent layout selection, primary/secondary OLED agreement, modifier/tap-dance interactions, key lock, macros, leader, privacy, brightness/off/wake, and each supported host. Installed firmware and EEPROM contents remain unknown. Do not mark hardware acceptance complete from a build or native simulation.

## Suggested next conversation

1. Read this file and AGENTS.md, inspect both Git states and current callbacks.
2. Confirm that Caps Word items 8a–8c and Lower `@`/`#`/`&`/`*`/parentheses items 9a–9e are source-implemented; hardware acceptance is pending. No next fix is selected.
3. Discuss one next small scope from the ordered checklist; do not infer implementation approval from the backlog. INPUT-04 and unsolicited startup `z` remain deferred.
4. Once one fix is agreed and implementation requested, make only that change, verify meaningful regressions, and update the audit and this handoff. Keep source validation separate from physical acceptance. Explicit `DE_UNDS` hardware testing needs a separately agreed input method because no direct binding was added.

## Prompt to paste into t3-code

> Continue my QMK/Lily58 modernization work in `/home/moarch/stowdot-keyboard`. First read `Documents/kbd/qmk_firmware/keyboards/lily58/keymaps/mo/HANDOFF.md` and the adjacent `AGENTS.md`, then inspect the live Git state and existing uncommitted changes. Use `lily58/rev1`, keymap `mo`, `CONVERT_TO=helios`. We work one fix at a time: inspect, plan together, implement when requested, verify, document, and stop. Period, sharp-S, and explicit underscore Caps Word fixes, plus the Lower `@`, `#`, `&`, `*`, and parentheses mappings, are already implemented; hardware acceptance is pending. No next fix has been selected. Help me plan the next small step. Keep OS adaptation and the unsolicited startup `z` deferred. Preserve all existing work; do not flash, reset EEPROM, update submodules, push, or do a broad modernization pass as part of this continuation.

## December 4 source validation review

Firmware source remains at item 9d; the proposed parentheses item 9e was not
implemented. Fresh explicit Helios build passed with the same candidate checksum;
61 basic tests and 47 standard Caps Word tests passed, with 5 existing basic skips.
A recreated custom target passed 29 checks of actual extracted callbacks, settings,
German punctuation/symbols, persistence and tap dances. Restoring the old punctuation
callback and four symbol entries produced 7 relevant failures; restoring current
code returned all 29 to passing. Unrelated display/private operations and disabled
feature setters were stubbed; hardware, full display/macro/OS/split behavior were
not validated. No production code change, flashing, EEPROM reset, staging, commit
or push occurred. QMK remains detached; prepare a named branch before committing.

Target: `/tmp/mo-review-native-target`; logs `/tmp/mo-review-{build,suites,custom,negative}.log`.
The target contains extracted snapshots, not a durable repository regression suite.
The parent keyboard component review at `docs/components/keyboard/review-2026-12-04.md`
records scope, preservation evidence and submission/hardware limits. Read it alongside
this file; hardware acceptance remains pending and deferred issues remain open.

## December 4 item 9e review and authorized submission

This section supersedes earlier continuation Git snapshots and no-push statements.
The planned parentheses fix is now implemented and source-reviewed. All 31 custom
native checks passed, along with 61 basic and 47 standard Caps Word tests (5 existing
skips), explicit Helios build, preservation review and whitespace checks. Native
stubs and hardware limitations are the same as the December 4 review above.
Temporary target: `/tmp/mo-parentheses-review-native-target`; logs
`/tmp/mo-parentheses-{before,after,build,suites}.log`. These extracted snapshots are
not a durable regression suite. No next keyboard fix is selected.

The user authorized committing all accumulated reviewed QMK repairs and audit/handoff
on `fix/lily58-mo-german-input`, then pushing that branch to their own fork at
`ssh://git@github.com/moritzschw/qmk_firmware`. This preserves local commit
`a57eb19539`; fork master is left unchanged. Check live branch/upstream/status for
final submission identity. The parent repository's changed gitlink and keyboard
records remain uncommitted with other unrelated work. Hardware acceptance remains
pending; no firmware flash or EEPROM reset is authorized by this submission.

## December 4 upstream integration — current continuation

This section supersedes earlier branch/revision snapshots. The active branch is
`integration/lily58-mo-upstream`: fork master `2b499d0e5c` and QMK `261e936c14` are
merged with the repair branch. Both merges were conflict-free. Personal firmware
files are unchanged from `84b4c49ce5`, and the custom key-lock callbacks remain.
The original repair branch remains available. Read [INTEGRATION.md](INTEGRATION.md)
for dependency revisions, tests, candidate checksum and acceptance boundaries.

Fresh Helios build passed; 61 basic tests (5 existing skips), 47 Caps Word tests,
9 tap-dance tests and all 35 custom checks passed. The previous temporary harness
was gone; its replacement is retained under `tests/lily58_mo` with a generator for
current-source fixtures. Negative control failed 9 original punctuation/symbol
cases as expected. Source integration is complete; physical USB, split/display,
host translation and reconnect acceptance remain pending. Upstream's full-bitmap
cancel fix is included; other key-lock findings remain separate. OS adaptation and
startup `z` stay deferred. No flashing or EEPROM reset; no next input fix selected.

The user authorized publishing the validated integration branch to their own fork.
Check live Git branch/upstream/status for final commit and push identity. The
parent gitlink/keyboard records remain a separate submission; preserve all other
parent work. No changes were made to fork master or the original repair branch.

## December 6 OLED-disabled build repair

Item 16 / OLED-01 on the integration branch: render.c is selected only
with OLED enabled; behavior callbacks/shared state stay compiled in both modes.
OLED-only initialization/rendering and display API calls are guarded. Display
controls are no-ops when OLED is absent. OLED-enabled source behavior is preserved.
Both Helios builds pass. Native checks pass: 37 custom, 61 basic (5 existing skips),
47 Caps Word and 9 tap-dance. Durable tests now cover the actual layer callback,
both tri-layer combinations and display-control no-ops without OLED.

Logs: `/tmp/mo-oled-{before,off,on,tests}.log`. The output at the QMK root is the
normal OLED-enabled candidate; the no-OLED candidate is `/tmp/mo-oled-disabled.uf2`.
Hardware remains unavailable; acceptance is pending. No flash or EEPROM reset.
Earlier integration documents describe the committed baseline, before this fix.
No next fix is selected. OS adaptation and startup z remain deferred.

## Item 11 on feat/lily58-mo

The four Auto Shift and Autocorrect toggles plus Auto Shift timing and report
keys now use KC_NO. All 51 other Fn positions retain their bindings. Removed
indicator rendering and synthetic taps. Existing EEPROM bits are preserved
when saving active settings. Reset retains the original defaults.

Both Helios builds passed with and without OLED. Native tests passed for
Lily58 (39), basic (61 with five existing skips), Caps Word (47) and tap
dance (9). Hardware acceptance remains pending. Check the seven inert keys,
neighboring controls and OLED after restart. No flash or EEPROM reset performed.
