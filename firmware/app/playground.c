/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M12 Part 1 stub: THEORY PLAYGROUND's frame (M11's THEORY is removed). Included by ui.c after btview.c. */
static void pg_enter(void)
{
    bt_enter();
    pg.on = 1;
    pg.sel = 0;
    pg.sv.prog = bt.prog, pg.sv.style = bt.style, pg.sv.structure = bt.structure, pg.sv.key = bt.key, pg.sv.cplx = bt.cplx;
    pg.sv.kit = bt.kit, pg.sv.bpm = bt.bpm, pg.sv.sound_ref = bt.sound_ref, pg.sv.bpm_turned = bt.bpm_turned;
    player_stats.mode = 4;
    ui.view = V_TLIST;
    ui.redraw = 1;
}

static void pg_leave(void)
{
    pg.on = 0;
    bt.prog = pg.sv.prog, bt.style = pg.sv.style, bt.structure = pg.sv.structure, bt.key = pg.sv.key, bt.cplx = pg.sv.cplx;
    bt.kit = pg.sv.kit, bt.bpm = pg.sv.bpm, bt.sound_ref = pg.sv.sound_ref, bt.bpm_turned = pg.sv.bpm_turned;
    bt.w_prog = bt.prog, bt.w_style = bt.style, bt.w_structure = bt.structure, bt.w_cplx = bt.cplx, bt.w_key = bt.key;
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
}

static void pg_key(uint32_t note) { (void)note; }
static void pg_input(uint32_t down, uint32_t now) { (void)down, (void)now; }
static void pg_frame(uint32_t now) { (void)now; }
static void pg_tick(uint32_t now) { (void)now; }

static void pg_list_input(uint32_t down)
{
    int32_t d = plat_enc(EN_SELECT), e;
    for (e = 0; e < (int32_t)NE; e++)
        if (e != EN_SELECT)
            (void)plat_enc((uint32_t)e);
    if (d)
        pg.sel = (uint8_t)clamp((int32_t)pg.sel + d, 0, 2), ui.redraw = 1;
    if (down >> B_HOME & 1u)
        mode_leave();
}

static void draw_pg_list(void)
{
    cv_begin(240, 32, C_BLACK);
    cv_text(6, 4, &FONT_B, "THEORY PLAYGROUND", C_HI);
    cv_blit(0, 0);
}
