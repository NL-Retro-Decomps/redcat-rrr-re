"""Write port/orig/rrr_data.c: what RRR.EXE's modules share but none of its decompiled source files defines. In
the original build the linker places these by address (reverse-engineering/tools/link/); here they get their
starting values from the program's data.

Needs .work/le/rrr (see AGENTS.md setup).
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'reverse-engineering', 'tools'))
from lelib import Image  # noqa: E402

VARS = [  # type, name, address, sizes; a table runs up to the next thing the program has there
    ('int', 'view_size', 0x55fb8), ('int', 'finished0', 0x55fbc), ('int', 'player_bounced', 0x55fc4),
    ('int', 'rocket_fired', 0x55fc8), ('int', 'boost_used', 0x55fcc), ('int', 'key_forward', 0x55fd0),
    ('int', 'key_back', 0x55fd4), ('int', 'key_right', 0x55fd8), ('int', 'key_left', 0x55fdc),
    ('int', 'player_drives', 0x55fe0), ('int', 'rocket_key', 0x55fe4), ('int', 'boost_key', 0x55fe8),
    ('int', 'wait2', 0x55fec), ('int', 'finished2', 0x55ff0), ('int', 'bull_bounced', 0x55ff4),
    ('int', 'bull_drives', 0x55ff8), ('int', 'bull_brakes', 0x55ffc), ('int', 'bull_turns_right', 0x56000),
    ('int', 'bull_turns_left', 0x56004), ('int', 'bull_no_limiter', 0x56008), ('int', 'bull_may_act', 0x5600c),
    ('int', 'wait4', 0x56010), ('int', 'finished4', 0x56014), ('int', 'muis_drives', 0x56018), ('int', 'muis_brakes', 0x5601c),
    ('int', 'muis_turns_right', 0x56020), ('int', 'muis_turns_left', 0x56024), ('int', 'muis_no_limiter', 0x56028),
    ('int', 'muis_may_act', 0x5602c), ('int', 'steer_tbl', 0x56030, 3, 3), ('int', 'scroll_step_x', 0x56060),
    ('int', 'scroll_step_y', 0x56064), ('int', 'stuck2', 0x56070), ('int', 'stuck4', 0x56074),
    ('int', 'crash0', 0x56078), ('int', 'crash4', 0x5607c), ('int', 'crash2', 0x56080),
    ('int', 'anims_inited', 0x57a58), ('int', 'free_objects', 0x57a5c),
    ('int', 'module_table', 0x57c30, 6, 4), ('struct script', 'script2', 0x57c90, 23, 30),
    ('struct script', 'script4', 0x5bd40, 23, 30), ('int', 'joy_on', 0x5fdf0), ('int', 'view_tiles_w', 0x60044),
    ('int', 'view_tiles_h', 0x60048), ('int', 'tracks', 0x6c970, 4), ('int', 'snd_fx2', 0x6c980, 34),
    ('char', 'newfilename', 0x6ca08, 200), ('char', 'buffer1', 0x6cad0, 144), ('char', 'buffer2', 0x6cb60, 144),
    ('int', 'stereo', 0x6fc50),
    ('int', 'music_on', 0x6fc58), ('int', 'map_no', 0x6fc5c),
    ('short', 'rwm_volume2', 0x6fc60), ('short', 'rwm_volume1', 0x6fc62), ('short', 'rwm_volume_setp', 0x6fc64),
    ('short', 'rwm_geluid', 0x6fc66), ('int', 'order_head', 0x70f8c),
    ('unsigned char *', 'trans', 0x70f90), ('struct waypoint', 'waypoint0', 0x70f94, 150),
    ('int', 'waypoint_index0', 0x71444), ('int', 'waypoint_count0', 0x71448), ('int', 'keymap', 0x7144c, 7),
    ('struct waypoint', 'waypoint2', 0x71468, 150), ('int', 'bull_puff_count', 0x71918),
    ('int', 'waypoint_count2', 0x7191c), ('int', 'waypoint_index2', 0x71920),
    ('struct waypoint', 'waypoint4', 0x71924, 150), ('int', 'waypoint_count4', 0x71dd4),
    ('int', 'waypoint_index4', 0x71dd8),
    ('int', 'cos_tbl', 0x73de0, 32), ('int', 'sin_tbl', 0x73e60, 32),
    ('int', 'dir_tbl', 0x73ee0, 33, 33), ('char', 'anim_ind_path', 0x74fe4, 200),
    ('char', 'anim_img_path', 0x750ac, 200), ('int', 'player_puff_count', 0x75174),
    ('struct rrrio', 'rrrio', 0x75178), ('int', 'joymap', 0x753a0, 4), ('struct high', 'high', 0x753b0, 10),
    ('int', 'tile_y', 0x7f978), ('int', 'tile_x', 0x7f97c), ('int', 'scroll_y', 0x7f980), ('int', 'scroll_x', 0x7f984),
    ('unsigned char', 'black_pal', 0x7f988, 768), ('void *', 'local_smk_ptr', 0x7fc88), ('FILE *', 'smk_fp', 0x7fc8c),
]
SIZE = {'int': 4, 'char': 1, 'unsigned char': 1, 'short': 2,
        'struct order': 16, 'struct waypoint': 8, 'struct script': 24, 'struct rrrio': 0x228, 'struct high': 38}
SETS = ['object_anims', 'rc_drive_anims', 'bull_drive_anims', 'muis_drive_anims', 'rc_crash_anims',
        'bull_crash_anims', 'muis_crash_anims']     # each ends at -1, the next one follows
SETS_AT, ANIMS_AT = 0x57620, 0x57798


def rows(items, per, pad='    '):
    return [pad + ', '.join(items[i:i + per]) + ',' for i in range(0, len(items), per)]


def variables(im):
    end = im.data_base + len(im.data)
    out = []
    for t, name, at, *dims in VARS:
        n = SIZE.get(t, 4)
        for d in dims:
            n *= d
        raw = im.read(at, min(n, max(0, end - at))) if at < end else b''    # past the file's data: zero
        raw = (raw or b'').ljust(n, b'\0')
        what = t + ('' if t.endswith('*') else ' ') + name + ''.join('[%d]' % d for d in dims)
        if not any(raw):
            out.append('%s;' % what)
            continue
        if t == 'struct script':        # one list per map; most entries are not used
            e = [struct.unpack('<6i', raw[i:i + 24]) for i in range(0, n, 24)]
            out += ['%s = {' % what] + rows(['[%d][%d] = { %s }' % (i // dims[1], i % dims[1], ', '.join(map(str, v)))
                                            for i, v in enumerate(e) if any(v)], 2) + ['};']
            continue
        assert t in ('int', 'short'), (name, raw[:64])
        v = [str(x[0]) for x in struct.iter_unpack({'int': '<i', 'short': '<h'}[t], raw)]
        if not dims:
            out.append('%s = %s;' % (what, v[0]))
        elif len(dims) == 1:
            out += ['%s = {' % what] + rows(v, 16) + ['};']
        else:
            out += ['%s = {' % what] + ['    { %s },' % ', '.join(v[i:i + dims[1]])
                                       for i in range(0, len(v), dims[1])] + ['};']
    return out


def animations(im):
    out, at = [], SETS_AT
    for name in SETS:
        v = []
        while not v or v[-1] != -1:
            v.append(struct.unpack('<i', im.read(at, 4))[0])
            at += 4
        out += ['int %s[] = {' % name] + rows([str(x) for x in v], 20) + ['};']
    assert at == ANIMS_AT, hex(at)
    anims = []
    while True:
        count, used, steps = struct.unpack('<hhI', im.read(ANIMS_AT + 8 * len(anims), 8))
        if count == -1 or used == -1:
            break
        anims.append((count, used, steps))
    for i, (n, _, steps) in enumerate(anims):
        s = ['{ %d, %d }' % struct.unpack('<hh', im.read(steps + 4 * k, 4)) for k in range(n)]
        out += ['static struct animstep anim%d[%d] = {' % (i, n)] + rows(s, 8) + ['};']
    out.append('struct animset anim_list[%d] = {' % (len(anims) + 1))
    out += rows(['{ %d, %d, anim%d }' % (c, u, i) for i, (c, u, _) in enumerate(anims)] + ['{ %d, %d, 0 }' % (count, used)], 5)
    return out + ['};']


def main():
    im = Image('rrr')
    out = ['/* Generated by port/tools/gen_race_data.py from RRR.EXE. What its modules share but none of its decompiled',
           '   source files defines: in the original build the linker places these by address. */',
           '#include "rrr.h"', ''] + variables(im)
    assert not any(im.read(0x6cbf0, 0x70f8c - 0x6cbf0) or b'') and not any(im.read(0x71ddc, 0x73de0 - 0x71ddc) or b'')
    stages = [struct.unpack('<5i', im.read(0x57b8c + 20 * i, 20)) for i in range(-1, 6)]
    out += ['', '/* The game counts on what lies beside these tables (rrr.h). */',
            'static struct {',
            '    struct body bodies[306];        /* 0x6cbf0 */',
            '    struct stats stats[3];          /* 0x6fbc0 */',
            '    int stereo_;                    /* the real ones are above: nothing gets at them from here */',
            '    int sound;                      /* 0x6fc54 */',
            '    int others[5];',
            '    struct order order[306];        /* 0x6fc6c */',
            '} moving;',
            'struct body *const bodies = moving.bodies;', 'struct stats *const stats = moving.stats;',
            'struct order *const order = moving.order;', 'int *const sound_enabled_at = &moving.sound;', '',
            'static struct {',
            '    int puffs;                      /* 0x71ddc */',
            '    int turn_tbl[32][32];           /* 0x71de0 */',
            '    int merge_tbl[32][32];          /* 0x72de0 */',
            '} turning;',
            'int *const muis_puff_count_at = &turning.puffs;',
            'int (*const turn_tbl)[32] = turning.turn_tbl, (*const merge_tbl)[32] = turning.merge_tbl;', '',
            'static int stages[7][5] = {         /* 0x57b78: hud.c\'s last drawn values, then the table */'
            ] + ['    { %s },' % ', '.join(map(str, x)) for x in stages] + ['};', 'int (*const stage_table)[5] = stages + 1;']
    out += ['', '/* raceanim.c: the images each part of the race needs, and its animations */'] + animations(im)
    out += ['', '/* main.c calls it so: the same function, but with an int argc */',
            'int main_sound_init(int argc, char **argv) { return install_sound_manager((short)argc, argv); }']
    dst = os.path.join(HERE, '..', 'orig', 'rrr_data.c')
    open(dst, 'w').write('\n'.join(out) + '\n')
    print('%d lines -> %s' % (len(out), os.path.relpath(dst)))


if __name__ == '__main__':
    main()
