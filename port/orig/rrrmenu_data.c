/* What RRRMENU.EXE's modules share but none of its decompiled source files defines: in the original build the
   linker places these by address (reverse-engineering/tools/link/). */
#include "rrrmenu.h"

int view_tiles_w, view_tiles_h;
struct high high[10];

unsigned char black_pal[768];           /* src/lib/smacker.c's */
void *local_smk_ptr;
FILE *smk_fp;
