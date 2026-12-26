/* automato.c - Davilex SOUNDLIB (C:\PROTMOD\SOUNDLIB\wc32\mod\automato.c): the "automaton" that walks
   a pattern of steps and picks the sample to play. rrr_libmap.tsv's `soundlib` rows for this module in
   RRR.EXE: set_pattern 0x354cb-0x35524, clear_repeats 0x35524-0x3553a, reset_repeats 0x3553a-0x3555d,
   init_automaton 0x3555d-0x355d2 and advance_pattern 0x355d2-0x35614; all bytes equal REKEN's copy
   (evidence reken). All five are in this file, so the module is complete. REKEN's debug info also
   lists next_tick_ (1:0x20276) straight after advance_pattern_; RRR's 257 bytes at 0x35614 differ from
   REKEN's copy but equal Kleurboek's RKLEUR.EXE next_tick_ byte for byte (2026-12-05, docs/research/
   discoveries.md "Sibling Davilex titles"), so it is the sixth function here.
   REKEN's debug info writes every name with a trailing `_`: these are Watcom register calls, arguments
   in EAX, EDX, EBX, ECX (MATCHING.md section 2), result in EAX.
   The two globals are REKEN's names (wdbg.py globals for REKEN.EXE): automato.c's own _errorvalue at
   REKEN 2:0x2bde8 = RRR 0x84df4 (the only global of the module besides... the module's other writes are
   to tracker.c's _error at REKEN 2:0x2be04 = RRR 0x84ec8, set to 0..8 by tracker.c's functions
   0x3b988-0x3c000 and here to 6, 5 and 0). The RRR addresses come from the function bytes themselves:
   0x354d9 `mov dword [0x84df4],-1` and 0x354e3 `mov dword [0x84ec8],6` are REKEN's 0x3513b/0x35145
   writing 0x6bde8/0x6be04, byte-identical apart from the data base (REKEN's data object base 0x40000,
   RRR's 0x60000-range data object). */

/* The two structures, sized from the displacements these five functions use (CONFIRMED for the
   packing: WCC 10.5/-3r with no -Zp packs structs at 1 byte - a probe struct
   `{ unsigned char a[129]; long b; long c; }` compiles to `mov dword [eax+0x81],1` and
   `[eax+0x85]`, .work/pi/probe/pack). Field names other than the ones the bytes fix are ours. */
typedef struct pattern {
    short n;                    /* 0x00 number of steps */
    short limit;                /* 0x02 compared against b[i] */
    short unused04;             /* 0x04 */
    unsigned char b[128];       /* 0x06 per-step sample number */
    long base;                  /* 0x86 sample-table address, + 1536 * b[i] picks the entry */
} pattern;

typedef struct automaton {
    short step;                 /* 0x00 current step */
    short row;                  /* 0x02 */
    long notes;                 /* 0x04 sample address for the current step */
    pattern *pattern;           /* 0x08 */
    unsigned char repeat[129];  /* 0x0C one flag per step (+1: repeat[n] is set) */
    long tick;                  /* 0x8D */
    long speed;                 /* 0x91 set to 6 by init_automaton */
    long tempo;                 /* 0x95 set to 0x7d by init_automaton */
    long flags;                 /* 0x99 */
    long new_speed;             /* 0x9D next_tick: a speed request (< 0x20 a tick length, else tempo) */
    long break_row;             /* 0xA1 next_tick: row after advance_pattern (flag 2) */
    long jump_step;             /* 0xA5 next_tick: the step to jump to (flag 4) */
    long pad[4];                /* 0xA9-0xB5, not touched here */
    long loop_step;             /* 0xB9 */
    long loop_row;              /* 0xBD */
    long loop_count;            /* 0xC1 */
} automaton;

long errorvalue;   /* 0x84df4, REKEN's automato.c _errorvalue */
extern long error;        /* 0x84ec8, REKEN's tracker.c _error */

/* CONFIRMED (2026-11-30, .work/pi/set_pattern/v.py): the two error paths are written as two separate
   guards and WCC merges them into the game's one copy - `if (step >= a->pattern->n) { errorvalue = -1;
   error = 6; return; }` then, after the body's own test, the same three statements again; that is where
   the body's backward `jge 0x354d9` comes from. The step is a `short` local (the 16-bit compare
   `cmp bx,word [edx]` at 0x354d4, `movsx ebx,bx` 0x354f1 for the index) and the per-step sample number
   an `int` local read before the repeat store (0x354f4 `movzx ecx,byte [edx+ebx+6]`, then the store
   0x354f9, then the 32-bit compare with `limit` 0x35505); `b * 1536` is the game's `shl/sub/shl 9` chain
   at 0x35509-0x35512. The positive-test forms (`if (step < n) {...} errorvalue = -1;`) keep the body
   first and cost 13-40 rows. */
