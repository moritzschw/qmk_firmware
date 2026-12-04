# Lily58 mo upstream integration — December 4, 2026

## Scope and history

Branch: `integration/lily58-mo-upstream`. Repair baseline:
`84b4c49ce577574d9d5e58f6dd01e4d6d9bac5f6` on the preserved
`fix/lily58-mo-german-input` branch. The integration first merges the fork's
`origin/master` at `2b499d0e5cbff39da7db0f58137be36af31ef055`, then QMK upstream
`261e936c14c7b732a2fd6c9bd2a5ac4f405a987f` (November 26). Both merges were
conflict-free. No rebase or history rewrite is involved. Neither master branch
is changed by publishing this branch. See live Git history for final merge identity.

The personal `keymap.c`, `config.h`, `rules.mk`, `render.c` and `myfont.c` match
repair commit `84b4c49ce5` byte for byte. All six German symbol repairs, persistent
layout/reset behavior, Caps Word permission/punctuation and one-shot status remain
intact. Timing and EEPROM field layout are unchanged. QMK's updated Lily58 metadata
uses the Pro Micro development-board definition; the explicit Helios build still
selects the RP2040 converter.

The only personal core delta against the pinned upstream remains the original
15 added key-lock callback lines. Upstream's full-bitmap cancellation fix is
retained. Callback aggregate status, declarations, one-shot translation and cancel
notifications remain the recorded LOCK-01 through LOCK-04 limitations; no extra
behavior repair was folded into this merge.

Only three dependency worktrees needed updating, all previously clean:

- `lib/chibios`: `6170ddf92d55be54c89b708d1882eea229edeb2c`.
- `lib/chibios-contrib`: `5a9ad82b6ba4f649cdb800e8c2bbc9be2d3ce767`.
- `lib/googletest`: `6910c9d9165801d8827d628cb72eb7ea9dd538c5`.

Other dependency revisions are unchanged. These are upstream's exact gitlinks,
not independently chosen upgrades.

## Validation and reproducibility

Executed from the QMK root:

```sh
qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios
make test:basic test:caps_word test:tap_dance
python3 tests/lily58_mo/generate.py
make test:lily58_mo
```

Helios build passed. Standard suites passed: 61 basic tests with 5 existing skips,
47 Caps Word tests, and 9 tap-dance tests. All 35 custom tests passed, including
the prior 31 callback/report checks plus actual German umlaut/right-Ctrl mod-tap
tap/hold paths, key-lock callback events and cancellation across all four bitmap
words. The new speculative-hold option is not enabled by this keymap.

A negative control restored only the old punctuation callback and six original
symbol entries in generated test fixtures: exactly 9 relevant tests failed, with
26 passing. Regenerating current fixtures restored all 35 to passing. No production
source was changed for the negative control. Logs are temporarily at
`/tmp/mo-integration-{build,suites,custom,negative}.log`.

The previous `/tmp` review target was absent. Its coverage is now retained in
[tests/lily58_mo](../../../../tests/lily58_mo/README.md), with a source-extraction
step that regenerates ignored fixtures. It uses real QMK matrix/report/layer,
EEPROM emulation, Caps Word, tap dance and key-lock processing. Unrelated OLED,
private operations and disabled-feature setters are stubs. It does not execute
full custom display, macros, host detection, split transport, USB or host character
translation. Hook calls and emulated saved-layer reloads do not establish reconnect
behavior. The cancellation check covers internal masking, not host release of
already-sent keys.

Recorded integrated pre-commit UF2: 108,032 bytes, SHA-256
`bc10dd8f6019732ed9fa7ffd5460891555ec8d9c70adf74cf3fd970a3f9a264f`.
Build metadata can change on subsequent builds; record their hashes separately.
This is a candidate, not an installed-firmware backup.

Preservation checks passed for all five personal firmware files. Scoped whitespace
checks pass for integration-owned changes and retained callbacks. A blanket merge
diff check reports inherited whitespace in upstream docs/other keyboards; existing
personal files also have historical blank lines at EOF. These were left unchanged.
Parent documentation links/metadata and impact checks pass; mapping is partial.

## Acceptance and continuation

Source integration is complete on this branch; hardware acceptance remains pending.
Before promoting it, verify German typing/symbols and ordinary typing after release,
Caps Word permission/gesture/punctuation and reconnect, persistent layout selection,
right-Ctrl mod-tap, lock/unlock, and primary/secondary OLED agreement on the available
hosts. USB/split/display and host-specific behavior require physical checks.
Fresh/reset-default acceptance requires a separately agreed EEPROM reset.

No firmware flash or EEPROM reset is included. OS adaptation and unsolicited
startup `z` remain deferred; userspace migration is a later scope. Known
OLED-disabled-build and lint failures were not repaired or freshly re-tested.
Keep both source branches until physical acceptance. The parent repository's
submodule pointer and keyboard records need their own scoped submission.
