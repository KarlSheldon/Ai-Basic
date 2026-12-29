#include "abasic.h"
#include "gfx.h"
#include "ide.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char cap_buf[65536];
static size_t cap_len = 0;

static void cap_out(void *ctx, const char *s, size_t n)
{
    (void)ctx;
    if (cap_len + n < sizeof(cap_buf) - 1) {
        memcpy(cap_buf + cap_len, s, n);
        cap_len += n;
        cap_buf[cap_len] = '\0';
    }
}

static void reset_cap(void)
{
    cap_len = 0;
    cap_buf[0] = '\0';
}

static AbState *new_test_state(void)
{
    AbState *st = ab_create();
    assert(st != NULL);
    st->io_ctx = NULL;
    st->out_fn = cap_out;
    reset_cap();
    return st;
}

static void test_math_and_errata_r85(void)
{
    AbState *st = new_test_state();
    assert(ab_exec_immediate(st, "10 PRINT (ATN(.5774))*(180/PI)") == 0);
    assert(ab_run_program(st, 0, 1) == 0);
    assert(strstr(cap_buf, "30.0021369781408") != NULL);

    reset_cap();
    assert(ab_exec_immediate(st, "PRINT TAN(PI/4)") == 0);
    assert(fabs(strtod(cap_buf, NULL) - 1.0) < 1e-9);

    /* Operator precedence: ^, unary -, *, /, \, MOD, +, -, relational, NOT/AND/OR/XOR/EQV/IMP */
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT 2^3, 17\\5, 17 MOD 5, (3=3), (1 EQV 1), (0 IMP 1)") == 0);
    assert(strstr(cap_buf, "8") != NULL && strstr(cap_buf, "3") != NULL && strstr(cap_buf, "2") != NULL);
    assert(strstr(cap_buf, "-1") != NULL);

    ab_destroy(st);
    printf("PASS: math, precedence, Errata R-84/R-85\n");
}

