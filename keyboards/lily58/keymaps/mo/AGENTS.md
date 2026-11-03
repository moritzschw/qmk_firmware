# Lily58 `mo`: agent context and modernization audit

## Goals and agreed decisions

This document tracks modernization of the personal `mo` keymap for one Lily58 keyboard.

- Build target: `lily58/rev1`, keymap `mo`, `CONVERT_TO=helios`.
- Prioritize reliable German QWERTZ with the computer configured for German.
- Support Linux, Windows, and macOS. Use automatic OS adaptation with a manual override.
- Preserve existing bindings and timing initially. Develop ergonomic experiments separately.
- Improve OLED clarity while retaining useful custom icons and styling.
- Keep Auto Shift and Autocorrect disabled; hide their inactive controls.
- Defer additional layouts, including QWERTY and both Dvorak variants.
- Prefer external userspace for personal code, retaining a minimal QMK fork while core changes remain necessary.
- Work on one focused item at a time: implement it, verify it, update this document, and then select the next item.

The active item is INPUT-03: repair the one-shot On/Off controls on the existing firmware baseline. Startup restoration and all other repairs remain separate items. The ordered checklist below replaces the earlier plan to update QMK before repairing behavior. Do not implement subsequent items as part of the current change.

This file is scoped to the `mo` directory. Agents working on the associated core patch should explicitly read it.

## Repository, hardware, and verification baseline

Audit date: 2026-10-27.

| Item | Observed state |
|---|---|
| Repository | `Documents/kbd/qmk_firmware`, a submodule of the dotfiles repository |
| Fork | `moritzschw/qmk_firmware` |
| Checkout | Detached HEAD at `6e1e0292bcc50d451d37c9e08453c5b9bb050611` |
| Custom commits | `77dd1106a3`: key-lock callbacks; `6e1e0292bc`: personal keymap |
| Cached remote | `origin/master` at `2b499d0e5cbff39da7db0f58137be36af31ef055`, dated 2026-04-27 |
| QMK CLI | `1.2.0` |
| ARM compiler | `arm-none-eabi-gcc`, Arch version `16.2.0` |
| Firmware configuration | Lily58/rev1 converted to Helios/RP2040; right-side master |
| Display configuration | Two OLEDs, rotation 270 degrees, default 128x32 geometry before rotation |
| Host configuration | Hyprland configuration specifies `de`, empty variant and options |
| Working tree | Clean at the end of the analysis, before adding this document |

The cached remote is historical information, not a verified current remote head. No fetch, update, or flashing was performed during the audit.

The Helios converter redirects to QMK's `rp2040_ce` implementation and selects RP2040, `QMK_PM2040`, and the RP2040 bootloader. The original AVR processor entry in Lily58/rev1 metadata is overridden by this conversion.

Hardware identity, installed firmware, EEPROM contents, physical screen geometry, and real host behavior have not been read from the keyboard. The host configuration is evidence from configuration files, not a live query of the compositor.

The shell helpers select the same target: `kbdcd` enters the firmware checkout, `kbdbuild` runs `qmk compile -e CONVERT_TO=helios`, and `kbdec` opens this keymap. The QMK CLI configuration supplies `keyboard = lily58/rev1` and `keymap = mo`. Prefer the explicit build command below for reproducibility. The home-directory firmware path resolves to this dotfiles submodule.

### Commands and results

```sh
qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios
```

**Passed**, including a repeat after the OLED-disabled check. The linker reports serial compilation of two LTO translation jobs.

```sh
qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios -e OLED_ENABLE=no
```

**Failed** in `render.c`: OLED functions are referenced despite OLED support being disabled.

```sh
qmk lint -kb lily58/rev1 -km mo
```

**Failed**: missing license headers in `keymap.c` and `render.c`.

Generated artifact:

- Name: `lily58_rev1_mo_helios.uf2`
- Size: 108,032 bytes
- SHA-256: `980d16e7a0730af740a6f65d43eaf387dcf401582a47f59b7386bc0a30fe3882`

This artifact is a reproducible source baseline, not a verified copy of the installed firmware. It remains in the ignored build-output location; no dedicated rollback archive has been created. Future rebuilds must record their own checksum rather than assuming it will remain identical across environments.

