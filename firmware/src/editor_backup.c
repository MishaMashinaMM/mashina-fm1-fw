/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Complete musical archive: no raw addresses are accepted. Small objects are staged
 * in main-loop RAM and fully validated before the existing A/B commit path writes.
 * Ids 32..34 (Felucca's user sample slots) are gone with the slots (JIANT has none).
 * Id 8 (the FM6 patch bank of 1.0..1.0.2) is listed empty since 1.0.3; a PUT of it from an older archive moves its
 * patches into the user presets restored before it (ids 6, 7), as the first boot after the update does (up_fm6.c).
 * Id 9 is the user presets' FM6 patches (up_fm6.c), appended in 1.0.3.
 * (JIANT) Id 10 is the song index (song_chain.c: every song's rows and scenes), ids 40..71 every song's sections
 * (40 + 4 x song + section: the current song's from RAM, the others read from flash as they are asked for, into the
 * storage driver's own buffer: no RAM of their own). Ids 2..5 stay the current song's sections, as before.
 */
#define ED_BK_SONG 40u                /* (JIANT) the first song section's id */
static const uint8_t ED_BK_IDS[11 + NSONG * 4u] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71};
_Static_assert(NSONG == 8u && sizeof(song_index_t) <= sizeof proj_wire_u.raw, "the songs' ids, the index staged");
static int proj_store_len(uint32_t len);
/* the flash object of song s's section k (storage.c: song 1 the four project slots) */
static uint32_t ed_bk_song_obj(uint32_t s, uint32_t k) { return s ? OBJ_SONG1 + (s - 1u) * 4u + k : OBJ_PROJECT0 + k; }
#define ED_BK_N ((uint32_t)sizeof ED_BK_IDS)
#define ED_BK_MAX ((uint32_t)sizeof proj_wire_u.raw)
#define ED_BK_RAW (proj_wire_u.raw)  /* reuse the existing serialized main-loop scratch */
static uint8_t ed_bk_buf[256];       /* a PUT's chunk, unpacked */
_Static_assert(sizeof proj_wire_u.raw >= sizeof(upf_t) && sizeof proj_wire_u.raw >= sizeof(fm6_bank_t), "backup staging");
static persist_t ed_bk_settings;
static uint8_t ed_bk_valid, ed_bk_put, ed_bk_id, ed_bk_gen;
static uint32_t ed_bk_len, ed_bk_crc, ed_bk_pos, ed_bk_ms, ed_bk_usb;
static void ed_bk_u32(uint32_t n) { for (uint32_t i = 0; i < 5u; i++) ed_b((n >> (i * 7u)) & 127u); }
static uint32_t ed_bk_r32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 7 | (uint32_t)p[2] << 14 | (uint32_t)p[3] << 21 | (uint32_t)p[4] << 28;
}
static void ed_bk_pack(const uint8_t *p, uint32_t n)
{
    while (n) {
        uint32_t k = n > 7u ? 7u : n, mask = 0;
        for (uint32_t i = 0; i < k; i++) mask |= (uint32_t)(p[i] >> 7) << i;
        ed_b(mask);
        for (uint32_t i = 0; i < k; i++) ed_b(p[i]);
        p += k; n -= k;
    }
}
static const uint8_t *ed_bk_object(uint32_t id, uint32_t *len)
{
    *len = 0;
    if (id == 0u) {
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
        *len=MPR_MAX_RECORD; /* capture prepared it in ED_BK_RAW */
#else
        *len=sizeof(project_store_t);
#endif
        return ED_BK_RAW;
    }
    if (id == 1u) { *len = sizeof ed_bk_settings; return (const uint8_t *)&ed_bk_settings; }
    if (id >= 2u && id <= 5u) {
        if (project_used(id - 2u)) {
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
            *len=MPR_MAX_RECORD;
#else
            *len=sizeof proj_slot[0];
#endif
        }
        return (const uint8_t *)&proj_slot[id - 2u];
    }
    if (id == 6u || id == 7u) {
        if (up_bank[id - 6u].magic == UP_BANK_MAGIC) *len = sizeof up_bank[0];
        return (const uint8_t *)&up_bank[id - 6u];
    }
    if (id == 8u)                                   /* the retired FM6 patch bank: always empty */
        return ED_BK_RAW;
    if (id == 9u) {                                 /* the user presets' FM6 patches */
        if (upf_valid(&upf)) *len = sizeof upf;
        return (const uint8_t *)&upf;
    }
    if (id == 10u) {                                /* (JIANT) the song index, the current rows in it */
        song_idx.rows[song_cur] = chain_config;
        *len = sizeof song_idx;
        return (const uint8_t *)&song_idx;
    }
    if (id >= ED_BK_SONG && id < ED_BK_SONG + NSONG * 4u) {   /* (JIANT) a song's section */
        uint32_t s = (id - ED_BK_SONG) / 4u, k = (id - ED_BK_SONG) % 4u;
        if (s == song_cur) {
            if (project_used(k)) {
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
                *len=MPR_MAX_RECORD;
#else
                *len=sizeof proj_slot[0];
#endif
            }
            return (const uint8_t *)&proj_slot[k];
        }
#if FELUCCA_FLASH
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
        /* Other projects are read from their NEW 128KiB paired-sector bank,
         * never interpreted as the retired FUN* snapshot store. */
        if(!mprs_load(s*4u+k,st_buf) &&
           mpr_get32(st_buf)==MPR_MAGIC &&
           st_buf[4]==MPR_VERSION && st_buf[5]==k) {
            uint32_t body=(uint32_t)st_buf[6]|((uint32_t)st_buf[7]<<8);
            if(body<=MPR_MAX_SETTINGS &&
               mpr_get32(st_buf+28)==mpr_crc(st_buf,body))
                *len=MPR_MAX_RECORD;
        }
#else
        {
            st_hdr_t h;
            if (st_current(ed_bk_song_obj(s, k), &h) >= 0 && proj_store_len(h.len))
                *len = h.len;                       /* (its body in st_buf until the next flash access) */
        }
#endif
        return st_buf;
#else
        return ED_BK_RAW;                           /* (no flash: only the current song's) */
#endif
    }
    return 0;
}
static uint32_t ed_bk_capture(void)
{
    if (ed_flash_stop()) return 3;
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
    if(!mpr_capture_unsaved(proj_cur<4u?proj_cur:0u))return 2;
#else
    project_capture(&proj_scratch);
    if (!proj_pack((project_store_t *)ED_BK_RAW, &proj_scratch)) return 2;
#endif
    ed_bk_gen = ++proj_wire_gen;
#if FELUCCA_FLASH
    ed_bk_settings = persist_saved;                 /* fields absent from this build survive */
#else
    memset(&ed_bk_settings, 0, sizeof ed_bk_settings);
#endif
    settings_export(&ed_bk_settings);
    ed_bk_put = 0; ed_bk_valid = 1; ed_bk_usb = usb.resets;
    return 0;
}
static int ed_bk_panel_valid(const panel_t *p)
{
    uint32_t b = 0, e = 0;
    if (p->magic != PANEL_MAGIC) return 0;
    for (uint32_t i = 0; i < NB; i++) {
        if (p->btn[i] >= NB || (b & (1u << p->btn[i]))) return 0;
        b |= 1u << p->btn[i];
    }
    for (uint32_t i = 0; i < NE; i++) {
        if (p->enc[i] >= NE || (e & (1u << p->enc[i])) || (p->dir[i] != 1 && p->dir[i] != -1)) return 0;
        e |= 1u << p->enc[i];
    }
    return 1;
}
static uint32_t ed_bk_commit(void)
{
#if MASHINA_FLAT_PROJECTS
    /* The only retained old archive object is global PER6 settings.
     * No legacy section, index, live-music or preset-bank dispatch. */
    persist_t *p=(persist_t *)ED_BK_RAW;
    if(ed_bk_id!=1u || ed_bk_len!=sizeof *p || ed_bk_pos!=ed_bk_len ||
       st_crc32(ED_BK_RAW,ed_bk_len)!=ed_bk_crc ||
       p->magic!=PERSIST_MAGIC || !palette_stored_ok(p->palette) ||
       p->lowcut>2u || !leds_stored_ok(p->zoom) || !hold_stored_ok(p->bold) ||
       p->favorites.filter>1u || !ed_bk_panel_valid(&p->panel))return 2;
    for(uint32_t i=0;i<6u;i++)if(p->midi_rx[i]<1u || p->midi_rx[i]>16u)p->midi_rx[i]=(uint8_t)(i+1u);
    p->rx_reserved[0]=leveler_to_stored(leveler_from_stored(p->rx_reserved[0]));
    p->rx_reserved[1]=0;p->palette=palette_to_stored(UI_JIANT_INDEX);
    p->favorites.factory[15][20]=SKIN_AIR;
    if(!flash_ok || st_save(OBJ_SETTINGS,p,sizeof *p))return 4;
    memcpy(&ed_bk_settings,p,sizeof ed_bk_settings);
    settings_import(&ed_bk_settings,sizeof ed_bk_settings);
    panel_init();settings_init();palette_set(settings.palette);
    persist_saved=ed_bk_settings;persist_pending=0;
    sync_reload=1;ui.force=1;return 0;
#else
    uint8_t *raw = ED_BK_RAW;
    uint32_t obj;
    if (ed_bk_pos != ed_bk_len || st_crc32(raw, ed_bk_len) != ed_bk_crc) return 2;
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
    /* The old FUN* importer is intentionally NOT available under MPR1.
     * All 8x4 sections use reference-only records in compact flash banks.
     * The current live state (ID 0) is never persisted as a project. */
    if(ed_bk_id==0u ||
       (ed_bk_id>=2u && ed_bk_id<=5u) ||
       (ed_bk_id>=ED_BK_SONG && ed_bk_id<ED_BK_SONG+NSONG*4u)){
        uint32_t section=ed_bk_id==0u? (ed_bk_len?raw[5]:4u) :
                         ed_bk_id<=5u ? ed_bk_id-2u :
                         (ed_bk_id-ED_BK_SONG)%4u;
        uint32_t song_id=ed_bk_id<=5u?(uint32_t)song_cur:
                         (ed_bk_id-ED_BK_SONG)/4u;
        uint8_t refs[NTRK],name[PROJ_NAME_LEN];
        if(ed_bk_id==0u){
            if(ed_bk_len!=MPR_MAX_RECORD || mpr_restore_unsaved(raw))
                return 2;
            return 0;
        }
        if(ed_bk_len && (ed_bk_len!=MPR_MAX_RECORD ||
           !mpr_open_blob(raw,section,refs,name,0)))return 2;
#if FELUCCA_FLASH && FELUCCA_PROJECT_REFS_WRITE
        if(!flash_ok)return 4;
        if(!ed_bk_len)memset(raw,0,MPR_MAX_RECORD);
        if(mprs_save(song_id*4u+section,raw))return 4;
        if(song_id==song_cur){
            mpr_meta_invalidate(section);
            memcpy(proj_slot[section].raw,raw,MPR_MAX_RECORD);
            proj_wire_gen++;
            if(proj_cur==section)proj_cur=PROJ_NO_SLOT;
        }
        sync_reload=1;ui.force=1;
        return 0;
#else
        /* No partial RAM-only 'success': the browser must know a restore
         * cannot be persisted on this write-locked experimental firmware. */
        return 4;
#endif
    }
#endif
    if (ed_bk_id == 0u || (ed_bk_id >= 2u && ed_bk_id <= 5u)) {
        if (ed_bk_len && !proj_import(&proj_scratch, raw, (int)ed_bk_len)) return 2;
        if (ed_bk_len) {                            /* an older format becomes FUN9 inside its ranges */
            proj_bound(&proj_scratch);
            if (!proj_pack((project_store_t *)raw, &proj_scratch)) return 2;
            ed_bk_len = sizeof(project_store_t);
        }
        if (ed_bk_id == 0u) {
            if (!ed_bk_len) return 2;
            return project_restore_runtime(&proj_scratch) ? 2u : 0u;
        }
        obj = proj_obj(ed_bk_id - 2u);             /* (the current song's sections) */
    } else if (ed_bk_id == 1u) {
        persist_t *p = (persist_t *)raw;
#if MASHINA_SYNTH_ONLY
        int old4 = 0;
#else
        int old4 = ed_bk_len == PERSIST_V4_SIZE && p->magic == PERSIST_MAGIC_V4;
#endif
        if ((!old4 && (ed_bk_len != sizeof *p || p->magic != PERSIST_MAGIC)) || !palette_stored_ok(p->palette) ||
            p->lowcut > 2u || !leds_stored_ok(p->zoom) || !hold_stored_ok(p->bold) || p->favorites.filter > 1u || !ed_bk_panel_valid(&p->panel)) return 2;
        /* CRC and legacy fields validated first. No live changes on a failed write. */
        for (uint32_t i = 0; i < 6u; i++)
            if (old4 || p->midi_rx[i] < 1u || p->midi_rx[i] > 16u)
                p->midi_rx[i] = (uint8_t)(i + 1u);
        p->rx_reserved[0] = leveler_to_stored(leveler_from_stored(old4 ? 0u : p->rx_reserved[0]));
        p->rx_reserved[1] = 0;
        /* Normalize the staged record before its single write, without changing live state
         * until the write succeeds. Keep the historical layout and every unrelated byte. */
        p->palette = palette_to_stored(UI_JIANT_INDEX);
        p->favorites.factory[15][20] = SKIN_AIR;
        p->magic = PERSIST_MAGIC;
        ed_bk_len = sizeof *p;
        obj = OBJ_SETTINGS;
    } else if (ed_bk_id == 6u || ed_bk_id == 7u) {
        const up_bank_t *p = (const up_bank_t *)raw;
        if (ed_bk_len && (ed_bk_len != sizeof *p || p->magic != UP_BANK_MAGIC ||
            p->rsize != sizeof(up_rec_t) || p->nslot != UP_PER_BANK)) return 2;
#if MASHINA_SYNTH_ONLY
        if (ed_bk_len) for (uint32_t k=0;k<UP_PER_BANK;k++)
            if (p->r[k].used && !up_valid(&p->r[k])) return 2;
#endif
        /* Historical builds retain unknown records; production rejects incompatible records. */
        obj = OBJ_UPRESET0 + ed_bk_id - 6u;
    } else if (ed_bk_id == 8u) {                    /* an older archive's FM6 bank: into the restored user presets */
        if (!ed_bk_len) return 0;
#if MASHINA_SYNTH_ONLY
        return 2;
#else
        if (ed_bk_len != sizeof(fm6_bank_t) || !fm6_bank_valid((const fm6_bank_t *)raw)) return 2;
        upf_migrate((const fm6_bank_t *)raw);
        sync_reload = 1; ui.force = 1;
        return upf_save() == 2 ? 4u : 0u;
#endif
    } else if (ed_bk_id == 9u) {                    /* the user presets' FM6 patches (0: none) */
        const upf_t *u = (const upf_t *)raw;
        if (ed_bk_len && (ed_bk_len != sizeof *u || !upf_valid(u) || (u->used >> (UP_SLOTS - 1u) >> 1))) return 2;
        if (ed_bk_len) memcpy(&upf, raw, sizeof upf); else upf_empty();
        sync_reload = 1; ui.force = 1;
        return upf_save() == 2 ? 4u : 0u;           /* (a failed write keeps the restored RAM copy) */
    } else if (ed_bk_id == 10u) {                   /* (JIANT) the song index: rows and scenes; the current song stays */
        const song_index_t *p = (const song_index_t *)raw;
        uint32_t k;
        if (ed_bk_len != sizeof *p || p->magic != SONG_MAGIC ||
            p->version != 2u || p->cur >= NSONG) return 2;
        for (k = 0; k < NSONG; k++)
            if (!chain_valid(&p->rows[k])) return 2;
        obj = OBJ_SONGIDX;
    } else if (ed_bk_id >= ED_BK_SONG && ed_bk_id < ED_BK_SONG + NSONG * 4u) {   /* (JIANT) a song's section */
        uint32_t s = (ed_bk_id - ED_BK_SONG) / 4u, k = (ed_bk_id - ED_BK_SONG) % 4u;
        if (ed_bk_len) {                            /* an older format becomes today's */
            if (!proj_import(&proj_scratch, raw, (int)ed_bk_len)) return 2;
            proj_bound(&proj_scratch);
            if (!proj_pack((project_store_t *)raw, &proj_scratch)) return 2;
            ed_bk_len = sizeof(project_store_t);
        }
        obj = ed_bk_song_obj(s, k);
    } else return 1;
#if FELUCCA_FLASH
    if (!flash_ok || st_save(obj, raw, ed_bk_len)) return 4;
#else
    (void)obj;
#endif
    if (ed_bk_id == 10u) {
        uint8_t cur = song_cur;
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
        /* Clean-break full-device restore also restores the selected PROJECT.
         * The remaining 8xA-D objects arrive later in the archive. */
        cur = ((const song_index_t *)raw)->cur;
        song_cur = cur;
        for(uint32_t k=0;k<4u;k++){
            memset(proj_slot[k].raw,0,4u);
            proj_fetch(k);
        }
        proj_cur=PROJ_NO_SLOT;
#endif
        memcpy(&song_idx, raw, sizeof song_idx);
        song_idx.cur = cur;
        chain_config = song_idx.rows[cur];
        ui.song_row = 0;
    } else if (ed_bk_id >= ED_BK_SONG) {            /* (JIANT) a song's section: the current song's into RAM too */
        uint32_t s = (ed_bk_id - ED_BK_SONG) / 4u, k = (ed_bk_id - ED_BK_SONG) % 4u;
        if (s == song_cur) {
            memset(&proj_slot[k], 0, sizeof proj_slot[0]);
            if (proj_cur == k)
                proj_cur = PROJ_NO_SLOT;
            if (ed_bk_len) memcpy(&proj_slot[k], raw, ed_bk_len);
        }
    } else if (ed_bk_id >= 2u && ed_bk_id <= 5u) {
        memset(&proj_slot[ed_bk_id - 2u], 0, sizeof proj_slot[0]);
        if (proj_cur == ed_bk_id - 2u)
            proj_cur = PROJ_NO_SLOT;                     /* (another project there now: the music keeps its name) */
        if (ed_bk_len) memcpy(&proj_slot[ed_bk_id - 2u], raw, ed_bk_len);
    } else if (ed_bk_id == 1u) {
        memcpy(&ed_bk_settings, raw, sizeof ed_bk_settings);
        settings_import(&ed_bk_settings, sizeof ed_bk_settings);
        panel_init(); settings_init(); palette_set(settings.palette);
#if FELUCCA_FLASH
        persist_saved = ed_bk_settings; persist_pending = 0;
#endif
    } else {
        uint32_t b = ed_bk_id - 6u;
        memset(&up_bank[b], 0, sizeof up_bank[b]);
        if (ed_bk_len) memcpy(&up_bank[b], raw, ed_bk_len);
        up_bank_check(b, (int)ed_bk_len); up_gen++;
    }
    sync_reload = 1; ui.force = 1;
    return 0;
#endif
}
/* a project object's length: FUN9 (today's), FUN8 (before the DRUM lane levels, 1.0.x), FUN7 */
static int proj_store_len(uint32_t len)
{
#if defined(FELUCCA_PROJECT_REFS) && FELUCCA_PROJECT_REFS
    /* Clean-break archive: old embedded sound snapshots must never enter
     * the new project flash allocation. */
    return len == MPR_MAX_RECORD;
#else
    return len == sizeof(project_store_t) || len == PROJ_STORE_VA || len == PROJ_STORE_V9 || len == PROJ_STORE_V8 ||
           len == PROJ_STORE_V7;
#endif
}
static uint32_t ed_bk_write(const uint8_t *a, uint32_t n)
{
    /* the arguments first: a malformed request never stops the transport */
    if (n < 2u || a[0] > 3u || (a[1] > 10u && (a[1] < ED_BK_SONG || a[1] >= ED_BK_SONG + NSONG * 4u))) return 1;
    if (a[0] == 0u) {
        if (n != 12u || a[6] > 15u || a[11] > 15u) return 1;
        uint32_t len = ed_bk_r32(a + 2);
        if (len > ED_BK_MAX || (a[1] == 0u && !proj_store_len(len)) ||
            (a[1] == 1u && len != sizeof(persist_t) && len != PERSIST_V4_SIZE) ||
            (a[1] >= 2u && a[1] <= 5u && len && !proj_store_len(len)) ||
            ((a[1] == 6u || a[1] == 7u) && len && len != sizeof(up_bank_t)) ||
            (a[1] == 8u && len && len != sizeof(fm6_bank_t)) || (a[1] == 9u && len && len != sizeof(upf_t)) ||
            (a[1] == 10u && len != sizeof(song_index_t)) || (a[1] >= ED_BK_SONG && len && !proj_store_len(len))) return 1;
        if (ed_flash_stop()) return 3;
        ed_bk_valid = 0; ed_bk_put = 1; ed_bk_id = a[1]; ed_bk_len = len; ed_bk_gen = ++proj_wire_gen;
        ed_bk_crc = ed_bk_r32(a + 7); ed_bk_pos = 0;
        ed_bk_usb = usb.resets; ed_bk_ms = fm1_ms;
        return 0;
    }
    if (!ed_bk_put || ed_bk_id != a[1] || ed_bk_usb != usb.resets || fm1_ms - ed_bk_ms > 15000u ||
        ed_bk_gen != proj_wire_gen) {                 /* (a project save / load reused the staging RAM) */
        ed_bk_put = 0; return 5;
    }
    ed_bk_ms = fm1_ms;
    if (a[0] == 3u) { ed_bk_put = 0; return n == 2u ? 0u : 1u; }
    if (a[0] == 2u) {
        if (n != 2u) return 1;
        if (ed_flash_stop()) return 3;
        uint32_t rc = ed_bk_commit(); ed_bk_put = 0; return rc;
    }
    if (n < 9u || a[6] > 15u || ed_bk_r32(a + 2) != ed_bk_pos) return 1;
    uint32_t count = ed_unpack7(a + 7, n - 7u, ed_bk_buf, sizeof ed_bk_buf);
    if (!count || count > ed_bk_len - ed_bk_pos) return 1;
    if (ed_flash_stop()) return 3;
    memcpy(ED_BK_RAW + ed_bk_pos, ed_bk_buf, count); ed_bk_pos += count;
    return 0;
}
#if MASHINA_FLAT_PROJECTS
/* Distinct command range: old MPR1 clients must never overwrite these
 * self-contained snapshots. Only logical slots, never raw addresses. */
#define ED_FLAT_LIST 103u
#define ED_FLAT_GET 104u
#define ED_FLAT_PUT 105u
#define ED_FLAT_USER_PUT 106u
#define ED_FLAT_STATE_LIST 107u
#define ED_FLAT_STATE_GET 108u
#define ED_FLAT_STATE_PUT 109u
static uint32_t ed_flat_state_len,ed_flat_state_usb;
static uint8_t ed_flat_state_gen,ed_flat_state_valid;
static int ed_flat_settings_valid(const persist_t *p,uint32_t n)
{
    return n==sizeof *p && p->magic==PERSIST_MAGIC &&
        palette_stored_ok(p->palette) && p->lowcut<=2u &&
        leds_stored_ok(p->zoom) && hold_stored_ok(p->bold) &&
        p->favorites.filter<=1u && ed_bk_panel_valid(&p->panel);
}
/* FPC decode only writes main-loop-owned project/meta scratch.
 * USB modal has parked rendering at the DMA boundary; do not re-enter
 * the audio/core park machinery for a pure validation. Ordinary editor
 * operations keep their existing audio guard. */
static int ed_flat_decode_checked(uint32_t slot,uint32_t n,fpc_meta_t *m){
#if MASHINA_USB_BACKUP
    if(usb_backup_active){
        uint32_t old=mpr_stage(DBG_MPR_DECODE);
        int rc=fpt_decode(slot,ED_BK_RAW,n,&proj_scratch,m);
        mpr_stage(old);return rc;
    }
#endif
    uint32_t old=mpr_stage(DBG_MPR_GUARD),guard=mpr_audio_guard();
    mpr_stage(DBG_MPR_DECODE);
    int rc=fpt_decode(slot,ED_BK_RAW,n,&proj_scratch,m);
    motion_unguard(guard);mpr_stage(old);return rc;
}
static uint32_t ed_flat_state_commit(uint32_t id,uint32_t n,int dry)
{
    if(id==1u){
        if(!ed_flat_settings_valid((const persist_t *)ED_BK_RAW,n))return 2;
        if(dry)return 0;
        /* Reuse the existing validated settings commit, never its MPR1 path. */
        ed_bk_id=1u;return ed_bk_commit();
    }
    uint32_t body,old;
    if(!flat_live_wire_size(ED_BK_RAW,n,&body))return 2;
    if(!mpr_enter(DBG_MPR_LOAD,&old))return 3;
    fpc_meta_t m;
    int rc=ed_flat_decode_checked(ED_BK_RAW[5],body,&m);
    if(!rc && !dry){
        /* Commit autosave before publishing the new sound. */
        if(st_save(OBJ_AUTOSAVE,ED_BK_RAW,n))rc=FPT_IO;
        else{
            fpl_publish(&proj_scratch,&m);
            if(n!=body){proj_cur=PROJ_NO_SLOT;live.cur=-1;}
            as.saved=as.seen=autosave_sig();as.t=as.last=fm1_ms;
            as.wrote=1;as.err=0;as.restore_enabled=!!(ui_prefs&PREF_RESTORE_ON);
            proj_wire_gen++;
        }
    }
    mpr_leave(old);
    return rc==FPT_OK?0u:rc==FPT_INVALID?2u:4u;
}
static uint32_t ed_flat_state_write(const uint8_t *a,uint32_t n)
{
    if(n<2u || a[0]>4u || a[1]>1u)return 1;
    if(a[0]==0u){
        if(n!=12u || a[6]>15u || a[11]>15u)return 1;
        uint32_t len=ed_bk_r32(a+2);
        if(a[1]?len!=sizeof(persist_t):len<FPC_SETTINGS_OFF+4u||len>FPC_MAX+1u)return 1;
        if(!flash_ok || !fps_dir.ready || !clean_layout_normal_writes)return 4;
        if(ed_flash_stop())return 3;
        ed_flat_state_valid=0;ed_bk_put=2;ed_bk_id=a[1];ed_bk_len=len;
        ed_bk_crc=ed_bk_r32(a+7);ed_bk_pos=0;
        ed_bk_gen=++proj_wire_gen;ed_bk_usb=usb.resets;ed_bk_ms=fm1_ms;
        return 0;
    }
    if(ed_bk_put!=2 || ed_bk_id!=a[1] || ed_bk_usb!=usb.resets ||
       fm1_ms-ed_bk_ms>15000u || ed_bk_gen!=proj_wire_gen){ed_bk_put=0;return 5;}
    ed_bk_ms=fm1_ms;
    if(a[0]==3u){ed_bk_put=0;return n==2u?0u:1u;}
    if(a[0]==2u || a[0]==4u){
        if(n!=2u)return 1;
        ed_bk_put=0;
        if(ed_bk_pos!=ed_bk_len || st_crc32(ED_BK_RAW,ed_bk_len)!=ed_bk_crc)return 2;
        if(ed_flash_stop())return 3;
        return ed_flat_state_commit(a[1],ed_bk_len,a[0]==4u);
    }
    if(n<9u || a[6]>15u || ed_bk_r32(a+2)!=ed_bk_pos)return 1;
    uint32_t count=ed_unpack7(a+7,n-7u,ed_bk_buf,sizeof ed_bk_buf);
    if(!count || count>ed_bk_len-ed_bk_pos)return 1;
    if(ed_flash_stop())return 3;
    memcpy(ED_BK_RAW+ed_bk_pos,ed_bk_buf,count);ed_bk_pos+=count;return 0;
}
static int ed_flat_state_handle(uint32_t cmd,const uint8_t *a,uint32_t n)
{
    if(cmd==ED_FLAT_STATE_LIST){
        uint32_t rc=n?1u:!flash_ok||!fps_dir.ready?4u:transport_busy()?3u:0u;
        ed_flat_state_valid=ed_bk_put=0;
        if(!rc){
            ed_flat_state_len=flat_live_capture_unsaved();
            if(!ed_flat_state_len)rc=2;
            else{
                ed_bk_settings=persist_saved;settings_export(&ed_bk_settings);
                ed_flat_state_gen=proj_wire_gen;ed_flat_state_usb=usb.resets;ed_flat_state_valid=1;
            }
        }
        ed_b(1);ed_b(rc);ed_b(rc?0u:2u);
        if(!rc){
            ed_b(0);ed_bk_u32(ed_flat_state_len);ed_bk_u32(st_crc32(ED_BK_RAW,ed_flat_state_len));
            ed_b(1);ed_bk_u32(sizeof ed_bk_settings);ed_bk_u32(st_crc32(&ed_bk_settings,sizeof ed_bk_settings));
        }
        return 1;
    }
    if(cmd==ED_FLAT_STATE_GET){
        uint32_t id=n?a[0]:127u,off=n>=6u?ed_bk_r32(a+1):0u;
        uint32_t count=n==8u?(uint32_t)a[6]|(uint32_t)a[7]<<7:0u;
        uint32_t len=id==0?ed_flat_state_len:sizeof ed_bk_settings;
        uint32_t rc=n!=8u||id>1u||a[5]>15u||!count||count>256u||off>len||count>len-off?1u:0u;
        if(!rc && (!ed_flat_state_valid || ed_flat_state_gen!=proj_wire_gen || ed_flat_state_usb!=usb.resets))rc=5;
        if(!rc && transport_busy())rc=3;
        ed_b(id);ed_b(rc);ed_bk_u32(off);ed_b(rc?0u:count&127u);ed_b(rc?0u:count>>7);
        if(!rc)ed_bk_pack((id==0?ED_BK_RAW:(const uint8_t *)&ed_bk_settings)+off,count);
        return 1;
    }
    if(cmd==ED_FLAT_STATE_PUT){
        uint32_t rc=ed_flat_state_write(a,n);
        ed_b(n?a[0]:127u);ed_b(n>=2u?a[1]:127u);ed_b(rc);return 1;
    }
    return 0;
}
/* Complete 304-byte sound, not the legacy parameter-only UP_PUT.
 * A/B commits protect each bank; the base record and FM6 sidecar are
 * separate objects. Best-effort rollback if the companion write fails.
 * No live engine reload, no project write, no source identity removal. */
static uint32_t ed_flat_user_record(uint32_t slot,const uint8_t *raw,uint32_t n,int dry)
{
    if(slot>=UP_SLOTS || (n && n!=LIB_ENTRY))return 1;
    up_rec_t next,old;
    uint8_t pk[FM6_PACKED];
    if(n){
        if(!lib_record_valid(raw))return 2;
        memcpy(&next,raw,sizeof next);
        if(!up_valid(&next) || !fpc_engine_ok(next.engine))return 2;
        if(next.engine==ENGI_FM6){
            upf_pk_get(raw+sizeof next,pk);
            if(!fpc_fm_valid(pk))return 2;
        }else for(uint32_t i=sizeof next;i<LIB_ENTRY;i++)if(raw[i])return 2;
    }
    if(dry)return 0;
    if(!flash_ok || !fps_dir.ready || !clean_layout_normal_writes)return 4;
    if(ed_flash_stop())return 3;
    if(!n){
        if(!up_used(slot))return 0;
        uint32_t rc=up_put(slot,0)?4u:0u;
        ui.force=1;return rc;
    }
    old=*up_rec(slot);
    int old_valid=up_used(slot),side_valid=upf_valid(&upf);
    uint32_t old_used=upf.used;
    upf_ent_t old_side=upf.e[slot];
    /* Renames with unchanged tagged FM6 data need no companion write. */
    int need_side=next.engine==ENGI_FM6 &&
        (!side_valid || !(old_used&(1u<<slot)) ||
         old_side.tag!=upf_tag(&next) || memcmp(old_side.pk,raw+sizeof next,UPF_PK));
    if(old_valid && !need_side && !memcmp(&old,&next,sizeof next))return 0;
    if(up_put(slot,&next))return 4;
    if(need_side){
        upf_set(slot,pk);
        if(upf_save()){
            /* Preserve the prior RAM entry and try to restore its flash
             * object. Failure remains visible even if rollback succeeds. */
            if(side_valid){upf.used=old_used;upf.e[slot]=old_side;}
            else upf_empty();
            (void)upf_save();
            (void)up_put(slot,old_valid?&old:0);
            ui.force=1;return 4;
        }
    }
    ui.force=1;
    return 0;
}
static uint32_t ed_flat_user_write(const uint8_t *a,uint32_t n)
{
    if(!n || a[0]>=UP_SLOTS || (n!=1u && n!=1u+LIB_WIRE_PAYLOAD))return 1;
    uint8_t raw[LIB_ENTRY];
    if(n>1u && lib_unpack7(a+1,n-1u,raw)!=LIB_ENTRY)return 2;
    return ed_flat_user_record(a[0],raw,n==1u?0u:LIB_ENTRY,0);
}
/* Shared checked project commit; dry mode never touches the NOR. */
static uint32_t ed_flat_project_record(uint32_t slot,uint32_t n,int dry)
{
    if(slot>=FLAT_PROJECT_COUNT || n>FPC_MAX || (n&&n<FPC_SETTINGS_OFF+4u))return 2;
    uint32_t old;
    if(!mpr_enter(DBG_MPR_COMMIT,&old))return 3;
    int rc=FPT_OK;
    if(n){
        fpc_meta_t m;
        rc=ed_flat_decode_checked(slot,n,&m);
    }
    if(!rc && !dry){
        mpr_stage(DBG_MPR_CHECK);
        uint32_t sector=fps_dir.sector[slot];
        fps_header_t h;
        if(sector==FPS_NONE && !n){}
        else if(sector!=FPS_NONE && fps_validate(sector,&h)==1 &&
                h.slot==slot && h.length==n && h.crc==st_crc32(ED_BK_RAW,n)){}
        else{
            mpr_stage(DBG_MPR_COMMIT);
            rc=fpt_commit(slot,ED_BK_RAW,n);
            fpl_catalog_invalidate();proj_wire_gen++;
            if(!rc && proj_cur==slot){proj_cur=PROJ_NO_SLOT;live.cur=-1;}
            ui.force=1;
        }
    }
    mpr_leave(old);
    return rc==FPT_OK?0u:rc==FPT_INVALID?2u:4u;
}
static uint32_t ed_flat_seq[FLAT_PROJECT_COUNT];
static uint8_t ed_flat_sector[FLAT_PROJECT_COUNT];
static uint8_t ed_flat_list_valid;
static uint32_t ed_flat_list_usb;
static uint32_t ed_flat_write(const uint8_t *a,uint32_t n)
{
    if(n<2u || a[0]>3u || a[1]>=FLAT_PROJECT_COUNT)return 1;
    if(a[0]==0u){
        if(n!=12u || a[6]>15u || a[11]>15u)return 1;
        uint32_t len=ed_bk_r32(a+2);
        if(len>FPC_MAX || (len && len<FPC_SETTINGS_OFF+4u))return 1;
        if(!flash_ok || !fps_dir.ready || !clean_layout_normal_writes)return 4;
        if(ed_flash_stop())return 3;
        ed_flat_list_valid=0;ed_bk_put=1;ed_bk_id=a[1];
        ed_bk_len=len;ed_bk_crc=ed_bk_r32(a+7);ed_bk_pos=0;
        ed_bk_gen=++proj_wire_gen;ed_bk_usb=usb.resets;ed_bk_ms=fm1_ms;
        return 0;
    }
    if(ed_bk_put!=1 || ed_bk_id!=a[1] || ed_bk_usb!=usb.resets ||
       fm1_ms-ed_bk_ms>15000u || ed_bk_gen!=proj_wire_gen){
        ed_bk_put=0;return 5;
    }
    ed_bk_ms=fm1_ms;
    if(a[0]==3u){ed_bk_put=0;return n==2u?0u:1u;}
    if(a[0]==2u){
        if(n!=2u)return 1;
        ed_bk_put=0;
        if(ed_flash_stop())return 3;
        if(ed_bk_pos!=ed_bk_len || st_crc32(ED_BK_RAW,ed_bk_len)!=ed_bk_crc)return 2;
        return ed_flat_project_record(a[1],ed_bk_len,0);
    }
    if(n<9u || a[6]>15u || ed_bk_r32(a+2)!=ed_bk_pos)return 1;
    uint32_t count=ed_unpack7(a+7,n-7u,ed_bk_buf,sizeof ed_bk_buf);
    if(!count || count>ed_bk_len-ed_bk_pos)return 1;
    if(ed_flash_stop())return 3;
    memcpy(ED_BK_RAW+ed_bk_pos,ed_bk_buf,count);ed_bk_pos+=count;
    return 0;
}
static int ed_flat_handle(uint32_t cmd,const uint8_t *a,uint32_t n)
{
    if(cmd>=ED_FLAT_STATE_LIST && cmd<=ED_FLAT_STATE_PUT)return ed_flat_state_handle(cmd,a,n);
    if(cmd==ED_FLAT_USER_PUT){
        uint32_t rc=ed_flat_user_write(a,n);
        ed_b(n?a[0]:127u);ed_b(rc);return 1;
    }
    if(cmd==ED_FLAT_LIST){
        uint32_t len[FLAT_PROJECT_COUNT],crc[FLAT_PROJECT_COUNT];
        uint32_t rc=n?1u:!flash_ok||!fps_dir.ready?4u:transport_busy()?3u:0u;
        ed_flat_list_valid=ed_bk_put=0;
        if(!rc)for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
            uint32_t s=fps_dir.sector[k];
            ed_flat_sector[k]=(uint8_t)s;ed_flat_seq[k]=fps_dir.sequence[k];
            len[k]=crc[k]=0;
            if(s!=FPS_NONE){
                fps_header_t h;
                if(fps_validate(s,&h)!=1 || h.slot!=k || h.sequence!=ed_flat_seq[k]){
                    rc=4;break;
                }
                len[k]=h.length;crc[k]=h.crc;
            }
            fm1_wdt_feed();
        }
        ed_b(1);ed_b(rc);ed_b(rc?0u:FLAT_PROJECT_COUNT);
        ed_b(!rc && clean_layout_normal_writes);
        if(!rc){
            ed_flat_list_valid=1;ed_flat_list_usb=usb.resets;
            for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
                ed_b(k);ed_bk_u32(len[k]);ed_bk_u32(crc[k]);
            }
        }
        return 1;
    }
    if(cmd==ED_FLAT_GET){
        uint32_t k=n?a[0]:127u,off=n>=6u?ed_bk_r32(a+1):0u;
        uint32_t count=n==8u?(uint32_t)a[6]|(uint32_t)a[7]<<7:0u;
        uint32_t rc=n!=8u || k>=FLAT_PROJECT_COUNT || a[5]>15u ||
            !count || count>sizeof ed_bk_buf?1u:0u;
        if(!rc){
            if(!ed_flat_list_valid || ed_flat_list_usb!=usb.resets || !fps_dir.ready ||
               fps_dir.sector[k]!=ed_flat_sector[k] || fps_dir.sequence[k]!=ed_flat_seq[k])rc=5;
            else if(transport_busy())rc=3;
            else if(fps_dir.sector[k]==FPS_NONE)rc=1;
            else{
                fps_header_t h;
                uint32_t base=fps_address(fps_dir.sector[k]);
                if(fps_read(base,&h,sizeof h) || h.magic!=FPS_MAGIC ||
                   h.slot!=k || h.sequence!=ed_flat_seq[k] ||
                   h.header_crc!=fps_crc(&h,28u) || h.length>FPC_MAX)rc=4;
                else if(off>h.length || count>h.length-off)rc=1;
                else if(fps_read(base+FPS_PAYLOAD_OFF+off,ed_bk_buf,count))rc=4;
            }
        }
        ed_b(k);ed_b(rc);ed_bk_u32(off);ed_b(rc?0u:count&127u);ed_b(rc?0u:count>>7);
        if(!rc)ed_bk_pack(ed_bk_buf,count);
        return 1;
    }
    if(cmd==ED_FLAT_PUT){
        uint32_t rc=ed_flat_write(a,n);
        ed_b(n?a[0]:127u);ed_b(n>=2u?a[1]:127u);ed_b(rc);return 1;
    }
    return 0;
}
#endif
static int ed_backup_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
#if MASHINA_FLAT_PROJECTS
    return ed_flat_handle(cmd,a,n);
