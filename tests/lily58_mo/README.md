# Lily58 mo native regression checks

From the QMK repository root:

```sh
python3 tests/lily58_mo/generate.py
make test:lily58_mo
```

Run the generator after every production edit, and before the first build in a
fresh checkout. It writes ignored `subject.c`, `subject.h`, `bindings.h` and
`config.h` snapshots from `keyboards/lily58/keymaps/mo`. The C++ tests are retained
in Git. Extraction expects the current function and layer structure and fails if
known row/mod-tap shapes change. Review the extractor whenever source structure
changes; it is a tailored extractor, not a general C parser.

The target compiles actual extracted event, settings, Caps Word and startup/reset
callbacks, permission controls, selector definitions and tap-dance actions. It uses
QMK's real matrix/report processing, layer/persistence handling, emulated EEPROM,
Caps Word engine and key-lock core. It tests:

- Both tri-layer combinations and consumed display controls without OLED.
- Active and inactive German punctuation, continuation and termination.
- Six repaired Lower symbol bindings, modifier release and normal typing.
- Caps Word permission persistence, exact gesture masks, startup settings and reset.
- Three persistent base selectors, one-shot controls, tap dances and Caps Lock.
- Shift inversion, timeout and one Shift+Backspace/Delete release sequence.
- Actual German umlaut/right-Ctrl mod-tap in tap and hold paths.
- Retained key-lock callback events and upstream cancellation across all four
  words of the key-state bitmap.

OLED/private operations and the two disabled-feature setters are stubs. The target
does not execute the full keymap, renderer, host-detection callback, macros, leader,
split transport, USB or host character translation. Direct hook calls and emulated
saved-layer reloads do not establish physical reconnect behavior. Cancellation
checks internal event masking; they do not prove host release of previously sent
keys. Callback checks preserve existing event semantics and do not resolve the
known aggregate lock-status or one-shot translation findings.

Keyboard behavior, split display agreement and supported hosts require physical
acceptance. Keep those results distinct from this suite and the standard suites:

```sh
qmk compile -kb lily58/rev1 -km mo -e CONVERT_TO=helios
make test:basic test:caps_word test:tap_dance
```