Submodules matched the checked-out revision. Their exact revisions are recoverable from that commit's gitlinks:

| Submodule | Audited revision |
|---|---|
| `lib/chibios` | `8bd61b804303f1614d574546c2dd735eeabb09f5` |
| `lib/chibios-contrib` | `3ac181e4ca5cafddaf8b472baa1d09c2b24c77b6` |
| `lib/googletest` | `e2239ee6043f73722e7aa812a459f54a28552929` |
| `lib/lufa` | `549b97320d515bfca2f95c145a67bd13be968faa` |
| `lib/lvgl` | `e19410f8f8a256609da72cff549598e0df6fa4cf` |
| `lib/pico-sdk` | `d0c5cac430cc955b65efa0e899748853d9a80928` |
| `lib/printf` | `c2e3b4e10d281e7f0f694d3ecbd9f320977288cc` |
| `lib/vusb` | `819dbc1e5d5926b17e27e00ca6d3d2988adae04e` |

## Current feature inventory

Before adding this document, the custom keymap contained 2,188 lines across five files:

| File | Responsibility |
|---|---|
| `keymap.c` | Layers, callbacks, custom controls, settings, macros, display orchestration |
| `render.c` | Icons, status presentation, animation, temporary display feedback |
| `myfont.c` | Custom font: 1,344 bytes, 224 six-byte glyphs |
| `config.h` | Timing, split synchronization, leader, OLED, Caps Word configuration |
| `rules.mk` | Feature selection and renderer compilation |

### Layers

| ID | Layer | Existing purpose and access |
|---|---|---|
| 0 | `_DVORAK` | Placeholder containing the QWERTY mapping |
| 1 | `_QWERTY` | US-oriented alternative base |
| 2 | `_QWERTZ` | German base |
| 3 | `_BOTTOM` | Toggle: navigation and numpad |
| 4 | `_TOP` | Toggle: mostly empty mouse-layer placeholder |
| 5 | `_FN` | Bottom + Top: settings, display controls, base selection |
| 6 | `_LOWER` | Held thumb key: symbols, numbers, terminal copy/paste |
| 7 | `_RAISE` | Held thumb key: F1-F20, navigation, programmable buttons |
| 8 | `_ADJUST` | Lower + Raise: media, macros, system controls, key lock |

Bottom and Top toggles are initially reachable through Adjust. Higher layer indices take precedence, so active Lower/Raise/Adjust layers can mask Fn while entering or leaving the toggle combination. Verify these transitions on hardware before changing them.

### Typing and modifiers

- One-shot left Ctrl, left Alt, and right Alt.
- Double tapping a one-shot modifier enables its locked state.
- One-shot timeout: 5,000 ms.
- Shift tap dances: single Shift, double Caps Lock.
- QWERTZ ae-umlaut/right-Ctrl mod-tap: `RCTL_T(DE_ADIA)`.
- Tapping term: 175 ms; quick-tap term: 100 ms.
- Custom Shift+Backspace handling sends Delete.
- Both shifts activate Caps Word; Shift inversion is enabled.
- Repeat and alternate-repeat use QMK behavior without a custom repeat policy.

### Macros and feature controls

- Two RAM-based dynamic macro slots; no persistence across power loss.
- Record and playback controls are on Adjust.
- There is no dedicated stop key, but pressing either recording key again stops recording in this QMK revision.
- Leader waits indefinitely for its first key, then uses a 250 ms timeout with per-key timing and strict keycode processing.
- Leader actions: `P` toggles privacy, `I` types the personal name, `M` types the personal identifier, `L` enters privacy and sends the desktop-lock shortcut, `H` types placeholder help.
- Text macros use the German send-string lookup table.
- Programmable buttons PB1-PB9 are assigned; host-side actions are not established by the firmware audit.
- Media, volume, brightness, calculator, power, sleep, wake, bootloader, and reboot controls are assigned.

### OLED and settings

- Primary display: layer feedback, feature/macro status, one-shot status, host information, WPM, and optional key history.
- Secondary display: layout, modifiers/lock LEDs, WPM when idle, and animation.
- Privacy mode starts enabled and suppresses key-history collection/display.
- Brightness and on/off controls exist.
- User EEPROM stores four booleans: Caps Word, one-shot, Autocorrect, Auto Shift. Reset values are true, true, false, false respectively.
- QMK also stores some related configuration independently.
- OLED fade-out is enabled with interval 12. Default driver settings supply the timeout and update interval unless overridden elsewhere.