static void test_strings_and_print_using(void)
{
    AbState *st = new_test_state();
    assert(ab_exec_immediate(st, "A$=\"STAIR\"+CHR$(10)+SPACE$(5)+\"STEP\"") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT LEN(A$)") == 0);
    assert(strstr(cap_buf, "15") != NULL);

    /* Errata R-48: trailing minus format */
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT USING \"##.##-\"; -12.34") == 0);
    assert(strstr(cap_buf, "12.34-") != NULL);

    /* REPLACE$ statement */
    assert(ab_exec_immediate(st, "B$=\"HELLO WORLD\"") == 0);
    assert(ab_exec_immediate(st, "REPLACE$(B$,7,5)=\"AMIGA\"") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT B$") == 0);
    assert(strstr(cap_buf, "HELLO AMIGA") != NULL);

    /* Errata R-148: VARPTR string descriptor header */
    assert(ab_exec_immediate(st, "L$=\"graphics.library\"+CHR$(0)") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT PEEK_W(VARPTR(L$))") == 0);
    assert(strstr(cap_buf, "17") != NULL);

    /* Binary conversions (big-endian round-trip) */
    assert(ab_exec_immediate(st, "X% = CVI(MKI$(68060))") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT X%") == 0);
    assert(strstr(cap_buf, "68060") != NULL);

    assert(ab_exec_immediate(st, "Y# = CVD(MKD$(123.456789#))") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT Y#") == 0);
    assert(strstr(cap_buf, "123.456789") != NULL);

    ab_destroy(st);
    printf("PASS: strings, PRINT USING (R-48), REPLACE$, VARPTR (R-148), big-endian CV*/MK*\n");
}

static void test_swap_and_errata_r34(void)
{
    AbState *st = new_test_state();
    assert(ab_exec_immediate(st, "DIM A%(3) : A%(0)=11 : A%(1)=22 : SWAP A%(0),A%(1)") == 0);
    reset_cap();
    assert(ab_exec_immediate(st, "PRINT A%(0);A%(1)") == 0);
    assert(strstr(cap_buf, "22") != NULL && strstr(cap_buf, "11") != NULL);

    /* Whole array SWAP must fail (Errata R-34) */
    st->suppress_stderr = 1;
    assert(ab_exec_immediate(st, "DIM B%(3) : SWAP A%(),B%()") < 0);
    assert(st->last_err == ERR_ILLEGAL_FUNC);
    st->suppress_stderr = 0;

    ab_destroy(st);
    printf("PASS: SWAP elements and whole-array rejection (R-34)\n");
}

static void test_flow_def_fn_and_errors(void)
{
    AbState *st = new_test_state();
    ab_prog_set_line(st, 10, "DEF FNSQ(X) = X * X + 1");
    ab_prog_set_line(st, 20, "SUM = 0 : I = 1");
    ab_prog_set_line(st, 30, "WHILE I <= 5");
    ab_prog_set_line(st, 40, "  SUM = SUM + FNSQ(I)");
    ab_prog_set_line(st, 50, "  I = I + 1");
    ab_prog_set_line(st, 60, "WEND");
    ab_prog_set_line(st, 70, "PRINT \"SUM=\"; SUM");
    ab_prog_set_line(st, 80, "READ A$, B% : PRINT A$; B%");
    ab_prog_set_line(st, 90, "DATA \"AMIGA\", 1200");
    ab_prog_set_line(st, 100, "ON ERROR GOTO 200");
    ab_prog_set_line(st, 110, "ERROR 11");
    ab_prog_set_line(st, 120, "END");
    ab_prog_set_line(st, 200, "PRINT \"TRAP ERR=\"; ERR; \"ERL=\"; ERL; \"MSG=\"; ERR$");
    ab_prog_set_line(st, 210, "END");
    assert(ab_run_program(st, 0, 1) == 0);
    assert(strstr(cap_buf, "SUM= 60") != NULL);
    assert(strstr(cap_buf, "AMIGA 1200") != NULL);
    assert(strstr(cap_buf, "TRAP ERR= 11") != NULL);
    assert(strstr(cap_buf, "Divide by zero") != NULL);

    /* RENUMBER check */
    assert(ab_prog_renumber(st, 100, 0, 10) == 0);
    assert(st->lines[0].lineno == 100);
    assert(strstr(st->lines[9].text, "220") != NULL);

    /* Debug BREAK + CONT */
    ab_prog_clear(st);
    ab_prog_set_line(st, 10, "X = 1");
    ab_prog_set_line(st, 20, "X = 2");
    ab_prog_set_line(st, 30, "PRINT \"DONE X=\"; X");
    ab_exec_immediate(st, "BREAK 20");
    reset_cap();
    assert(ab_run_program(st, 0, 1) == 0);
    assert(st->paused == 1);
    assert(ab_cont_program(st) == 0);
    assert(strstr(cap_buf, "DONE X= 2") != NULL);

    ab_destroy(st);
    printf("PASS: WHILE/WEND, DEF FN, DATA/READ, ON ERROR, RENUMBER, BREAK/CONT\n");
}

static void test_file_io_and_bsave(void)
{
    AbState *st = new_test_state();
    ab_prog_set_line(st, 10, "OPEN \"O\", #1, \"/tmp/ab_t_seq.txt\"");
    ab_prog_set_line(st, 20, "PRINT #1, \"ALPHA\"");
    ab_prog_set_line(st, 30, "CLOSE #1");
    ab_prog_set_line(st, 40, "APPEND #1, \"/tmp/ab_t_seq.txt\"");
    ab_prog_set_line(st, 50, "PRINT #1, \"BETA\"");
    ab_prog_set_line(st, 60, "CLOSE #1");
    ab_prog_set_line(st, 70, "OPEN \"I\", #1, \"/tmp/ab_t_seq.txt\"");
    ab_prog_set_line(st, 80, "LINE INPUT #1, A$ : LINE INPUT #1, B$");
    ab_prog_set_line(st, 90, "CLOSE #1 : PRINT A$; \"/\"; B$");
    ab_prog_set_line(st, 100, "OPEN \"R\", #2, \"/tmp/ab_t_rnd.dat\", 16");
    ab_prog_set_line(st, 110, "FIELD #2, 12 AS N$, 4 AS V$");
    ab_prog_set_line(st, 120, "LSET N$ = \"A4000\" : LSET V$ = MKI$(68060) : RPUT #2, 1");
    ab_prog_set_line(st, 130, "LSET N$ = \"\" : RGET #2, 1");
    ab_prog_set_line(st, 140, "PRINT LEFT$(N$,5); \"=\"; CVI(V$)");
    ab_prog_set_line(st, 150, "CLOSE #2");
    ab_prog_set_line(st, 160, "SCRATCH \"/tmp/ab_t_seq.txt\"");
    ab_prog_set_line(st, 170, "SCRATCH \"/tmp/ab_t_rnd.dat\"");
    ab_prog_set_line(st, 180, "END");
    assert(ab_run_program(st, 0, 1) == 0);
    assert(strstr(cap_buf, "ALPHA/BETA") != NULL);
    assert(strstr(cap_buf, "A4000= 68060") != NULL);

    /* CHDIR updates current_dir (Errata R-142) */
    assert(ab_file_chdir(st, "/tmp") == 0);
    assert(strcmp(st->current_dir, "/tmp") == 0);

    /* BSAVE / BLOAD 12-byte header */
    {
        uint8_t src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        uint8_t dst[8] = {0};
        assert(ab_file_bsave(st, "/tmp/ab_t_bin.dat", (uintptr_t)src, 8) == 0);
        assert(ab_file_bload(st, "/tmp/ab_t_bin.dat", (uintptr_t)dst) == 0);
        assert(memcmp(src, dst, 8) == 0);
        remove("/tmp/ab_t_bin.dat");
    }

    ab_destroy(st);
    printf("PASS: sequential/random file I/O, RGET#/RPUT# (R-167), CHDIR (R-142), BSAVE/BLOAD\n");
}

static void test_graphics_and_ide(void)
{
    AbState *st = new_test_state();
    assert(ab_prog_load(st, "examples/graphics_demo.bas", 0, 1) == 0);
    assert(ab_run_program(st, 0, 1) == 0);
    assert(st->gfx != NULL && st->gfx->fb != NULL);
    /* Verify circle center filled with pen 5 (orange) */
    assert(gfx_get_pixel(st->gfx, 220, 70) == 5);
    assert(ab_exec_immediate(st, "P% = PIXEL(220, 70)") == 0);
    {
        AbVar *pv = ab_var_find(st, "P%");
        assert(pv != NULL && pv->scalar.i == 5);
    }
    assert(gfx_save_ppm(st->gfx, "/tmp/test_abasic_gfx.ppm") == 0);

    /* Verify FONT clears screen (Errata R-105) */
    assert(ab_exec_immediate(st, "PENA 3 : PENB 0 : DRAW (10,10) : FONT 1") == 0);
    assert(gfx_get_pixel(st->gfx, 10, 10) == 0);

    /* Verify BOX omitting first corner uses cursor (Errata R-100) */
    assert(ab_exec_immediate(st, "PENA 6 : LOCATE (5,5) : BOX (15,15), 1") == 0);
    assert(gfx_get_pixel(st->gfx, 10, 10) == 6);

    /* Verify shapes_demo (SSHAPE/GSHAPE/MAT AREA/WINDOW/CMD) */
    assert(ab_prog_load(st, "examples/shapes_demo.bas", 0, 1) == 0);
    assert(ab_run_program(st, 0, 1) == 0);
    assert(gfx_get_pixel(st->gfx, 50, 40) == 5);

    /* Verify IDE buffer & rendering */
    {
        GfxContext *ig = gfx_create_context(640, 480, 8);
        IdeState ide;
        GfxEvent ev;
        gfx_plat_open(ig, GFX_DISPLAY_RTG, 640, 480, 8, 1, "Test IDE", NULL, 0);
        ide_init_state(&ide, st, ig);
        ide_render(&ide);
        assert(gfx_save_ppm(ig, "/tmp/test_abasic_ide.ppm") == 0);
        /* Toggle theme & Help dialog */
        memset(&ev, 0, sizeof(ev));
        ev.type = GFX_EVT_KEY; ev.key = GFX_KEY_F1;
        ide_handle_event(&ide, &ev);
        assert(ide.dialog == IDE_DLG_HELP);
        ide_render(&ide);
        gfx_plat_close(ig);
        gfx_destroy_context(ig);
    }

    ab_destroy(st);
    printf("PASS: graphics rasterizer, Errata R-100/R-105, SSHAPE/GSHAPE/WINDOW/CMD, IDE render\n");
}

static void test_sound_and_speech(void)
{
    AbState *st = new_test_state();
    assert(ab_prog_load(st, "examples/sound_demo.bas", 0, 1) == 0);
    assert(ab_run_program(st, 0, 1) == 0);
    assert(strstr(cap_buf, "Assigned sound channel: 0") != NULL);
    assert(strstr(cap_buf, "HEHLOW") != NULL);
    ab_destroy(st);
    printf("PASS: sound/WAVE/VOLUME/AUDIO/INPLAY, TRANSLATE$ (R-134), NARRATE\n");
}

static void test_errata_program(void)
{
    AbState *st = new_test_state();
    assert(ab_prog_load(st, "examples/errata_tests.bas", 0, 1) == 0);
    assert(ab_run_program(st, 0, 1) == 0);
    assert(strstr(cap_buf, "PASS: ALL REV-A ERRATA CHECKS PASSED") != NULL);
    ab_destroy(st);
    printf("PASS: examples/errata_tests.bas\n");
}

int main(void)
{
    ab_sys_init();
    test_math_and_errata_r85();
    test_strings_and_print_using();
    test_swap_and_errata_r34();
    test_flow_def_fn_and_errors();
    test_file_io_and_bsave();
    test_graphics_and_ide();
    test_sound_and_speech();
    test_errata_program();
    ab_sys_shutdown();
    printf("ALL HOST REGRESSION TESTS PASSED!\n");
    return 0;
}
