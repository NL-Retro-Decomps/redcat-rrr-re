/* player.c - Davilex SOUNDLIB (C:\PROTMOD\SOUNDLIB\wc32\mod\player.c): the MOD player - it turns one
   pattern row of the "automaton" (src/lib/automato.c) into notes and hands the samples to audio.c.
   rrr_libmap.tsv's `soundlib` rows for this module in RRR.EXE (all byte-equal REKEN's copy, evidence
   reken): init_channel 0x2b4bf-0x2b52b, mod_init_player 0x2b52b-0x2b550, setup_effect
   0x2b550-0x2b5ff, adjust_sync 0x2b5ff-0x2b613, mod_play_once 0x2b613-0x2b6a5, mod_poll_song
   0x2b6b8-0x2b6fa, mod_get_snd_buffer_size 0x2b6fa-0x2b70f, mod_play_song 0x2b70f-0x2b79b.
   Between mod_play_once and mod_poll_song REKEN has mod_toggle_suspension_ (13 bytes) and
   mod_set_suspend_ (6), which fill RRR's gap 0x2b6a5-0x2b6b8 exactly; with them the module is one run.
   REKEN writes every function name with a trailing `_`: Watcom register calls, arguments in EAX, EDX,
   EBX, ECX (MATCHING.md section 2), result in EAX.
   The module's data globals: REKEN's names, mapped by role rather than by order - RRR's layout puts
   `_voices` first (see the extern block). CONFIRMED mapping: REKEN's byte-identical copy of these
   functions reads its own data addresses (disasm.py on .work/le/reken.obj1.bin at 0x28050, 0x28113,
   0x281b8 - the same instructions, only the data base differs: REKEN's object 2 starts at 0x40000,
   RRR's at 0x50000) and wdbg.py names each of those addresses in REKEN. Only `_voices` sits at a
   different place in the run: REKEN has _channel, _VSYNC, _info, _voices at 2:0x2bce0/0x2bce4/0x2bce8
   /0x2bcec, RRR has voices, channel, VSYNC, info at 0x84ca4/0x84ca8/0x84cac/0x84cb0. `_chan` is the
   four 0x5c-byte channels at RRR 0x84b34 (0x170 bytes = REKEN's 2:0x2bb70-0x2bbce0 gap exactly) and
   `_eval` the 16 effect-handler pointers at 0x84af4 (0x40 = REKEN's 2:0x2bb30-0x2bb70).
   All eight functions here MATCH: mod_init_player, adjust_sync, mod_poll_song,
   mod_get_snd_buffer_size and mod_play_song on the first draft with no variant, init_channel and
   mod_play_once after one vbatch batch each (.work/pi/init_channel/v.py 7 variants,
   .work/pi/mod_play_once/v.py 11), setup_effect with register pins (2026-12-17). */

/* The three structures, sized from the displacements these functions use. WCC 10.5 -3r packs structs
   at 1 byte (probe .work/pi/probe/pack, recorded for automato.c), so the sizes below follow from the
   code: the channel array steps 0x5c (0x2b773 `imul eax,[0x84ca8],0x5c`, 0x2b630 `add edi,0x5c`), the
   instrument table steps 0x31 (0x2b55e `imul edx,edx,0x31`), and a note record steps 6 (0x2b660
   `imul edx,edx,6` while 0x2b67c adds 0x180 = 64 * 6 per channel). Field names other than what the
   bytes fix are ours. */
typedef struct instrument {
    unsigned char pad[0x25];        /* 0x00 sample data and length, read by audio.c */
    short volume;                   /* 0x25 -> set_current_volume */
    short finetune;                 /* 0x27 -> channel.finetune, an index into pitch_table's rows */
    unsigned char pad2[8];          /* 0x29 */
} instrument;                       /* 0x31 = 49 */

typedef struct note {
    unsigned char instrument;       /* 0x00 instrument number, 0 = keep the current one */
    unsigned char effect;           /* 0x01 effect number, indexes eval[] */
    unsigned char param;            /* 0x02 -> automaton.effect_arg (the effect's argument) */
    unsigned char note;             /* 0x03 pitch index, 0xfe = "use period instead" */
    short period;                   /* 0x04 */
} note;                             /* 6 */