Compiled features include OLED, WPM, tap dance, dynamic macros, leader, repeat, send string, key lock, Caps Word, OS detection, and programmable buttons.

Mouse keys, Auto Shift, Autocorrect, VIA, Vial, lighting, audio, console, NKRO, and Bootmagic are disabled.

## Findings and open issues

Status vocabulary:

- **Confirmed:** established by source inspection or an executed check.
- **Needs hardware:** plausible behavior requiring keyboard/host verification.
- **Design:** an intended behavior or maintenance choice still to specify.
- **Implemented; hardware pending:** the source change is present, but keyboard-level acceptance checks remain outstanding.
- Priorities are relative repair order, not claims of security severity.

All issue IDs below were open at document creation. Current implementation status is recorded in the table and progress notes. Confirmation of a defect does not mean it has been repaired.

### Input, configuration, and layers

| ID | Priority/status | Finding and evidence |
|---|---|---|
| INPUT-01 | High / Confirmed | Fresh/reset EEPROM selects layer 0. In this keymap that is the Dvorak placeholder containing QWERTY, rather than QWERTZ. Existing device EEPROM remains unknown. |
| INPUT-02 | High / Confirmed | Lower mixes German aliases with US-oriented symbols. For example, `KC_AT` means Shift+2, not German AltGr+Q. Audit the complete symbol layer against the German-host contract. |
| INPUT-03 | High / Implemented; hardware pending | Originally `setOneShot()` called `tap_code16(OS_ON/OS_OFF)`, which could emit keypad 2/3 without changing configuration. It now uses `oneshot_enable()` / `oneshot_disable()` and reads `is_oneshot_enabled()` for the indicator. See the progress notes for verification. |
| INPUT-04 | High / Confirmed | OS adaptation calls `tap_code16(CG_SWAP/CG_NORM)`. These truncate to basic X/Y HID keycodes instead of applying Ctrl/GUI configuration. macOS/iOS also falls through into the normal branch. German-host output depends on its layout and modifier state. |
| INPUT-05 | Medium / Confirmed | Base-selection controls named `PERM_*` use `DF()`. They change the runtime default layer without persisting the selection. |
| INPUT-06 | Medium / Confirmed | `default_layer_state_set_user()` compares masks with layer indices. QWERTZ mask 4 is compared with index 2; QWERTY mask 2 can be identified as QWERTZ. |
| INPUT-07 | Medium / Confirmed | A tentative `default_layer_state` definition duplicates QMK-owned global state, and the callback writes it directly. Remove that ownership ambiguity during refactoring. |
| INPUT-08 | High / Confirmed | Boot initialization restores display booleans from user EEPROM without applying their corresponding runtime state. One-shot configuration additionally exists in QMK's own EEPROM state. |
| INPUT-09 | Medium / Confirmed | Caps Word controls activate/deactivate the current word; the saved `capsword_enabled` flag does not gate later activation through both shifts. Reset initialization activates Caps Word immediately. |
| INPUT-10 | Medium / Confirmed | Caps Word's German handling needs correction: `DE_DOT` is in the shift-applied group, so a period becomes a colon while Caps Word is active. |
| INPUT-11 | Medium / Confirmed | Auto Shift and Autocorrect controls remain reachable although both features are compiled out. Their setters also misuse synthetic configuration-key taps. |
| INPUT-12 | Medium / Needs hardware | Shift+Backspace reads regular modifiers only and manually registers Delete while restoring Shift. Verify held, weak, and one-shot Shift plus both release orders before replacing it. |
| INPUT-13 | Later / Confirmed | QWERTY assumes US-oriented keycodes; Dvorak duplicates QWERTY. Neither implements the agreed future German-host alternatives. |

Relevant keymap anchors: layer enumeration and `PERM_*`; `_LOWER`; `process_detected_host_os_user()`; `default_layer_state_set_user()`; `setOneShot()`; `setCapsWord()`; `caps_word_press_user()`; EEPROM callbacks.

