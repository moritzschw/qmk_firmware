# Lily58 `mo`: agent context and modernization audit

For the continuation snapshot, current Git state, test-artifact availability, and t3-code starter prompt, see [HANDOFF.md](HANDOFF.md) (updated 2026-12-04). The findings and progress history below remain the detailed project record.

## Goals and agreed decisions

This document tracks modernization of the personal `mo` keymap for one Lily58 keyboard.

- Build target: `lily58/rev1`, keymap `mo`, `CONVERT_TO=helios`.
- Prioritize reliable German QWERTZ with the computer configured for German.
- Support Linux, Windows, and macOS. Use automatic OS adaptation with a manual override.
- Preserve existing bindings and timing initially. Develop ergonomic experiments separately.
- Caps Word On/Off controls save whether the feature is allowed. On permits activation without starting capitalization; Off stops it and blocks activation. Startup/reset capitalization is always inactive.
- An unshifted period during Caps Word stays a literal `.` and continues capitalization (for example, `ABC.DEF`).
- An unshifted German sharp S stays literal `ß` and continues Caps Word (for example, `AßB`); do not expand it to `SS` or replace it with `ẞ`.
- Explicit German `DE_UNDS` outputs `_` and continues Caps Word (for example, `A_B`); existing German hyphen-to-underscore conversion is retained.
- Improve OLED clarity while retaining useful custom icons and styling.
- Keep Auto Shift and Autocorrect disabled; hide their inactive controls.
- Defer additional layouts, including QWERTY and both Dvorak variants.
- Prefer external userspace for personal code, retaining a minimal QMK fork while core changes remain necessary.
- Work on one focused item at a time: implement it, verify it, update this document, and then select the next item.

The latest focused input item is checklist item 9e: correct the Lower-layer parentheses pair (one part of INPUT-02), now source-implemented with hardware acceptance pending. Earlier fixes, including Caps Word punctuation, permission, and startup behavior, also await hardware acceptance. No next fix is selected. Other symbols require separate agreed changes. INPUT-04 (automatic macOS Ctrl/GUI adaptation and the reported unsolicited `z`) remains explicitly deferred at the user's request. Stop after this focused change; discuss the next item before implementation.

Checklist item 15 is now source-integrated on `integration/lily58-mo-upstream`; see [INTEGRATION.md](INTEGRATION.md) for pinned revisions, durable tests and pending hardware acceptance. This supersedes older no-update statements below.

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

The three base-layout selectors on Fn now use `PDF(...)`: releasing a selector activates and persists that base layout. Normal boot restores the saved selection; fresh/reset EEPROM still defaults to QWERTZ. Additional layout development remains deferred, and Dvorak remains a placeholder.

Bottom and Top toggles are initially reachable through Adjust. Higher layer indices take precedence, so active Lower/Raise/Adjust layers can mask Fn while entering or leaving the toggle combination. Verify these transitions on hardware before changing them.

### Typing and modifiers

- One-shot left Ctrl, left Alt, and right Alt.
- Double tapping a one-shot modifier enables its locked state.
- One-shot timeout: 5,000 ms.
- Shift tap dances: single Shift, double Caps Lock.
- QWERTZ ae-umlaut/right-Ctrl mod-tap: `RCTL_T(DE_ADIA)`.
- Tapping term: 175 ms; quick-tap term: 100 ms.
- Custom Shift+Backspace handling sends Delete.
- Both shifts activate Caps Word only when the saved Caps Word permission is enabled. The keymap gates activation using regular plus one-shot modifiers equaling exactly both shifts; QMK still handles capitalization, termination, timeout, and Shift inversion.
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
- The Caps Word bit is permission to activate, not an active-word state. Normal boot restores permission, reset defaults to enabled, and both end any active Caps Word. The enabled OLED icon reflects permission; `capsword_active` continues to reflect QMK's current capitalization state.
- QMK also stores some related configuration independently.
- For one-shot startup behavior, QMK's saved configuration is authoritative. The indicator reads the restored runtime flag. The legacy custom one-shot bit remains in the EEPROM layout and is still written by the existing On/Off controls for compatibility, but it no longer determines the startup indicator or overrides QMK's setting.
- OLED fade-out is enabled with interval 12. Default driver settings supply the timeout and update interval unless overridden elsewhere.

Compiled features include OLED, WPM, tap dance, dynamic macros, leader, repeat, send string, key lock, Caps Word, OS detection, and programmable buttons.

Mouse keys, Auto Shift, Autocorrect, VIA, Vial, lighting, audio, console, NKRO, and Bootmagic are disabled.

## Findings and open issues

Status vocabulary:

- **Confirmed:** established by source inspection or an executed check.
- **Needs hardware:** plausible behavior requiring keyboard/host verification.
- **Design:** an intended behavior or maintenance choice still to specify.
- **Implemented; hardware pending:** the source change is present, but keyboard-level acceptance checks remain outstanding.
- **Partially implemented:** only the explicitly documented portion of a finding is addressed; the remaining portions stay open.
- Priorities are relative repair order, not claims of security severity.

All issue IDs below were open at document creation. Current implementation status is recorded in the table and progress notes. Confirmation of a defect does not mean it has been repaired.

### Input, configuration, and layers