typedef struct channel_s {
    instrument *ins;                /* 0x00 current instrument record */
    int state, pos, step;           /* 0x04 cleared by init_channel */
    int finetune;                   /* 0x10 instrument->finetune, row index into pitch_table */
    int volume, pitch, played_pitch; /* 0x14, 0x18; 0x1c is never touched here */
    int note;                       /* 0x20 init_channel's 0xfe */
    int pad24[4];                   /* 0x24-0x30, not touched here */
    int vibrato_pos, vibrato_depth, slide, porta_target, porta_delta; /* 0x34-0x44 cleared by init_channel */
    int volume_delta, vibrato_delta; /* 0x48, 0x4c */
    int pad50[2];                   /* 0x50, 0x54, not touched here */
    void (*handler)(struct channel_s *c); /* 0x58 the per-tick effect handler; init_channel and
                                           setup_effect set it to do_nothing */
} channel_s;                        /* 0x5c */

/* The automaton, as src/lib/automato.c lays it out (same displacements: step 0x00, row 0x02, notes 0x04,
   pattern 0x08, repeat[129] 0x0c, tick 0x8d, speed 0x91, tempo 0x95, flags 0x99). player.c adds the three
   fields automato.c left in its pad[7]: note_nr gets note->note, note_pitch the pitch and effect_arg note->param
   (0x2b58c, 0x2b5ad, 0x2b5bb). */
typedef struct automaton {
    short step;                     /* 0x00 */
    short row;                      /* 0x02 row within the pattern's note table */
    note *notes;                    /* 0x04 automato.c's "sample address for the current step";
                                       player.c indexes it as notes[channel_s * 64 + row] */
    struct pattern *pattern;        /* 0x08 */
    unsigned char repeat[129];      /* 0x0c */
    int tick;                       /* 0x8d mod_play_once: nonzero = no new note this tick */
    int speed;                      /* 0x91 init_automaton: 6 */
    int tempo;                      /* 0x95 init_automaton: 0x7d = 125 */
    int flags;                      /* 0x99 bit 0x10 = "only run the handlers" */
    int new_speed, break_row, jump_step, unused_a9; /* 0x9d-0xa9 */
    int note_pitch;                 /* 0xad pitch for the current note, 0 = no note */
    int note_nr;                    /* 0xb1 note number of the current note, 0xfe = none */
    int effect_arg;                 /* 0xb5 effect argument */
    int loop_step, loop_row, loop_count; /* 0xb9-0xc1, automato.c's three */
} automaton;

/* The module's globals, REKEN's names (see the head comment for the evidence). All of them are
   `unknown`-free: each is written only by these functions. */
static channel_s chan[4];             /* 0x84b34, REKEN's _chan */
static int channel;                 /* 0x84ca8, REKEN's _channel: mod_play_song's loop counter */
static int VSYNC;                   /* 0x84cac, REKEN's _VSYNC: adjust_sync's result */
static char *info;                  /* 0x84cb0, REKEN's _info: mod_play_song's song + 0x635 */
static int resample_number;         /* 0x84cb8, REKEN's _resample_number */
static int frequency;               /* 0x84cb4, REKEN's _frequency */
static automaton a;                 /* 0x84cbc, REKEN's _a */
int poller = 0;                         /* 0x60460, REKEN's _poller (adjacent pair with the next one) */
static int mod_suspended = 0;           /* 0x60464, REKEN's _mod_suspended */
void (*eval[16])(automaton *a, channel_s *c, int effect); /* 0x84af4, REKEN's _eval */
#ifdef REKEN
static instrument *voices;          /* REKEN 0x6bcec */
#endif

/* Other modules. */
extern int pitch_table[];           /* 0x6a4f8, notes.c, REKEN's _pitch_table: 84 dwords per row */
extern void setup_audio(void);                  /* 0x2a621, audio.c */
extern void mod_init_tables(int freq, int n);   /* 0x2a281, audio.c; the game zeroes EDX for it */
extern void mod_init_effects(void (**t)(automaton *, channel_s *, int)); /* 0x353f0, commands.c:
                                       REKEN's mod_init_effects_, 1:0x20052 - it fills t[0..15] */
extern void do_nothing(channel_s *c);             /* 0x34ef2, commands.c: REKEN lists do_nothing_ and
                                       set_nothing_ at 1:0x1fb54, whose bytes are one `ret` */
extern void next_tick(automaton *a);            /* 0x35614, REKEN's automato.c next_tick_ (1:0x20276),
                                       straight after advance_pattern_; an `unknown` row here */