static void set_pattern(automaton *a)
{
    short step = a->step;

    if (step >= a->pattern->n) {
        errorvalue = -1;
        error = 6;
        return;
    }
    {
        int i = step;
        int b = a->pattern->b[i];
        a->repeat[i] = 1;
        if (b >= a->pattern->limit) {
            errorvalue = -1;
            error = 6;
            return;
        }
        a->notes = a->pattern->base + b * 1536;
    }
}

/* MATCH 2026-12-13 (22 bytes, all fixups agree): a `long j` copy of i and a `for` loop. The long copy
   makes WCC save and relocate ECX as the game does (`push ecx; mov ecx,eax` = a, the dead
   `mov eax,edx`, `lea eax,[edx+ecx]`), and the `for` gives the rotated loop (entry `jmp`, bottom
   `cmp edx,ebx; jle`). Compiled on its own (a decomp scratch) the lea's base/index order differed
   ([edx+ecx] against the game's [ecx+edx]); in its module it is the game's. Was: a 7-row SKIP after
   ~45 spellings (src/nearmiss.txt). */
static void clear_repeats(automaton *a, int i, int n)
{
    long j = i;
    for (; j <= n; j++)
        a->repeat[j] = 0;
}

static void reset_repeats(automaton *a)
{
    clear_repeats(a, 0, a->pattern->n);
    a->repeat[a->pattern->n] = 1;
}

void init_automaton(automaton *a, char *data)
{
    a->step = 0;
    a->loop_step = 0;
    a->loop_row = 0;
    a->loop_count = 0;
    a->pattern = (pattern *)(data + 0x635);
    reset_repeats(a);
    a->row = 0;
    a->tick = 0;
    a->speed = 6;
    a->tempo = 0x7d;
    a->flags = 0;
    error = 0;
    set_pattern(a);
}

/* CONFIRMED (2026-11-30, .work/pi/advance_pattern/v.py): the pattern pointer is read into a local at
   the top - `pattern *p = a->pattern;` - and WCC then copies the parameter to EDX and takes the pointer
   in EAX (0x355d4 `mov edx,eax`, 0x355d6 `mov eax,[eax+8]`), so the pointer load sits before the
   16-bit `inc word [edx]` of a->step and the compare re-reads step into BX (`mov bx,[edx]` 0x355dc,
   `cmp bx,word [eax]` 0x355df); without the local the inc comes first and EAX is never freed (3 rows).
   `if (++a->step >= p->n)` compiles to the same bytes, so the statement split is unproven. */
static void advance_pattern(automaton *a)
{
    pattern *p = a->pattern;

    a->step++;
    if (a->step >= p->n)
        a->step = 0;
    if (a->repeat[a->step]) {
        error = 5;
        reset_repeats(a);
    }
    set_pattern(a);
    a->row = 0;
}

/* 0x35614. next_tick (CONFIRMED: RKLEUR's automato.c `next_tick_`, 257 bytes byte-identical; REKEN's
   copy differs). One tick of the automaton: a pending speed request in new_speed (flag 1) sets tempo or
   speed, the ticks per row; when the counter tick reaches speed it restarts and the bits of flags pick the
   step - 8 jump to loop_step (clearing the repeats between), 4 jump to jump_step, 2 advance and take break_row, else
   count row up to 0x40 and advance - then flags is cleared. Flag 8's and 2's row stores share one
   `mov [ecx+2],dx` (0x356b4). */
void next_tick(automaton *a)
{
    if ((a->flags & 1) && a->new_speed != 0) {
        if (a->new_speed >= 0x20)
            a->tempo = a->new_speed;
        else if (a->new_speed != 0) {
            a->speed = a->new_speed;
            a->tempo = 0x7d;
        }
    }
    if (++a->tick >= a->speed) {
        a->tick = 0;
        if (a->flags & 8) {
            clear_repeats(a, a->loop_step, a->step);
            a->step = a->loop_step;
            set_pattern(a);
            a->row = a->loop_row;
        } else if (a->flags & 4) {
            a->step = a->jump_step;
            set_pattern(a);
            a->row = 0;
        } else if (a->flags & 2) {
            advance_pattern(a);
            a->row = a->break_row;
        } else if (++a->row >= 0x40)
            advance_pattern(a);
        a->flags = 0;
    }
}
