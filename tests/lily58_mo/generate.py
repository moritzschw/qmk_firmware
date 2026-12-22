from pathlib import Path
import re

TARGET = Path(__file__).resolve().parent
ROOT = TARGET.parents[1]
KEYMAP = ROOT / 'keyboards/lily58/keymaps/mo'
source = (KEYMAP / 'keymap.c').read_text()


def function(name):
    match = re.search(r'^(?:bool|void|layer_state_t) ' + name + r'\([^\n]*\)\s*\{', source, re.M)
    if match is None:
        raise ValueError(f'Cannot extract {name}')
    end = match.end()
    depth = 1
    while depth:
        if source[end] == '{':
            depth += 1
        elif source[end] == '}':
            depth -= 1
        end += 1
    return source[match.start():end]


header = source[source.index('typedef union {'):source.index('// TODO: OLED_ENABLE')]
header = header.replace('user_config_t user_config;', 'extern user_config_t user_config;')
header += source[source.index('enum my_keycodes'):source.index('#define RAISE')]
header += '\n'.join(re.findall(r'^#define PERM_.*', source, re.M)) + '\n'
header += '''extern bool capsword_enabled, capsword_active, oneshot_enabled;
void setCapsWord(bool, bool);
void setOneShot(bool, bool);
'''
(TARGET / 'subject.h').write_text('#pragma once\n#include "quantum.h"\n#include "keymap_german.h"\n' + header)
subject = '''#include "subject.h"
user_config_t user_config;
bool capsword_enabled = true, capsword_active = false, oneshot_enabled = true;
uint8_t mod_state;
void togglePrivate(void) {}
void oled_on(void) {}
void oled_off(void) {}
uint8_t oled_get_brightness(void) { return 1; }
void oled_set_brightness(uint8_t b) {}
'''
subject += source[source.index('enum {\n    TD_LSFT_CAPS'):source.index('const uint16_t PROGMEM keymaps')].split('/*---')[0]
subject += '\n'.join(function(name) for name in (
    'setOneShot', 'setCapsWord', 'caps_word_set_user', 'caps_word_press_user',
    'process_record_user', 'keyboard_post_init_user', 'eeconfig_init_user', 'layer_state_set_user'))
(TARGET / 'subject.c').write_text(subject)
config = (KEYMAP / 'config.h').read_text()
(TARGET / 'config.h').write_text('#pragma once\n#include "test_common.h"\n' + '\n'.join(
    re.findall(r'^#define (?:QUICK_TAP_TERM|TAPPING_TERM|ONESHOT_TAP_TOGGLE|ONESHOT_TIMEOUT|CAPS_WORD_INVERT_ON_SHIFT).*', config, re.M)) + '\n')
row = source.split('[_LOWER] = LAYOUT(', 1)[1].splitlines()[2].split(',')
assert len(row) == 13, 'Lower symbol-row shape changed; review extraction'
(TARGET / 'bindings.h').write_text('\n'.join(
    '#define SYMBOL_' + str(i) + ' ' + row[j].strip()
    for i, j in enumerate([2, 3, 7, 8, 9, 10])) + '\n')
qwertz = source.split('[_QWERTZ] = LAYOUT(', 1)[1].split('\n),', 1)[0]
mod_taps = re.findall(r'RCTL_T\([^)]*\)', qwertz)
assert len(mod_taps) == 1, 'QWERTZ mod-tap shape changed; review extraction'
with (TARGET / 'bindings.h').open('a') as output:
    output.write('#define UMLAUT_MOD_TAP ' + mod_taps[0] + '\n')
fn = source.split('[_FN] = LAYOUT(', 1)[1].splitlines()
positions = [(1, 2), (1, 3), (2, 3), (3, 0), (3, 3), (4, 2), (4, 3)]
with (TARGET / 'bindings.h').open('a') as output:
    keys = [fn[row].split(',')[col].strip() for row, col in positions]
    output.write('#define DISABLED_FN_KEYS ' + ', '.join(keys) + '\n')
print('Regenerated Lily58 mo native subject, config and bindings from current source')