#endif
    if (cmd == ED_BACKUP_LIST) {
        uint32_t rc = n ? 1u : ed_bk_capture();
        ed_b(1); ed_b(rc); ed_b(rc ? 0u : ED_BK_N);
        if (!rc) for (uint32_t i = 0; i < ED_BK_N; i++) {
            uint32_t len;
            const uint8_t *p = ed_bk_object(ED_BK_IDS[i], &len);
            ed_b(ED_BK_IDS[i]); ed_bk_u32(len); ed_bk_u32(st_crc32(p, len));
            fm1_wdt_feed();
        }
        return 1;
    }
    if (cmd == ED_BACKUP_GET) {
        uint32_t len = 0, off = n >= 6u ? ed_bk_r32(a + 1) : 0u;
        uint32_t count = n == 8u ? (uint32_t)a[6] | (uint32_t)a[7] << 7 : 0u;
        const uint8_t *p = n ? ed_bk_object(a[0], &len) : 0;
        uint32_t rc = (!ed_bk_valid || ed_bk_usb != usb.resets || (n && !a[0] && ed_bk_gen != proj_wire_gen)) ? 5u : transport_busy() ? 3u :
            n != 8u || a[5] > 15u || !p || !count || count > 256u || off > len || count > len - off ? 1u : 0u;
        ed_b(n ? a[0] : 127u); ed_b(rc); ed_bk_u32(off); ed_b(rc ? 0u : count & 127u); ed_b(rc ? 0u : count >> 7);
        if (!rc) ed_bk_pack(p + off, count);
        return 1;
    }
    if (cmd == ED_BACKUP_PUT) {
        uint32_t rc = ed_bk_write(a, n);
        ed_b(n ? a[0] : 127u); ed_b(n >= 2u ? a[1] : 127u); ed_b(rc);
        return 1;
    }
    return 0;
}