Supporting QMK sources: `quantum/quantum.c` (`register_code16()`), `quantum/action.c` (`register_code(uint8_t)`), `quantum/action_util.c` (one-shot APIs), `quantum/eeconfig.c` (reset default layer), `quantum/process_keycode/process_magic.c`, and `quantum/keymap_extras/keymap_german.h`.

### Core key-lock patch

| ID | Priority/status | Finding and evidence |
|---|---|---|
| LOCK-01 | Medium / Confirmed | Unlocking any one key emits `key_lock_changed_kb(false)` even if other locked keys remain. The OLED flag describes the latest event rather than aggregate state. |
| LOCK-02 | Medium / Confirmed | Added weak callbacks are absent from `process_key_lock.h`; their extension interface is undocumented. |
| LOCK-03 | Medium / Confirmed | Inherited `translate_keycode()` removes the OSM prefix but leaves a modifier encoding, not a modifier HID keycode. For example, one-shot left Ctrl translates to 1 rather than `KC_LCTL`. Actual keyboard reports still need verification. |
| LOCK-04 | Low / Confirmed, latent | `cancel_key_lock()` clears watching and bit 0 only; it does not clear the complete key bitmap or emit callbacks. No call sites were found in the inspected quantum code or Lily58 keymap. Do not change its semantics without tests and an explicit contract. |

The custom core delta is 15 added lines in `quantum/process_keycode/process_key_lock.c`. Separate defects inherited from upstream from defects introduced by the callback patch.

Current extension functions are `key_lock_changed_user(bool)`, `key_lock_changed_kb(bool)`, `key_lock_watching_changed_user(bool)`, and `key_lock_watching_changed_kb(bool)`. The keymap implements the user callbacks for its display flags.

Key lock runs before dynamic macros, repeat handling, and `process_record_user()`. Reproducing its status by tracking only user-level events would be unreliable.

The upstream source inspected during this audit did not provide equivalent callbacks. Recheck that fact against the chosen update revision before retaining a patch. The cached fork reference already retains this custom patch; it is not an unmodified upstream reference.

### OLED, split state, and privacy

| ID | Priority/status | Finding and evidence |
|---|---|---|
| OLED-01 | High / Confirmed | `OLED_ENABLE=no` fails because `render.c` is always compiled. Keyboard callbacks and feature variables are also enclosed within the OLED conditional. |
| OLED-02 | Medium / Confirmed | Secondary layout rendering reads custom flags that are not synchronized. QMK copies layer masks directly on the secondary half without calling the user default-layer callback. |
| OLED-03 | Medium / Confirmed | Macro/leader feedback expires after render counts rather than elapsed time. Rendering also mutates feedback flags. |
| OLED-04 | Medium / Confirmed | QMK invokes the dynamic-macro playback callback after playback finishes. The current playback icon therefore represents recent completion, not live playback. |
| OLED-05 | Low / Confirmed | Brightness changes on both press and release, so a normal tap adjusts it twice except at a limit. No persistence or brightness synchronization is implemented by this keymap. |
| OLED-06 | Medium / Confirmed behavior; Design | Manual OLED-off is temporary: QMK wakes OLEDs on input activity with the current timeout configuration. Decide whether an eventual off setting should latch. |
| OLED-07 | Low / Confirmed | `render_MOD()` has an incompatible declaration in `keymap.c` versus its implementation. Current direct calls are inside `render.c`; this is a latent interface defect. |
| OLED-08 | Low / Confirmed | Overflow feedback is calculated but ignored; display placement uses hard-coded portrait coordinates. Crowded combinations need visual verification. |
| OLED-09 | Low / Confirmed | Animation advances from selected layer/modifier conditions and render counts, not general typing activity or elapsed time. Desired behavior remains unspecified. |
| OLED-10 | Medium / Design | Entering privacy mode retains the existing history buffer in RAM. Exiting privacy clears it. Privacy currently concerns OLED history, not WPM or macro storage. |
| OLED-11 | Low / Confirmed | Key history uses a US-style lookup without accounting for German layout, modifiers, or composite keycodes, so it does not reliably show typed characters. |

