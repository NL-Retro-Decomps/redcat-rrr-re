/* reken_gen's own names for the two functions that let the pupil play: their definitions are put
   aside and their calls go to the test. handlemodule3(void) and handlemodule4(int n) are the
   definitions, handlemodule3() and handlemodule4(i) the calls. */
#define handlemodule3(a) GEN3_##a
#define GEN3_void        unused_handlemodule3(void)
#define GEN3_            gen_play3()
#define handlemodule4(a) GEN4_##a)
#define GEN4_int         unused_handlemodule4(int
#define GEN4_i           gen_play4(i