| ID | Priority/status | Finding and evidence |
|---|---|---|
| INPUT-01 | High / Implemented; hardware pending | Originally fresh/reset EEPROM selected layer 0, the Dvorak placeholder containing QWERTY. The user reset hook now selects and persists QWERTZ (layer 2, mask 4). Normal startup preserves valid saved selections; existing device EEPROM remains unknown. See the progress notes for verification. |
| INPUT-02 | High / Partially implemented | Items 9a and 9b replaced Lower's `KC_AT` (Shift+2, German `"`) with `DE_AT` (AltGr+Q, German `@`) and `KC_HASH` (Shift+3, German `§`) with `DE_HASH` (unshifted `KC_NUHS`, German `#`). Item 9c also replaced Lower's `KC_AMPR` (Shift+7, German `/`) with `DE_AMPR` (Shift+6, German `&`). Item 9d replaced Lower's `KC_ASTR` (Shift+8, German `(`) with `DE_ASTR` (Shift+German `+`, German `*`). Item 9e replaced the Lower parentheses with `DE_LPRN` / `DE_RPRN` (Shift+8/9), replacing Shift+9/0 (German `)` / `=`). Native report/release verification passed; hardware acceptance remains pending. Other US-oriented symbols remain for separate review and repair against the German-host contract. |
| INPUT-03 | High / Implemented; hardware pending | Originally `setOneShot()` called `tap_code16(OS_ON/OS_OFF)`, which could emit keypad 2/3 without changing configuration. It now uses `oneshot_enable()` / `oneshot_disable()` and reads `is_oneshot_enabled()` for the indicator. See the progress notes for verification. |
| INPUT-04 | High / Confirmed | OS adaptation calls `tap_code16(CG_SWAP/CG_NORM)`. These truncate to basic X/Y HID keycodes instead of applying Ctrl/GUI configuration. macOS/iOS also falls through into the normal branch. German-host output depends on its layout and modifier state. |
| INPUT-05 | Medium / Implemented; hardware pending | Originally `PERM_*` used `DF()` and did not persist the selection. The existing QWERTZ/QWERTY/Dvorak-placeholder selectors now use QMK's `PDF(...)`, which saves and activates the base on key release. |
| INPUT-06 | Medium / Implemented; hardware pending | Originally the default-layer callback compared masks with indices, so QWERTZ mask 4 was compared with index 2. OLED updates now derive the highest base-layer index from QMK's current mask and refresh the layout flags before rendering. |
| INPUT-07 | Medium / Implemented; hardware pending | Removed the keymap's duplicate `default_layer_state` definition and the callback that wrote it directly. QMK owns the state; the OLED reads it to derive indicators. |
| INPUT-08 | High / Partially implemented | One-shot startup follows QMK's restored setting (6a). Caps Word restores saved permission but ends active capitalization on startup/reset (6b). Auto Shift/Autocorrect still load custom indicator bits despite being compiled out; those controls/indicators remain open with INPUT-11. |
| INPUT-09 | Medium / Implemented; hardware pending | On now saves permission without activating, while Off saves disabled permission and ends active Caps Word. Two-shift activation is gated in the keymap; native toggle events are blocked while disabled. Boot/reset remain inactive. See item 7 / 6b progress notes. |
| INPUT-10 | Medium / Implemented; hardware pending | `DE_DOT`, `DE_SS`, and explicit `DE_UNDS` continue Caps Word without adding Shift: literal `.`, `ß`, and `_` are preserved. Native checks pass, including existing explicit `?` continuation, German hyphen-to-underscore conversion, and colon termination; physical typing verification remains pending. See items 8a–8c progress notes. |
| INPUT-11 | Medium / Confirmed | Auto Shift and Autocorrect controls remain reachable although both features are compiled out. Their setters also misuse synthetic configuration-key taps. |
| INPUT-12 | Medium / Needs hardware | Shift+Backspace reads regular modifiers only and manually registers Delete while restoring Shift. Verify held, weak, and one-shot Shift plus both release orders before replacing it. |
| INPUT-13 | Later / Confirmed | QWERTY assumes US-oriented keycodes; Dvorak duplicates QWERTY. Neither implements the agreed future German-host alternatives. |

Relevant keymap anchors: layer enumeration and `PERM_*`; `_LOWER`; `process_detected_host_os_user()`; base-layout derivation in `oled_task_user()`; `setOneShot()`; `setCapsWord()`; `caps_word_press_user()`; EEPROM callbacks. The historical `default_layer_state_set_user()` override was removed in checklist item 4.

Supporting QMK sources: `quantum/quantum.c` (`register_code16()`), `quantum/action.c` (`register_code(uint8_t)`), `quantum/action_util.c` (one-shot APIs), `quantum/eeconfig.c` (reset default layer), `quantum/process_keycode/process_magic.c`, and `quantum/keymap_extras/keymap_german.h`.

### User report: unsolicited `z` on connection (INPUT-04, 2026-11-03)

- **User-reported symptom:** sometimes plugging in the keyboard sends one lowercase `z` without any key being pressed. It occurs once, immediately after connection.
- **Likely cause from source inspection:** `process_detected_host_os_user()` calls `tap_code16(CG_NORM)` after OS detection. `CG_NORM` is `0x701C`, which is truncated to HID `KC_Y` (`0x1C`) by `register_code(uint8_t)`. That HID key produces `z` on a German host. This matches the reported character and timing, but the cause has not been confirmed by reproducing the event on hardware.
- Track this report with INPUT-04 rather than as a separate defect. The OS-adaptation repair remains deferred; this update only documents the observation.
- **Acceptance check for the eventual fix:** repeatedly connect the keyboard with no keys pressed and verify that no characters appear. Record the host OS/layout and reconnect results, including whether the previously intermittent symptom returns.

### Core key-lock patch

| ID | Priority/status | Finding and evidence |
|---|---|---|
| LOCK-01 | Medium / Confirmed | Unlocking any one key emits `key_lock_changed_kb(false)` even if other locked keys remain. The OLED flag describes the latest event rather than aggregate state. |
| LOCK-02 | Medium / Confirmed | Added weak callbacks are absent from `process_key_lock.h`; their extension interface is undocumented. |
| LOCK-03 | Medium / Confirmed | Inherited `translate_keycode()` removes the OSM prefix but leaves a modifier encoding, not a modifier HID keycode. For example, one-shot left Ctrl translates to 1 rather than `KC_LCTL`. Actual keyboard reports still need verification. |
| LOCK-04 | Low / Partially implemented, latent | Historical base: `cancel_key_lock()` cleared watching and bit 0 only. Integration of upstream `1d2f52e407` now clears the full bitmap; the 35-test native target verifies all four words. Cancellation still does not emit custom callbacks or establish host-key release. No call sites were found in the inspected quantum code or Lily58 keymap. Do not change its semantics without tests and an explicit contract. |