extern void mod_resample(channel_s *c, int n);    /* 0x2a331, audio.c */
extern void mod_resample_silence(int n);        /* 0x2a562, audio.c (its EAX is the count: 0x2a566
                                       `mov ecx,eax` and 0x2a5a7 `cmp edx,ecx`) */
extern void mod_reset_ouput_buffer(void);       /* 0x2a2ad, REKEN's audio.c mod_reset_ouput_buffer_
                                       (1:0x16d93 - REKEN's spelling, with the typo); its `unknown`
                                       row writes 0x60444, audio.c's output-buffer index */
extern void reset_note(channel_s *c, int note, int pitch);   /* 0x2a5d4, audio.c */
extern void set_current_volume(channel_s *c, int volume);      /* 0x2a609, audio.c */
extern void init_automaton(automaton *a, char *data);          /* 0x3555d, automato.c */
extern void debugmsg(const char *fmt, ...);                    /* 0x1f063, WINLIB rctools.c */

/* CONFIRMED (2026-11-29, .work/pi/init_channel/v.py): the pitch assignment is the second statement, not
   the last - `c->ins = ins; c->finetune = ins->finetune;` and then the fifteen zero/handler stores. WCC hoists
   the load (`movsx edx,word [edx+0x27]` 0x2b4c1: EDX is the parameter register and dies there) and sinks
   the store (`mov [eax+0x10],edx` 0x2b527). A `short`/`int` local for the pitch puts the load first and
   costs 7-39 rows; the instrument's field is `short` (the movsx) and the channel's `pitch` 32-bit. */
static void init_channel(channel_s *c, instrument *ins)
{
    c->ins = ins;
    c->finetune = ins->finetune;
    c->state = 0;
    c->pos = 0;
    c->step = 0;
    c->volume = 0;
    c->pitch = 0;
    c->note = 0xfe;
    c->vibrato_pos = 0;
    c->vibrato_depth = 0;
    c->slide = 0;
    c->porta_target = 0;
    c->porta_delta = 0;
    c->volume_delta = 0;
    c->vibrato_delta = 0;
    c->handler = do_nothing;
}

/* RRR.EXE has voices ahead of channel, so there it was declared later in the file than in REKEN.EXE's
   build (MATCHING.md, "The order of global variables in _BSS"). Here, or before setup_effect. */
#ifndef REKEN
static instrument *voices;          /* 0x84ca4, REKEN's _voices (REKEN has it after _info) */
#endif

void mod_init_player(int freq)
{
    setup_audio();
    frequency = freq;
    mod_init_tables(freq, 0);
    mod_init_effects(eval);
}

/* MATCH 2026-12-17 (was 17 rows, 191 bytes against the game's 175). The game keeps the instrument
   number in EDX (`movzx edx,byte [ebx]` 0x2b557, `imul edx,edx,0x31` 0x2b55e) and `n->note` in EAX
   across its three uses (0x2b588-0x2b5a0) where plain locals were spilled, and copies `n->effect`
   to EBX for the call (0x2b5e7). The empty `#pragma aux` force_* functions pin those registers. The
   effect table is reached as `chan - 0x40` (0x84b34 - 0x40 = 0x84af4, `_eval`); with it the module's
   address check goes from 38 to 46 agreeing targets; the 20 plain spellings and two permuter jobs before this are in
   src/nearmiss.txt. */
int force_eax(int);
int force_ebx(int);
int force_edx(int);
#pragma aux force_eax = "" parm [eax] value [eax];
#pragma aux force_ebx = "" parm [ebx] value [ebx];
#pragma aux force_edx = "" parm [edx] value [edx];

static void setup_effect(channel_s *c, automaton *a, note *n)
{
    int nr;
    int v;
    int effect;
    nr = force_edx(n->instrument);
    if (nr) {
        nr = force_edx(nr * 0x31);
        c->ins = (instrument *)((char *)(instrument *)force_eax((int)voices) + nr);
        c->finetune = *(short *)((char *)(instrument *)force_eax((int)voices) + nr + 0x27);
        set_current_volume(c, *(short *)((char *)(instrument *)force_eax((int)voices) + nr + 0x25));
    }
    v = force_eax(n->note);
    a->note_nr = v;
    if (v != 0xfe)
        a->note_pitch = (pitch_table + c->finetune * 84)[v];
    else
        a->note_pitch = n->period;
    effect = n->effect;
    a->effect_arg = n->param;
    if (a->note_pitch && effect != 3 && effect != 5)
        reset_note(c, a->note_nr, a->note_pitch);
    {
        int e = force_ebx(effect);
        c->handler = do_nothing;
        ((void (**)(automaton *, channel_s *))((char *)chan - 0x40))[e](a, c);
    }
}