Built-in split options synchronize layers, modifiers, host LEDs, OLED on/off, and WPM. They do not automatically synchronize arbitrary custom booleans. No custom RPC synchronization is implemented by this keymap. Synchronize only the custom state actually needed on the other half rather than duplicating QMK's existing transport.

The custom font has the expected 224 glyphs for the driver's default character range. No size mismatch was found.

Relevant anchors: `oled_task_user()`, `render_layout()`, `render_MODS()`, `render_makros_and_state()`, `render_leader()`, `render_4x4y_anim()`, privacy helpers, and `DSP_*` cases. Supporting sources are `quantum/split_common/transactions.c`, `quantum/keyboard.c`, and `drivers/oled/oled_driver.c`.

### Macros, compatibility, and maintenance

| ID | Priority/status | Finding and evidence |
|---|---|---|
| MAINT-01 | Medium / Confirmed | QMK lint fails for missing license headers in `keymap.c` and `render.c`. Preserve real attribution; do not invent authorship. |
| MAINT-02 | Medium / Confirmed | Existing major-branch CI is guarded for `qmk/qmk_firmware` and selects default keymaps. It does not establish automated builds for this personal Helios target. |
| MAINT-03 | Medium / Confirmed | No dedicated tests for the custom keymap or key-lock callback extension were found. |
| MAINT-04 | Low / Confirmed | Leader help emits a placeholder string. |
| MAINT-05 | Low / Confirmed | Vial configuration, unused launch-code definitions, commented experiments, and an empty Top layer remain despite disabled or unfinished functionality. |
| HOST-01 | Medium / Needs hardware | German macOS punctuation, Option behavior, text macros, and Ctrl/GUI policy need explicit cross-platform checks. OS detection is not proof of correct mappings. |
| HOST-02 | Medium / Needs hardware | The leader desktop-lock action is a fixed GUI+L sequence. Verify host-specific lock behavior separately from general modifier adaptation. |
| HOST-03 | Low / Needs hardware | Programmable-button and system/media actions depend on host support and bindings; enumerate actual results before documenting them as working features. |

Dynamic-macro callback return values do not cancel recording/playback in this revision: their callers ignore those values. The missing dedicated stop key is also not inherently a defect because either recording key stops recording.

Relevant sources: `quantum/process_keycode/process_dynamic_macro.c`, `quantum/leader.c`, `quantum/process_keycode/process_leader.c`, and `.github/workflows/ci_build_major_branch.yml`.

## Verification gaps and continuation workflow

### Hardware checks still outstanding

- Confirm controllers, USB-connected half, OLED dimensions, installed firmware, and saved base layer.
- Test all German symbols, umlauts, dead keys, shortcuts, and Caps Word continuation rules.
- Exercise layer entry, exit, combinations, and recovery from toggled layers.
- Test tap dances and mod-taps without changing current timing first.
- Test key lock with multiple keys and one-shot modifiers.
- Record/play both macro slots and verify stop behavior.
- Check leader success, cancellation, waiting, text output, and lock action.
- Verify primary/secondary display agreement and crowded status combinations.
- Check privacy, OLED off/wake, brightness, reconnect, reset, and suspend/resume.
- Verify Linux, Windows, and macOS separately; mark unavailable checks as not run.

### Ordered work checklist

Only item 1 is being implemented in the current change. Unchecked items have not been started. Items containing several findings must be split into individual changes before implementation.