The custom core delta is 15 added lines in `quantum/process_keycode/process_key_lock.c`. Separate defects inherited from upstream from defects introduced by the callback patch.

Current extension functions are `key_lock_changed_user(bool)`, `key_lock_changed_kb(bool)`, `key_lock_watching_changed_user(bool)`, and `key_lock_watching_changed_kb(bool)`. The keymap implements the user callbacks for its display flags.

Key lock runs before dynamic macros, repeat handling, and `process_record_user()`. Reproducing its status by tracking only user-level events would be unreliable.

The upstream source inspected during this audit did not provide equivalent callbacks. Recheck that fact against the chosen update revision before retaining a patch. The cached fork reference already retains this custom patch; it is not an unmodified upstream reference.

### OLED, split state, and privacy

| ID | Priority/status | Finding and evidence |
|---|---|---|
| OLED-01 | High / Implemented; hardware pending | Item 16 makes renderer compilation conditional, keeps behavior callbacks/state outside OLED guards, and consumes display controls without OLED. Both Helios configurations and 37 custom checks pass; hardware acceptance remains pending. |
| OLED-02 | Medium / Implemented; hardware pending | Originally secondary layout flags stayed stale because QMK copies layer masks without calling the user callback. Each OLED update now derives the flags locally from the synchronized mask; no additional split transaction is needed. Addressed with checklist item 4. |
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
- For INPUT-04, repeatedly connect the keyboard without pressing keys and verify that no unsolicited `z` or other character appears after the eventual fix.
- Verify Linux, Windows, and macOS separately; mark unavailable checks as not run.

### Ordered work checklist

The latest focused source repair is the Lower-layer parentheses pair (item 9e); no next fix is selected, and item 2 remains deferred. An unchecked item may have its source change implemented but still require hardware acceptance; consult the progress notes. Items containing several findings must be split into individual changes before implementation.