static void adjust_sync(int freq, int speed)
{
    VSYNC = freq * 125 / speed;
}

/* CONFIRMED (2026-11-29, .work/pi/mod_play_once/v.py): the second loop tests `!a->tick`, so the
   setup_effect arm is the fall-through and the handler arm the jump target (0x2b654 `jne 0x2b670`). The
   test the other way round keeps both arms but swaps them (10 rows), and every other form of the note
   address is worse: `&a->notes[i * 64 + a->row]` 9, a `note *np` local 7, terms swapped 5-19. The plain sum
   `a->notes + i * 64 + a->row` is what gives the game's `mov edx,[ecx+4]` + `lea ebx,[edx+ebp]`
   (0x2b656/0x2b659), its i * 64 strength-reduced into the loop's `add ebp,0x180` (0x2b67c). */
static void mod_play_once(automaton *a)
{
    int i;

    if (a->flags & 0x10) {
        for (i = 0; i < 4; i++)
            chan[i].handler(&chan[i]);
    } else {
        for (i = 0; i < 4; i++) {
            if (!a->tick)
                setup_effect(&chan[i], a, a->notes + i * 64 + a->row);
            else
                chan[i].handler(&chan[i]);
        }
    }
    next_tick(a);
    mod_resample(chan, resample_number);
}

/* 0x2b6a5 and 0x2b6b2: REKEN's names; toggle runs into set_suspend's store */
void mod_toggle_suspension(void)
{
    mod_suspended = !mod_suspended;
}

void mod_set_suspend(int suspend)
{
    mod_suspended = suspend;
}

/* The caller passes 1 in EAX (tracker.c 0x3a500 `mov eax,1`); nothing here reads it, and the
   `push edx` at 0x2b6b8 is WCC's 4-byte frame slot for EDX as the loop counter, not a parameter:
   `void f10(void) { int i; for (i = 0; i < 25; i++) g(); }` compiles to the same prologue and
   epilogue in the scratch probe .work/pi/scratch/T.C. Whether the original took a parameter is
   SPECULATIVE. */
void mod_poll_song(void)
{
    int i;

    if (mod_suspended) {
        for (i = 0; i < 25; i++)
            mod_resample_silence(resample_number);
        mod_reset_ouput_buffer();
    } else {
        for (i = 0; i < 25; i++)
            mod_play_once(&a);
        mod_reset_ouput_buffer();
        poller++;
    }
}

/* The `push edx`/`pop edx` at 0x2b6fa/0x2b70d is WCC's one-slot frame, not a parameter (GOTCHAS).
   The multiply is the three-operand `imul edx, dword [VSYNC], 0x19` at 0x2b6fb and the divide the
   signed `sar edx,0x1f` + `idiv dword [0x84d51]` at 0x2b704-0x2b707, so the result of `VSYNC * 25`
   really is divided by a.tempo (0x84d51 = a + 0x95), not shifted. */
int mod_get_snd_buffer_size(void)
{
    return VSYNC * 25 / a.tempo;
}

/* EAX = the song block, EDX = the speed (0x2b710 `mov ebx,edx`, back into EDX for adjust_sync at
   0x2b738). What the bytes fix: info = song + 0x635 and voices = song + 0x15 come first, both from
   `lea` on the EAX parameter (0x2b712/0x2b71e), and init_automaton then gets EAX = &a, EDX = song
   (0x2b727/0x2b729 - the parameter is copied to EDX only after the two stores). The channel loop
   re-reads the global counter and the global voices pointer every round (0x2b773 `imul eax,
   [0x84ca8],0x5c`, 0x2b77a `mov edx,[0x84ca4]`), has no entry test and its test after the increment
   (0x2b790 `cmp dword [0x84ca8],4; jl 0x2b773`), which is a `do {} while` over the global. */
void mod_play_song(char *song, int speed)
{
    info = song + 0x635;
    voices = (instrument *)(song + 0x15);
    init_automaton(&a, song);
    adjust_sync(frequency, speed);
    resample_number = VSYNC / a.tempo;
    debugmsg("resample :%d (%d)\n", resample_number, VSYNC);
    channel = 0;
    do {
        init_channel(&chan[channel], voices);
        channel++;
    } while (channel < 4);
}