1. [ ] Make one-shot On/Off controls enable and disable one-shot modifiers (INPUT-03; source implemented, hardware acceptance pending).
2. [ ] Correct automatic macOS Ctrl/GUI adaptation (INPUT-04).
3. [ ] Make QWERTZ the fresh/reset default (INPUT-01).
4. [ ] Correct default-layout detection and indicators (INPUT-06, INPUT-07).
5. [ ] Make base-layout selection persistent (INPUT-05).
6. [ ] Restore saved feature settings correctly at startup (INPUT-08).
7. [ ] Define and repair Caps Word enable/disable behavior (INPUT-09).
8. [ ] Correct Caps Word's German punctuation handling (INPUT-10).
9. [ ] Correct German symbol mappings, one symbol group at a time (INPUT-02).
10. [ ] Verify and repair Shift+Backspace/Delete (INPUT-12).
11. [ ] Remove controls for disabled Auto Shift and Autocorrect (INPUT-11).
12. [ ] Correct key-lock status with multiple locked keys (LOCK-01).
13. [ ] Document and declare the key-lock callback interface (LOCK-02).
14. [ ] Investigate key lock with one-shot modifiers (LOCK-03).
15. [ ] Update QMK on an isolated branch, retaining the callback patch.
16. [ ] Make keyboard behavior independent of OLED support (OLED-01).
17. [ ] Correct secondary-screen layout state (OLED-02).
18. [ ] Repair temporary OLED indicators individually (OLED-03, OLED-04).
19. [ ] Repair brightness controls; decide off/wake behavior separately (OLED-05, OLED-06).
20. [ ] Address renderer, privacy, animation, and key-history findings individually (OLED-07 through OLED-11).
21. [ ] Replace placeholder leader help and verify host-dependent actions individually (MAINT-04, HOST-01 through HOST-03).
22. [ ] Address license headers, unused configuration, tests, and build automation separately (MAINT-01 through MAINT-03, MAINT-05).
23. [ ] Move personal code into external userspace.
24. [ ] Plan OLED presentation changes and ergonomic experiments separately. Additional layouts remain deferred (INPUT-13).

Reassess audit findings against the selected upstream revision before making local repairs. The decision made during update planning is to retain the key-lock callback patch rather than read undocumented internal state through an adapter. No upstream update or userspace migration has been performed.

### Progress: item 1 / INPUT-03 (2026-10-31)

- Replaced simulated configuration-key taps in `setOneShot()` with QMK's `oneshot_enable()` and `oneshot_disable()` APIs.
- The OLED's `oneshot_enabled` flag is now read from `is_oneshot_enabled()` after applying the change.
- Existing On/Off bindings still act on release. User EEPROM layout and the existing optional user-setting write are unchanged. QMK's APIs also persist their own configuration when the state changes.
- Startup restoration remains INPUT-08. This change does not reconcile every saved setting or clear already active/locked one-shot modifiers beyond QMK's existing API behavior.
- Verification: the explicit Helios firmware build passed with the previously observed serial-LTO warning.
- Native regression suite: `make test:basic` passed (61 tests passed; 5 existing layer tests skipped by the suite). This covers QMK's basic behavior, including one-shot modifiers, but does not execute the personal keymap's On/Off controls.
- Candidate UF2 SHA-256: `f623e94c11834d9e76338482e7219966415c4033b1f0fa42592a6d53c6ee2f2f`. The earlier baseline checksum above is historical and does not describe this candidate.
- Hardware acceptance remains pending: On enables one-shot behavior, Off disables it, neither control emits keypad characters, and the primary OLED indicator matches the selected state. Use a clean modifier state when checking enable/disable; already latched modifiers are a separate behavior to record.
- The candidate has not been flashed. Do not mark the checklist item complete solely on the basis of compilation or upstream unit tests.

Maintain stable issue IDs. For each repair, record evidence, acceptance criteria, changed behavior, verification performed, and remaining uncertainty. Update the document when findings are corrected or invalidated; retain the original baseline as historical evidence rather than silently replacing it.

Use native tests for state transitions and key-report behavior where practical. QMK's existing native test suite uses Google Test and supports `make test:<substring>`. Use real hardware for display appearance, USB/host behavior, and split reliability. A successful build alone does not close behavioral issues.

Do not renumber existing layers or change EEPROM interpretation incidentally. Any such change needs a migration or reset decision. Preserve user work and distinguish audit facts from future intentions.

### Reference material

- Local external-userspace guide: `docs/newbs_external_userspace.md`.
- Local unit-testing guide: `docs/unit_testing.md`.
- Local feature guides: `docs/features/key_lock.md`, `docs/features/key_overrides.md`, `docs/features/os_detection.md`, and `docs/features/split_keyboard.md`.
- [External userspace](https://docs.qmk.fm/newbs_external_userspace).
- [OS detection and its limitations](https://docs.qmk.fm/features/os_detection).
- [Upstream key-lock implementation inspected during the audit](https://github.com/qmk/qmk_firmware/blob/master/quantum/process_keycode/process_key_lock.c). This link moves with upstream; pin the source revision during update planning.