1. [ ] Make one-shot On/Off controls enable and disable one-shot modifiers (INPUT-03; source implemented, hardware acceptance pending).
2. [ ] Correct automatic macOS Ctrl/GUI adaptation and investigate the reported single unsolicited `z` on connection (INPUT-04; deferred at the user's request).
3. [ ] Make QWERTZ the fresh/reset default (INPUT-01; source implemented, hardware acceptance pending).
4. [ ] Correct default-layout detection and indicators (INPUT-06, INPUT-07, OLED-02; source implemented, hardware acceptance pending).
5. [ ] Make base-layout selection persistent (INPUT-05; source implemented, hardware acceptance pending).
6. [ ] Restore saved feature settings correctly at startup (INPUT-08; items 6a one-shot consistency and 6b Caps Word permission/inactive startup are source-implemented with hardware acceptance pending; disabled-feature settings remain open).
7. [ ] Define and repair Caps Word enable/disable behavior (INPUT-09; source implemented, hardware acceptance pending).
8. [ ] Correct Caps Word's German punctuation handling (INPUT-10; items 8a period, 8b sharp-S, and 8c explicit underscore continuation are source-implemented with hardware acceptance pending; existing German hyphen conversion is verified and retained).
9. [ ] Correct German symbol mappings, one symbol group at a time (INPUT-02; items 9a `@`, 9b `#`, 9c `&`, 9d `*`, and 9e `(`/`)` are source-implemented with hardware acceptance pending; other symbols remain open).
10. [ ] Verify and repair Shift+Backspace/Delete (INPUT-12).
11. [ ] Remove controls for disabled Auto Shift and Autocorrect (INPUT-11).
12. [ ] Correct key-lock status with multiple locked keys (LOCK-01).
13. [ ] Document and declare the key-lock callback interface (LOCK-02).
14. [ ] Investigate key lock with one-shot modifiers (LOCK-03).
15. [ ] Update QMK on an isolated branch, retaining the callback patch (source-integrated against `261e936c14` on `integration/lily58-mo-upstream`; hardware acceptance pending; see INTEGRATION.md).
16. [ ] Make keyboard behavior independent of OLED support (OLED-01).
17. [ ] Correct secondary-screen layout state (OLED-02; addressed by item 4, awaiting the same hardware acceptance; no separate implementation needed).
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

### Progress: item 3 / INPUT-01 (2026-11-03)

- Added `set_single_persistent_default_layer(_QWERTZ)` at the beginning of `eeconfig_init_user()`. Layer IDs, key bindings, layout-selection controls, user EEPROM layout, and the other reset settings remain unchanged.
- Reviewed the complete reset/startup path before changing it: QMK writes its layer-0 default before invoking the user hook; the persistent setter replaces it with mask 4. Startup then reads that saved mask. With valid EEPROM, startup skips reset and preserves the existing saved selection.
- The existing default-layer callback returns the requested mask unchanged. Its incorrect OLED identification remains INPUT-06; do not use the OLED layout label as proof that QWERTZ is active.
- Verification: `qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios` passed with the previously observed serial-LTO warning.
- Native regression suite: `make test:basic` passed (61 tests passed; 5 existing layer tests skipped). This suite does not execute the personal reset hook.
- A separate temporary native harness compiled the actual keymap reset/post-init/default-layer callbacks and QMK reset/startup/persistent-setter function bodies with in-memory EEPROM and stubs for unrelated features. It verified fresh initialization, an explicit reset, and subsequent startup selecting QWERTZ. Valid saved layouts 0/1/2 and user settings survived normal startup without additional default-layer writes or resets. Removing the new call made the fresh-initialization check fail, confirming that this check detects the original defect. This is a host-side simulation, not verification of physical EEPROM or USB reconnect behavior; the harness was not added as a repository test.
- Candidate UF2 SHA-256: `cd0957fdadd86b4f2567b9011ddc54462265fadc7a49e346bf27341c86df7013`. The earlier candidate and baseline checksums are historical.
- Hardware acceptance remains pending: after a deliberate EEPROM reset, verify German QWERTZ typing and verify that it remains selected after reconnect. An EEPROM reset resets other settings too; it was not performed during this work.
- Flashing alone may preserve an older saved layout. The new default applies when EEPROM is first initialized or explicitly reset; it does not overwrite a valid saved selection on boot.
- No firmware was flashed and no keyboard EEPROM was reset. Stop after this fix; OS adaptation and default-layout indicator repairs remain separate items.

### Progress: item 4 / INPUT-06, INPUT-07, OLED-02 (2026-11-09)

- Each `oled_task_user()` call computes the highest layer in QMK's `default_layer_state` and refreshes `is_qwertz` and `is_dvorak` before rendering. The flags remain the existing interface to `render.c`; the glyphs and display layout are unchanged.
- Removed the duplicate default-layer global and the keymap's `default_layer_state_set_user()` override. QMK now exclusively owns and updates that state. No layer-selection or EEPROM-write logic was added to OLED rendering.
- This also addresses the direct state-copy path on the secondary half: the next OLED call derives the layout flags from the already synchronized mask without requiring a callback or a new RPC. Checklist item 17 points here rather than requiring another implementation.
- Layer IDs, bindings, reset behavior, and layout-selection persistence are unchanged. A zero mask follows QMK's `get_highest_layer(0)` behavior (layer 0, the Dvorak placeholder); an unrecognized highest base-layer index uses the renderer's existing QWERTY fallback. Temporary Lower/Raise/Adjust layers do not determine the base-layout glyph.
- Verification: the explicit Helios firmware build passed with the previously observed serial-LTO warning. `make test:basic` passed (61 tests passed; 5 existing layer tests skipped); this suite does not execute the personal OLED callback.
- A temporary native harness compiled the actual OLED callback, layout renderer, layer enum, and QMK `biton16()` with display IO and unrelated renderers stubbed. It passed 72 calls covering masks 1/2/4, multiple-bit masks 3/5/6/7, zero/unknown masks, direct mask replacement without callbacks, Lower/Raise/Adjust overlays, both keyboard roles, and exact layout glyph bytes on the secondary role. Default and active layer masks remained unchanged. No EEPROM-write functions were linked. The pre-change OLED callback failed the same stale-flag check. This validates host-side logic, not physical OLED or split-transport operation; the harness was not added as a repository test.
- Candidate UF2 SHA-256: `4c5c03adc971fbe619282bdfb42f9c39d9ba7f7ff28908acf8b9cab1d43b3486`. Earlier baseline/candidate checksums remain historical.
- Hardware acceptance remains pending: verify the secondary OLED identifies QWERTZ/QWERTY/the existing Dvorak placeholder after boot and runtime base changes, and retains the correct base indication while temporary layers are active. The Dvorak layout itself remains an unfinished placeholder.
- Nothing was flashed or reset. OS adaptation, the unsolicited `z`, persistent layout-selection controls, and other display repairs remain separate tasks. Stop after this indicator fix.

### Progress: item 5 / INPUT-05 (2026-11-10)

- Replaced `DF(...)` with `PDF(...)` in `PERM_QWERTZ`, `PERM_QWERTY`, and `PERM_DVORAK`, and removed the obsolete comment questioning PDF support. Existing selector positions, layer IDs, and layouts are unchanged.
- QMK's existing `process_default_layer()` applies and saves PDF selections on key release. This differs from the previous DF behavior, which applied on press. No custom handlers, EEPROM fields, core patches, or boot-time writes were added for selection persistence.
- The QWERTZ default in `eeconfig_init_user()` remains in place: fresh/reset EEPROM selects QWERTZ, while normal startup restores a valid saved selection. Selecting QWERTY or the Dvorak placeholder persists those existing bases without implementing their deferred layout redesigns.
- Verification: `qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios` passed with the previously observed serial-LTO warning. `make test:basic` passed (61 tests passed; 5 existing layer tests skipped); this suite does not exercise the personal selectors.
- A temporary native harness compiled the actual selector definitions, QMK persistent-layer handler/setters, keymap reset/post-init hooks, and QMK initialization/reset bodies with in-memory EEPROM and unrelated-feature stubs. All three selectors left the saved and active base unchanged on press, applied and saved the expected mask on release, preserved Fn/Bottom/Top overlays and unrelated settings, and restored their selected base during valid startup without another write or reset. Explicit and fresh initialization still selected QWERTZ. Substituting the previous DF bindings failed the same persistent-handler check. No host-key-output functions were linked. The harness was not added as a repository test and does not verify physical EEPROM, full key-event dispatch, or USB reconnect behavior.
- Candidate UF2 SHA-256: `d442fcf7feb3107ac241300f4646053df8e4eebcebb6533a5c7ee4fbf027c2c7`. Earlier candidate checksums remain historical.
- Hardware acceptance remains pending: enter Fn, press/release each existing base selector, exit Fn, reconnect, and verify that the chosen base and secondary OLED indicator persist. Verify typing separately from labels, especially for the unfinished Dvorak placeholder.
- Nothing was flashed or reset. Stop after this persistence fix; startup feature restoration, OS adaptation, and the unsolicited `z` remain separate tasks.

### Progress: item 6a / one-shot portion of INPUT-08 (2026-11-10)

- In `keyboard_post_init_user()`, the one-shot indicator now reads `is_oneshot_enabled()` instead of `user_config.oneshot`. QMK loads its saved configuration before invoking this callback, so the indicator follows the runtime behavior already restored by QMK.
- The user chose QMK's setting as authoritative when the two saved bits disagree. The legacy custom bit, its field position, and existing On/Off writes remain intact for compatibility; startup neither synchronizes that bit nor changes QMK's flag.
- Only the startup indicator assignment changed. No EEPROM writes, migrations, key output, or modifier clearing were added. Existing On/Off controls still use QMK's APIs; other startup indicators retain their existing assignments. Caps Word behavior and disabled-feature controls remain separate issues.
- Verification: `qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios` passed with the previously observed serial-LTO warning. `make test:basic` passed (61 tests passed; 5 existing layer tests skipped); this suite does not execute the personal post-init callback.
- A temporary native harness compiled the actual post-init callback, QMK getter, and configuration type definitions with user EEPROM reads stubbed. All 32 combinations of the four custom flag bits and QMK's one-shot bit passed: the indicator followed QMK in all four one-shot combinations, both configurations stayed intact, and the other startup indicators retained their previous behavior. The pre-change callback failed when the saved flags disagreed. No EEPROM-write, host-key-output, or modifier-clearing functions were linked. The harness was not added as a repository test; physical reconnect behavior remains unverified.
- Candidate UF2 SHA-256: `566c4303c4388f8e05e8af80c1684ccee4f180b679b0ef4ce160288e718ea7f6`. Earlier candidate checksums remain historical.
- Hardware acceptance remains pending: select On or Off, reconnect, and verify one-shot behavior and the primary OLED indicator agree. Nothing was flashed or reset.
- INPUT-08 remains partially open for the other features. Stop after this one-shot startup fix; no Caps Word, Auto Shift, Autocorrect, OS-adaptation, or unsolicited-`z` repairs are included.

### Progress: item 7 / INPUT-09 and item 6b / Caps Word portion of INPUT-08 (2026-11-10)

- The user chose saved enable/disable permission rather than immediate activation/deactivation controls. `setCapsWord()` now updates permission and persists it through the existing custom EEPROM bit when requested; enabling does not call `caps_word_on()`, and disabling calls `caps_word_off()`.
- Both normal post-initialization and the user reset hook explicitly end active Caps Word. Normal startup restores the saved permission; reset retains permission enabled by default. Existing EEPROM fields, layout IDs, and On/Off key positions and release timing are unchanged.
- Removed QMK's unconditional `BOTH_SHIFTS_TURNS_ON_CAPS_WORD` define. The equivalent modifier-mask check is now on the user handler's pass-through path and is conditional on permission and inactive Caps Word. It considers regular and one-shot modifiers and requires exactly both shifts. QMK's Caps Word engine and Shift inversion remain enabled and unchanged; no core patch was added.
- Native Caps Word toggle events pass to QMK only while permitted and bypass the gesture check, preventing a double activation/toggle. While disabled, they are consumed. Unhandled Backspace now falls through to the same gesture check rather than returning early; its existing Shift-to-Delete interception is unchanged.
- `capsword_enabled` continues to drive the permission indicator; the existing QMK callback still updates `capsword_active` for active capitalization feedback. Off does not prevent normal Shift or the existing Shift tap dances from producing modifiers/Caps Lock.
- Verification: the explicit Helios build passed with the previously observed serial-LTO warning. Native suites passed: `make test:basic test:caps_word` (61 basic tests passed, 5 existing layer tests skipped; 47 Caps Word tests passed). Those standard suites exercise QMK's default setup rather than the custom permission gate.
- A separate temporary QMK native test target passed 11 custom tests. It compiled the actual keymap control setter, user event handler, Caps Word callbacks, startup/reset hooks, and tap-dance actions against QMK's real Caps Word engine, modifier/report handling, EEPROM emulation, timers, and matrix test fixtures. Tests covered saved On without activation; saved Off stopping and blocking gesture/toggle activation; exact-modifier gating including one-shot shifts and pass-through Backspace; native toggle delegation without double activation; both startup permission values remaining inactive; reset enabled-but-inactive; uppercase reports, Shift inversion, word termination and timeout; actual Shift tap dances while enabled and disabled. Disabled two-shift input retained normal Shift modifiers. Unrelated OLED/private controls and disabled Auto Shift/Autocorrect setters were stubbed in this temporary target. The test target was not added to the repository; physical USB/display behavior remains unverified.
- Candidate UF2 SHA-256: `5f387b878759884fcbd3d41b6f56fa2bcc98808824a01563ffaf420a7cf101a2`. Earlier candidate checksums remain historical.
- Hardware acceptance remains pending: confirm On merely permits activation; both Shift tap dances activate Caps Word only when enabled; Off stops active capitalization and blocks reactivation; reconnect restores permission with capitalization inactive; a deliberate reset restores enabled permission with capitalization inactive. Nothing was flashed or reset during implementation.
- INPUT-08 remains partially open for disabled-feature state. German punctuation (INPUT-10), Auto Shift/Autocorrect controls (INPUT-11), OS adaptation, and the unsolicited `z` remain separate. Stop after this permission fix.

### Progress: item 8a / period portion of INPUT-10 (2026-11-10)

- The user chose to keep Caps Word active after an unshifted period. Moved `DE_DOT` from the shift-applied group to the unshifted continuation group in `caps_word_press_user()`. The example `abc.def` now produces reports for `ABC.DEF` rather than shifting the period into a colon.
- Bindings, EEPROM, permission controls, startup/reset behavior, and core code are unchanged. Explicit `DE_COLN` retains its existing shifted report and terminates Caps Word. Inactive period typing remains unshifted with either enabled or disabled permission.
- The temporary QMK native target from item 7 was extended with three punctuation tests using actual German keycode aliases and exact keyboard-report expectations. Before the production change, 13 tests passed and the period-continuation test failed on the added Shift; afterward all 14 tests passed. The new tests cover the entire uppercase `ABC.DEF` sequence, continued activation and no weak Shift after the period, explicit colon output/termination, and ordinary inactive period typing. The 11 existing permission, startup, tap-dance, timeout, and inversion checks still pass. The temporary target uses the real QMK engine and the actual extracted keymap callbacks, with the same unrelated-feature stubs described in item 7; it was not added to the repository.
- Verification: the explicit Helios build passed with the previously observed serial-LTO warning. `make test:basic test:caps_word` passed (61 basic tests and 47 Caps Word tests; 5 existing layer tests skipped).
- Candidate UF2 SHA-256: `b5660e4991115643008d935b3349873033b5e241580d5587976fecd69bd5fd24`. Earlier candidate checksums remain historical.
- Hardware acceptance remains pending: activate Caps Word, type `abc.def`, and verify literal `ABC.DEF` with capitalization still active; verify an explicit colon and ordinary period typing as well. Nothing was flashed or reset.
- INPUT-10 remains partially open for separate review of hyphen, underscore, and sharp S handling. Stop after the period fix; other symbol mappings and the deferred OS-adaptation/unsolicited-`z` issue remain separate.

### Progress: item 8b / sharp-S portion of INPUT-10 (2026-11-10)

- The user chose literal lowercase `ß` with continued Caps Word: `aßb` produces `AßB`, without expansion to `SS` or substitution with `ẞ`. Removed `KC_MINS` (the same basic keycode as German `DE_SS`) from the shifted group and added the clearer `DE_SS` alias to the unshifted continuation group in `caps_word_press_user()`.
- Explicit `DE_QUES` remains shifted and continues Caps Word through its existing `KC_UNDS` case. Existing `DE_MINS` still receives Shift, producing a German underscore and continuing capitalization. No bindings, permission controls, EEPROM, startup/reset hooks, or core code changed in this step.
- Extended the temporary native target with four checks: exact reports for `AßB`, explicit question-mark output and continuation, inactive sharp-S typing with either permission value, and retained German hyphen-to-underscore conversion. Before the production change, 17 tests passed and the sharp-S test failed on the unwanted Shift; afterward all 18 passed. The earlier period, colon, permission, startup, tap-dance, timeout, and inversion checks still pass. This target uses actual extracted keymap callbacks and QMK's real engine with the unrelated-feature stubs described in item 7; it remains a temporary harness outside the repository. Host-side report expectations do not verify a physical German host layout or USB behavior.
- Verification: `qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios` passed with the previously observed serial-LTO warning. `make test:basic test:caps_word` passed (61 basic tests and 47 Caps Word tests; 5 existing layer tests skipped).
- Candidate UF2 SHA-256: `b89da1fee03be70bbb92395471a412cc227c984efdfadf3dd8aa2f8e93c95ed6`. Earlier candidate checksums remain historical.
- Hardware acceptance remains pending: on a German host, activate Caps Word and verify `AßB` with capitalization still active after `ß`; verify explicit `?`, hyphen-to-underscore conversion, and ordinary inactive `ß` with permission both enabled and disabled. Nothing was flashed or reset.
- INPUT-10 remains partially open for explicit German underscore handling. Stop after this sharp-S fix; other symbols, disabled-feature controls, and the deferred OS-adaptation/unsolicited-`z` issue remain separate.


### Progress: item 8c / explicit underscore portion of INPUT-10 (2026-11-20)

- The user approved explicit German underscore continuation: `a_b` produces `A_B`. Added only `case DE_UNDS:` to the unshifted continuation group in `caps_word_press_user()`. QMK passes this Shift-wrapped keycode through to the callback; its normal key processing supplies the Shift needed for `_`. `DE_UNDS == S(DE_MINS)` differs from `KC_UNDS`, which is German `DE_QUES`; that question-mark case remains intact.
- No direct `DE_UNDS` binding exists in the current keymap. No binding, modifier policy, permission control, EEPROM field, startup hook, or core code changed. Existing German `DE_MINS` still receives Shift during Caps Word and becomes `_`.
- A fresh temporary QMK native target compiled the extracted actual callback against QMK's real Caps Word engine with Shift inversion enabled, modifier/report handling, timers, and matrix fixtures. Fourteen checks cover exact reports and continuation for explicit underscore, hyphen conversion, period, sharp S, and question mark; colon and space termination; and ordinary inactive output for all seven keys. After correcting a test expectation to retain the existing weak Shift after `DE_MINS`, the pre-change callback passed 13 tests and failed only explicit underscore continuation (the following letter was lowercase). With the source change, all 14 passed. This target does not re-exercise custom permission/startup/tap-dance callbacks and does not replace the historical 18-test harness.
- Verification: the explicit Helios build passed with the existing serial-LTO warning. `make test:basic test:caps_word` passed (61 basic and 47 Caps Word tests; 5 existing basic layer tests skipped). `git diff --check` passed.
- Candidate UF2: 108,032 bytes; SHA-256 `bbb5b4281df5fead2fa5e5b02168a3c28f5e1adbdd71fea3c0e0fe3f5d7bfbcf`. Previous checksums remain historical.
- The temporary target was moved out of the repository to `/tmp/mo-underscore-native-target`; logs are `/tmp/mo-underscore-before.log`, `/tmp/mo-underscore-after.log`, `/tmp/mo-underscore-build.log`, and `/tmp/mo-underscore-suites.log`. These artifacts are temporary, not durable repository tests. To rerun while available, copy the target directory to `tests/mo_underscore_temp`, refresh `callback.inc` from the actual callback, and run `make test:mo_underscore_temp`.
- Hardware acceptance remains pending. Verify existing German punctuation behavior on the device; explicit `DE_UNDS` hardware testing needs a separately agreed way to emit that keycode because no direct binding was added. No firmware was flashed, EEPROM reset, commit made, or changes pushed. Stop here; no next fix has been selected.

### Progress: item 9a / Lower-layer at sign portion of INPUT-02 (2026-11-21)

- Replaced only Lower's `KC_AT` with `DE_AT` in the existing key position. On the prioritized German host layout, Shift+2 produces `"`; `DE_AT == ALGR(DE_Q)` instead sends right Alt+Q for `@`. Other symbols, layer IDs, EEPROM, timing, Caps Word callbacks, and OS adaptation remain unchanged.
- A temporary QMK native target extracted the actual Lower-layer binding from `keymap.c` and exercised it through real QMK layer, matrix, modifier, and keyboard-report processing. The check holds Lower (layer 6), expects exactly right Alt+Q with no extra Shift or other modifiers, verifies regular/weak/one-shot modifiers are clear after release, leaves Lower, and expects an unmodified `A` report. The pre-change binding failed with Shift+2 reports; the changed binding passed. This checks the selected binding and core processing, not the complete custom keymap callbacks, physical USB, or host character translation.
- Verification: `qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios` passed with the existing serial-LTO warning. `make test:basic` passed (61 tests passed; 5 existing layer tests skipped). `git diff --check` passed. Caps Word suites were not rerun for this mapping-only change; the last 47-test result remains historical from 8c.
- Candidate UF2: 108,032 bytes; SHA-256 `817b2d5dc2330847ced22188bc55262036d33005fc862bbe8bc8d33d84754416`. Earlier candidate checksums remain historical.
- Temporary native target preserved outside the repository at `/tmp/mo-at-native-target`; logs: `/tmp/mo-at-before.log`, `/tmp/mo-at-after.log`, `/tmp/mo-at-build.log`, and `/tmp/mo-at-basic.log`. No durable test target was added. To rerun while available, copy it to `tests/mo_at_temp`, refresh `binding.h` from the actual Lower `@` entry, and run `make test:mo_at_temp`.
- Hardware acceptance remains pending: on a German Linux/Windows host, hold Lower and tap the existing `@` position; verify one literal `@`, then release and type normal letters without stuck AltGr. German macOS punctuation/Option behavior remains HOST-01 and is not verified by this report check.
- INPUT-02 remains open for the other symbols, one agreed fix at a time. No firmware flashed, EEPROM reset, commit made, or changes pushed. Stop here; no next fix has been selected.

### Progress: item 9b / Lower-layer hash portion of INPUT-02 (2026-11-23)

- Replaced only the existing Lower-row `KC_HASH` binding with `DE_HASH`. On the prioritized German host, Shift+3 produces `§`; `DE_HASH == KC_NUHS` instead sends the unshifted key for `#`. The separate existing `DE_HASH` position remains intact. Other symbols, callbacks, layer IDs, EEPROM, timing, and deferred OS adaptation are unchanged.
- A temporary native target extracts the actual Lower binding and holds layer 6 through QMK's real matrix/layer/report processing. It expects exactly unshifted `KC_NUHS`, checks regular/weak/one-shot modifiers are clear after release, leaves Lower, and verifies an unmodified `A`. The old binding failed; the changed binding passed (1 test). This tests the selected binding and core processing, not full custom callbacks, physical USB, or host character translation.
- Verification: explicit Helios build passed with the existing serial-LTO warning; `make test:basic` passed (61 passed, 5 existing skips); `git diff --check` passed. Caps Word suites were not rerun for this mapping-only change; the last result remains historical from 8c.
- Candidate UF2: 108,032 bytes; SHA-256 `54ee65ff2a040a391e34eafe291e361c37c876031964881d967024c426ccd4cd`. Earlier checksums remain historical.
- Temporary target preserved outside the repository at `/tmp/mo-hash-native-target`; logs `/tmp/mo-hash-{before,after,build,basic}.log`. To rerun while available, copy it to `tests/mo_hash_temp`, refresh `binding.h` with `#define MO_HASH_BINDING` followed by the actual Lower-row hash entry (fourth comma-separated entry on the symbol row), and run `make test:mo_hash_temp`. No durable repository test was added.
- Hardware acceptance pending: on a German Linux/Windows host, hold Lower and tap this `#` position; verify one literal `#`, release, and type ordinary letters without stuck modifiers. German macOS behavior remains HOST-01 and unverified.
- INPUT-02 remains open for other symbols. No firmware flashed, EEPROM reset, commit made, or changes pushed. Stop here; no next fix is selected.

### Progress: item 9c / Lower-layer ampersand portion of INPUT-02 (2026-12-03)

- Replaced only Lower's `KC_AMPR` with `DE_AMPR` in its existing position. Shift+7 produces `/` on the prioritized German host; `DE_AMPR == S(KC_6)` produces `&`. Earlier repairs and other bindings, callbacks, timing, layer IDs, EEPROM, and deferred OS adaptation are preserved.
- Recreated a temporary QMK native target because the previous `/tmp/mo-hash-native-target` was absent. It extracts the actual ampersand binding (eighth comma-separated entry on Lower's symbol row), holds layer 6 through real QMK matrix/layer/report processing, expects exactly left Shift+6, checks regular/weak/one-shot modifiers are clear after release, and verifies unmodified `A` after leaving Lower. The original binding failed with Shift+7; the changed binding passed (1 test). This checks the selected binding and core processing, not the complete custom callbacks, USB, or host translation.
- Verification: explicit Helios build passed with the existing serial-LTO warning; `make test:basic` passed (61 passed, 5 existing skips); `git diff --check` passed. Caps Word suites were not rerun for this mapping-only change.
- Candidate UF2: 108,032 bytes; SHA-256 `e69faa8ce523fdc03bcc8c315c4e4e64b5c98a405394b745b3521734af775c57`. Previous checksums are historical.
- Temporary target moved to `/tmp/mo-ampersand-native-target`; logs `/tmp/mo-ampersand-{before,after,build,basic}.log`. To rerun while available, copy it to `tests/mo_ampersand_temp`, refresh `binding.h` with `#define MO_AMPERSAND_BINDING` followed by the actual Lower ampersand entry, then run `make test:mo_ampersand_temp`. No durable test was added. Older temporary targets for 8c, 9a, and 9b were absent on December 3; their prior test results remain historical.
- Hardware acceptance pending: on a German Linux/Windows host, hold Lower and tap the `&` position; verify one literal `&`, release, and type ordinary letters without stuck Shift. macOS remains unverified under HOST-01.
- INPUT-02 remains open for other symbols. Nothing flashed, EEPROM reset, committed, or pushed. No next fix selected; discuss the next small scope before implementing it.

### Progress: item 9d / Lower-layer asterisk portion of INPUT-02 (2026-12-03)

- Replaced only Lower's `KC_ASTR` with `DE_ASTR` in the existing position. Shift+8 produces `(` on the prioritized German host; `DE_ASTR == S(DE_PLUS) == S(KC_RBRC)` produces `*`. Earlier repairs and other bindings, callbacks, timing, layer IDs, EEPROM, and deferred OS adaptation are preserved.
- Adapted the temporary 9c native target to extract the actual asterisk entry (ninth comma-separated entry on Lower's symbol row). With Lower held at layer 6, real QMK matrix/layer/report processing must emit exactly left Shift+`KC_RBRC`, clear regular/weak/one-shot modifiers after release, and emit unmodified `A` after leaving Lower. The original binding failed with Shift+8; the changed binding passed (1 test). This checks the selected binding and core processing, not the complete custom callbacks, USB, or host translation.
- Verification: explicit Helios build passed with the existing serial-LTO warning; `make test:basic` passed (61 passed, 5 existing skips); `git diff --check` passed. Caps Word suites were not rerun for this mapping-only change.
- Candidate UF2: 108,032 bytes; SHA-256 `7c2ab1816e8f7f0ca1bb5d16e31a49c7386437fd4e1567beb124525d9b2186ab`. Previous checksums are historical.
- Temporary target moved to `/tmp/mo-asterisk-native-target`; logs `/tmp/mo-asterisk-{before,after,build,basic}.log`. To rerun while available, copy it to `tests/mo_asterisk_temp`, refresh `binding.h` with `#define MO_ASTERISK_BINDING` followed by the actual Lower asterisk entry, then run `make test:mo_asterisk_temp`. No durable test was added.
- Hardware acceptance pending: on a German Linux/Windows host, hold Lower and tap the `*` position; verify one literal `*`, release, and type ordinary letters without stuck Shift. macOS remains unverified under HOST-01.
- INPUT-02 remains open for other symbols. Nothing flashed, EEPROM reset, committed, or pushed. No next fix selected; discuss the next small scope before implementing it.

### Progress: item 9e / Lower-layer parentheses portion of INPUT-02 (2026-12-04)

- Replaced only Lower's `KC_LPRN` / `KC_RPRN` with `DE_LPRN` / `DE_RPRN` at the existing positions. German `(` / `)` require Shift+8 / Shift+9; the old bindings produced `)` / `=`. Other bindings and callbacks are unchanged by this item.
- Extended the December 4 native review target with both actual extracted bindings. Before the fix, exactly the two new report/release tests failed (29 passed). Afterward all 31 passed, including prior symbol, Caps Word, permission/startup, one-shot, selector, tap-dance, timeout/inversion and Shift+Backspace checks. The target uses real QMK matrix/report/layer/EEPROM/Caps Word processing with extracted callbacks; unrelated OLED/private and disabled-feature setters are stubbed. Physical USB/host, full OLED/macro/OS/split behavior remain unverified.
- Fresh explicit Helios build passed with the existing serial-LTO warning. Standard suites passed: 61 basic and 47 Caps Word tests, with 5 existing skips. Preservation review confirmed every other layer entry, layer ID, EEPROM field layout, feature rules, renderer and font unchanged. Timing/split configuration remains unchanged except the already agreed Caps Word activation gate.
- Candidate UF2: 108,032 bytes; SHA-256 `f45d74ef8a44fa329c4c596fd4bc13e45cc3e1efa49918ba1a90c2a9c4fc29bd`. Previous checksums are historical.
- Extended temporary target: `/tmp/mo-parentheses-review-native-target`; logs `/tmp/mo-parentheses-{before,after,build,suites}.log`. To rerun while available, copy it to `tests/mo_review_temp` and run `make test:mo_review_temp`. Extracted code/bindings are snapshots; regenerate after changes. No durable test was added.
- Hardware acceptance pending: on a German Linux/Windows host, hold Lower and type `()` from the existing positions, release and type plain letters without stuck Shift. Earlier repairs and macOS remain hardware-unverified. INPUT-02 stays partially open.
- The user authorized committing and pushing the reviewed QMK changes to their own fork after passing source checks. Submission branch: `fix/lily58-mo-german-input` at `origin` (`moritzschw/qmk_firmware`), based on the existing local `a57eb19539`. The newer fork master is not overwritten or merged. No flashing or EEPROM reset is included; parent repository work remains separate.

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

### Progress: item 15 / pinned upstream integration (2026-12-04)

Merged fork master `2b499d0e5c`, then QMK `261e936c14` on a separate integration
branch; all five personal firmware files preserved byte for byte and the 15-line
key-lock extension retained. Updated only upstream-selected clean dependencies.
Helios build, 61 basic tests (5 existing skips), 47 Caps Word tests, 9 tap-dance
tests and 35 custom checks passed. The custom target is now durable with generated
source fixtures. The old mappings fail 9 negative-control cases. See
[INTEGRATION.md](INTEGRATION.md) for precise revisions, commands, limitations and
hardware acceptance. No firmware flash or EEPROM reset; no other input fix selected.

### Progress: item 16 / OLED-01 (2026-12-06)

Renderer compilation is conditional on OLED support. Shared state and behavior
callbacks (including layers, leader, privacy and Caps Word) are always compiled;
only OLED initialization, rendering, key-history collection and display API calls
are guarded. With OLED disabled the four display controls are consumed as no-ops.
No bindings, EEPROM fields, timing or OS-adaptation logic changed. The OLED-enabled
keymap text is identical after evaluating OLED guards and ignoring whitespace.

The original OLED-disabled build failed in render.c. Both explicit Helios builds
now pass, with OLED enabled and `-e OLED_ENABLE=no`. Native suites pass: 37 custom,
61 basic (5 existing skips), 47 Caps Word and 9 tap-dance tests. The custom target
now extracts the actual layer callback and checks both tri-layer combinations and
no-output display controls with OLED absent. Full firmware builds compile actual
callbacks; native tests retain their documented stubs and hardware limitations.
No other findings were repaired; hardware acceptance remains pending. No firmware
flash or EEPROM reset performed for this repair.
