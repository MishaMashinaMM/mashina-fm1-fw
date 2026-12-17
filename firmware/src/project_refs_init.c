/* SPDX-License-Identifier: GPL-3.0-only
 * One-time INITIALIZATION ONLY for clean-break MPR1 storage.
 * Never compiled into a normal firmware image.
 *
 * The candidate MPR1 128 KiB region exactly reuses legacy song-section
 * flash sectors. The first MPR1 write deliberately refuses to erase foreign
 * or old data. This explicit formatter accepts ONLY entirely erased sectors
 * or valid CRC-checked legacy project records at each corresponding address.
 * A partial/unknown sector, or an existing MPR1 bank, is NEVER erased.
 *
 * Format is not atomic across 32 sectors: preflight all, erase each known
 * retired sector, verify blank. An interrupted operation can be restarted
 * only if all remaining sectors are still valid legacy records or blank.
 */
static void fm1_wdt_feed(void); /* firmware HAL; host test supplies a stub */
static int mprs_erased_sector(uint32_t bank,uint32_t copy)
{
    uint8_t page[256];
    uint32_t base=mprs_base(bank,copy);
    for(uint32_t off=0;off<MPRS_SECTOR;off+=sizeof page) {
        if(mprs_read(base+off,page,sizeof page))return 0;
        for(uint32_t i=0;i<sizeof page;i++)
            if(page[i]!=0xFFu)return 0;
    }
    return 1;
}
static int mprs_legacy_sector(uint32_t bank,uint32_t copy)
{
    st_hdr_t h;
    uint32_t obj=OBJ_SONG1+bank;
    if(st_sector(obj,copy)!=mprs_base(bank,copy))return 0;
    return st_copy_valid(obj,copy,&h);
}
static int mprs_init_clean_break(void)
{
#if FELUCCA_PROJECT_REFS_FORMAT && FELUCCA_PROJECT_REFS_WRITE && FELUCCA_FLASH
    uint32_t bank,copy;
    if(!flash_ok || transport_busy())return 2;
    /* Every sector is inspected before the very first destructive write. */
#if !FELUCCA_PUBLIC_LAYOUT
    for(bank=0;bank<MPRS_BANKS;bank++)
        for(copy=0;copy<2u;copy++)
            if(!mprs_erased_sector(bank,copy) &&
               !mprs_legacy_sector(bank,copy))
                return 1; /* unknown, corrupt or new MPR1 data */
#endif
    for(bank=0;bank<MPRS_BANKS;bank++)
        for(copy=0;copy<2u;copy++)
            if(!mprs_erased_sector(bank,copy)) {
                if(mprs_erase(mprs_base(bank,copy)) ||
                   !mprs_erased_sector(bank,copy))
                    return 2;
                fm1_wdt_feed();
            }
#if !MASHINA_FLAT_PROJECTS
    for(uint32_t k=0;k<4u;k++)memset(proj_slot[k].raw,0,MPR_MAX_RECORD);
#endif
    proj_cur=PROJ_NO_SLOT;
    return 0;
#else
    return 2;
#endif
}

/* COMBINED CLEAN-BREAK LAYOUT — experimental and never callable in standard
 * firmware. Project storage A0000..BFFFF and the reclaimed LIB1 sectors
 * C0000..C7FFF must be checked BEFORE touching even one old sector.
 *
 * Accepted bytes: fully erased sector, or a complete CRC-verified OLD FUN
 * project sector for the exact legacy object/copy that owned that address.
 * Any MPR1/LIB1/new-format, corrupt, foreign or unreadable sector => refuse.
 * A power cut during erasure leaves only old verified/erased sector pairs, so
 * the same preflight can restart without automatically overwriting new data.
 *
 * The operation covers all active project, LIBRARY, USER, companion and
 * auxiliary settings, index, autosave and voice-bank partitions. Old first
 * project and unreferenced legacy sectors are deliberately left untouched.
 * Do not publish a physical installer until those operations, the updater,
 * backup/restore and interruption recovery have been independently verified.
 */
static int clean_lib_erased_sector(uint32_t bank,uint32_t copy)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    uint8_t page[256];
    uint32_t base=lib_base(bank,copy);
    if(bank>=LIB_BANKS || copy>1u)return 0;
    for(uint32_t off=0;off<LIB_SECTOR;off+=sizeof page){
        if(lib_flash_read(base+off,page,sizeof page))return 0;
        for(uint32_t k=0;k<sizeof page;k++)if(page[k]!=0xFFu)return 0;
        fm1_wdt_feed();
    }
    return 1;
#else
    (void)bank;(void)copy;return 0;
#endif
}
static int clean_lib_legacy_sector(uint32_t bank,uint32_t copy)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    st_hdr_t h;
    const uint32_t obj=OBJ_SONG1+MPRS_BANKS+bank;
    if(bank>=LIB_BANKS || copy>1u ||
       st_sector(obj,copy)!=lib_base(bank,copy))return 0;
    return st_copy_valid(obj,copy,&h);
#else
    (void)bank;(void)copy;return 0;
#endif
}
/* USER/companion are intentionally distinct partitions from retired FUN:
 * USER 001..032 are two 16-record st objects (4 x 4KiB sectors), and the
 * FM6/drum companion uses the separately owned 0x9F000 / 0xFE000 sectors.
 * Former FM6-bank data can occupy the same companion pair. Do not touch
 * unknown USR partitions. The current clean-install prototype separately
 * handles voice-bank and settings sectors after complete preflight.
 * This code is unreachable unless CLEAN_INSTALL_LAYOUT is compile-enabled.
 */
static uint32_t clean_user_object(uint32_t index)
{
    return index < 4u ? OBJ_UPRESET0 + index/2u : OBJ_UPFM6;
}
static uint32_t clean_user_copy(uint32_t index)
{
    return index < 4u ? index%2u : index-4u;
}
/* Exact whitelist, not just a broad USER address range. A future storage
 * map change must REFUSE initialization rather than silently format the new
 * location merely because it holds a CRC-valid unrelated storage record. */
static int clean_user_address_ok(uint32_t index)
{
    static const uint32_t expected[6]={
        0xDC000u,0xDD000u,0xDE000u,0xDF000u,0x9F000u,0xFE000u
    };
    if(index>=6u)return 0;
    const uint32_t copy=clean_user_copy(index);
    if(st_sector(clean_user_object(index),copy)!=expected[index])return 0;
    if(index>=4u && st_sector(OBJ_FM6BANK,copy)!=expected[index])return 0;
    return 1;
}
static int clean_user_sector_erased(uint32_t index)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    uint8_t page[256];
    uint32_t obj=clean_user_object(index),copy=clean_user_copy(index);
    uint32_t base;
    if(!clean_user_address_ok(index))return 0;
    base=st_sector(obj,copy);
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof page){
        if(st_read(base+off,page,sizeof page))return 0;
        for(uint32_t k=0;k<sizeof page;k++)if(page[k]!=0xFFu)return 0;
        fm1_wdt_feed();
    }
    return 1;
#else
    (void)index;return 0;
#endif
}
static int clean_user_legacy_sector(uint32_t index)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    st_hdr_t header;
    if(!clean_user_address_ok(index))return 0;
    uint32_t obj=clean_user_object(index),copy=clean_user_copy(index);
    if(st_copy_valid(obj,copy,&header))return 1;
    if(index>=4u && st_copy_valid(OBJ_FM6BANK,copy,&header))return 1;
    return 0;
#else
    (void)index;return 0;
#endif
}
/* Seven remaining active-state sectors require a clean slate too:
 * settings (FC000/FD000), old song selection (D8000/D9000),
 * RESTORE LAST / FM6 staging (E5000/E6000), FM6 voice bank (E7000).
 * The loader/OTA recovery map must be physically verified before enabling
 * these erasures. CRC-valid staged FM6 voices are accepted in autosave A/B;
 * a foreign, corrupted or partly written copy is never auto-formatted.
 * Unreferenced old P1/SONG sectors are intentionally left alone.
 */
static uint32_t clean_aux_address(uint32_t index)
{
    if(index<2u)return st_sector(OBJ_SETTINGS,index);
    if(index<4u)return st_sector(OBJ_SONGIDX,index-2u);
    if(index<6u)return st_sector(OBJ_AUTOSAVE,index-4u);
    return FVB_HOME;
}
static int clean_aux_address_ok(uint32_t index)
{
    static const uint32_t expected[7]={
        0xFC000u,0xFD000u,0xD8000u,0xD9000u,
        0xE5000u,0xE6000u,0xE7000u
    };
    return index<7u && clean_aux_address(index)==expected[index];
}
static int clean_aux_erased_sector(uint32_t index)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    uint8_t page[256];
    uint32_t base;
    if(!clean_aux_address_ok(index))return 0;
    base=clean_aux_address(index);
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof page){
        if(st_read(base+off,page,sizeof page))return 0;
        for(uint32_t i=0;i<sizeof page;i++)if(page[i]!=0xFFu)return 0;
        fm1_wdt_feed();
    }
    return 1;
#else
    (void)index;return 0;
#endif
}
static int clean_aux_legacy_sector(uint32_t index)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    st_hdr_t h;
    if(!clean_aux_address_ok(index))return 0;
    if(index<2u)return st_copy_valid(OBJ_SETTINGS,index,&h);
    if(index<4u)return st_copy_valid(OBJ_SONGIDX,index-2u,&h);
    if(index<6u){
        const uint32_t copy=index-4u;
        return st_copy_valid(OBJ_AUTOSAVE,copy,&h) ||
               fvb_valid(clean_aux_address(index),1u,&h)==0;
    }
    return fvb_valid(FVB_HOME,0u,&h)==0;
#else
    (void)index;return 0;
#endif
}
#if FELUCCA_PUBLIC_LAYOUT
/* All addresses are fixed MASHINA user-data sectors. Foreign preset
 * bytes are not a migration requirement. Read each whole sector before
 * the explicit format; refuse any initialized MPS1 marker or read error.
 * Nothing outside the exact 53-sector whitelist can be formatted. */
static int clean_public_readable(uint32_t address)
{
    uint8_t page[256];
    for(uint32_t off=0;off<4096u;off+=sizeof page){
        if(st_read(address+off,page,sizeof page))return 0;
        fm1_wdt_feed();
    }
    return 1;
}
#endif
#if MASHINA_FLAT_PROJECTS
/* Independent, redundant ownership witness in the retired song-index pair.
 * Neither project rotation nor any normal st_save may erase these sectors.
 * The witness is written ONLY after the entire clean layout and initial FPS
 * tombstone have committed. Damage to the project pool must not turn into
 * authorization to erase USER presets, settings or the remaining projects. */
#define FPL_OWNER_MAGIC 0x314F5046u /* FPO1 */
typedef struct {
    uint32_t magic, inverse, base, end, slots, version, reserved, crc;
} fpl_owner_t;
_Static_assert(sizeof(fpl_owner_t)==32u,"flat ownership witness ABI");
static uint32_t fpl_owner_address(uint32_t copy)
{
    return st_sector(OBJ_SONGIDX,copy);
}
static void fpl_owner_record(fpl_owner_t *h)
{
    h->magic=FPL_OWNER_MAGIC;h->inverse=~FPL_OWNER_MAGIC;
    h->base=FPS_BASE;h->end=FPS_END;h->slots=FLAT_PROJECT_COUNT;
    h->version=1u;h->reserved=0u;
    h->crc=st_crc32(h,sizeof *h-4u);
}
/* Recognize even partly programmed magic (NOR can only clear bits).
 * All-ones is blank, not a witness. A damaged magic may still retain the
 * inverse or the remaining fields. Conservative false positives lock
 * writes rather than risk erasing somebody's saved data. */
static int fpl_magic_possible(uint32_t word,uint32_t magic)
{
    return word!=0xFFFFFFFFu && (word&magic)==magic;
}
static int fpl_owner_probe(void)
{
    fpl_owner_t expected,h;
    int valid=0,suspect=0;
    fpl_owner_record(&expected);
    for(uint32_t copy=0;copy<2u;copy++){
        if(fpl_owner_address(copy)!=0xD8000u+copy*4096u ||
           st_read(fpl_owner_address(copy),&h,sizeof h))return FPT_IO;
        if(!memcmp(&h,&expected,sizeof h))valid=1;
        else if(fpl_magic_possible(h.magic,FPL_OWNER_MAGIC) ||
                fpl_magic_possible(h.inverse,~FPL_OWNER_MAGIC) ||
                (h.base==FPS_BASE && h.end==FPS_END &&
                 h.slots==FLAT_PROJECT_COUNT && h.version==1u))suspect=1;
    }
    if(valid)return FPT_OK;
    return suspect?FPT_IO:FPT_INVALID;
}
static int fpl_layout_owned(void)
{
    int owner=fpl_owner_probe();
    int pool=fpt_mount_owned();
    if(owner==FPT_OK && pool==FPT_OK)return FPT_OK;
    fps_dir.ready=0;
    if(owner!=FPT_INVALID || pool!=FPT_INVALID)return FPT_IO;
    /* A torn initial header or a record with damaged payload/CRC is not
     * an old layout. Look for FPS magic independently of its CRC. */
    for(uint32_t i=0;i<FPS_SECTORS;i++){
        uint32_t magic;
        if(fps_read(fps_address(i),&magic,sizeof magic))return FPT_IO;
        if(fpl_magic_possible(magic,FPS_MAGIC))return FPT_IO;
    }
    return FPT_INVALID; /* no evidence of an existing flat layout */
}
static int fpl_owner_commit(void)
{
    fpl_owner_t expected,verify;
    fpl_owner_record(&expected);
    for(uint32_t copy=0;copy<2u;copy++){
        uint32_t off=fpl_owner_address(copy);
        if(off!=0xD8000u+copy*4096u || !clean_aux_erased_sector(2u+copy) ||
           st_prog(off,&expected,sizeof expected) ||
           st_read(off,&verify,sizeof verify) ||
           memcmp(&verify,&expected,sizeof verify))return FPT_IO;
    }
    return fpl_layout_owned();
}
#endif
static int clean_layout_preflight(void)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    if(!flash_ok || transport_busy())return 2;
    /* Exact owned sectors only; expanded region ends before song index. */
#if defined(FELUCCA_LIB96) && FELUCCA_LIB96
    if(LIB_BANKS!=12u || LIB_BASE+LIB_BANKS*2u*LIB_SECTOR!=0xD8000u)return 2;
#else
    if(LIB_BANKS!=4u || LIB_BASE+LIB_BANKS*2u*LIB_SECTOR!=0xC8000u)return 2;
#endif
    if(MPRS_BASE!=0xA0000u || MPRS_BANKS!=16u ||
       MPRS_BASE+MPRS_BANKS*2u*MPRS_SECTOR!=LIB_BASE || LIB_BASE!=0xC0000u)return 2;
#if FELUCCA_PUBLIC_LAYOUT
#if MASHINA_FLAT_PROJECTS
    int owned=fpl_layout_owned();
    if(owned==FPT_OK)return 1;
    if(owned!=FPT_INVALID)return 2;
#else
    mprs_head_t marker;
    if(mprs_valid(0u,0u,&marker)||mprs_valid(0u,1u,&marker))return 1;
#endif
    for(uint32_t bank=0;bank<MPRS_BANKS;bank++)
        for(uint32_t copy=0;copy<2u;copy++)
            if(!clean_public_readable(mprs_base(bank,copy)))return 2;
    for(uint32_t bank=0;bank<LIB_BANKS;bank++)
        for(uint32_t copy=0;copy<2u;copy++)
            if(!clean_public_readable(lib_base(bank,copy)))return 2;
    for(uint32_t k=0;k<6u;k++)
        if(!clean_user_address_ok(k)||!clean_public_readable(st_sector(clean_user_object(k),clean_user_copy(k))))return 2;
    for(uint32_t k=0;k<7u;k++)
        if(!clean_aux_address_ok(k)||!clean_public_readable(clean_aux_address(k)))return 2;
    return 0;
#else
#if MASHINA_FLAT_PROJECTS
    int owned=fpl_layout_owned();
    if(owned==FPT_OK)return 1;
    if(owned!=FPT_INVALID)return 2;
#endif
    for(uint32_t bank=0;bank<MPRS_BANKS;bank++)
        for(uint32_t copy=0;copy<2u;copy++){
            if(!mprs_erased_sector(bank,copy) &&
               !mprs_legacy_sector(bank,copy))return 1;
            fm1_wdt_feed();
        }
    for(uint32_t bank=0;bank<LIB_BANKS;bank++)
        for(uint32_t copy=0;copy<2u;copy++){
            if(!clean_lib_erased_sector(bank,copy) &&
               !clean_lib_legacy_sector(bank,copy))return 1;
            fm1_wdt_feed();
        }
    /* USER and FM6/drum companion are preflighted in the SAME pass,
     * before a single project or library sector is erased. */
    for(uint32_t index=0;index<6u;index++){
        if(!clean_user_sector_erased(index) &&
           !clean_user_legacy_sector(index))return 1;
        fm1_wdt_feed();
    }
    for(uint32_t index=0;index<7u;index++){
        if(!clean_aux_erased_sector(index) &&
           !clean_aux_legacy_sector(index))return 1;
        fm1_wdt_feed();
    }
    return 0;
#endif /* FELUCCA_PUBLIC_LAYOUT */
#else
    return 2;
#endif
}
static int clean_layout_initialize(void)
{
#if FELUCCA_CLEAN_INSTALL_LAYOUT
    uint32_t status=clean_layout_preflight();
    if(status)return (int)status; /* zero erases on any preflight failure */
    /* Project formatter has its own repeated preflight and bounded erases. */
    if(mprs_init_clean_break())return 2;
    for(uint32_t bank=0;bank<LIB_BANKS;bank++)
        for(uint32_t copy=0;copy<2u;copy++){
            if(!clean_lib_erased_sector(bank,copy)){
                if(lib_flash_erase(lib_base(bank,copy)) ||
                   !clean_lib_erased_sector(bank,copy))return 2;
                fm1_wdt_feed();
            }
        }
    for(uint32_t index=0;index<6u;index++){
        if(!clean_user_sector_erased(index)){
            if(st_erase(st_sector(clean_user_object(index),
                                  clean_user_copy(index))) ||
               !clean_user_sector_erased(index))return 2;
            fm1_wdt_feed();
        }
    }
    for(uint32_t index=0;index<7u;index++){
        if(!clean_aux_erased_sector(index)){
            if(st_erase(clean_aux_address(index)) ||
               !clean_aux_erased_sector(index))return 2;
            fm1_wdt_feed();
        }
    }
    /* Commit a self-identifying EMPTY MPR1 first project bank LAST.
     * Both records in that bank are all-zero / logically unassigned.
     * A later accidental invocation must reject this NEW-format sector
     * before any erasure, even if the user saved no projects yet.
     * Reuse existing project record scratch: no new 1824-byte buffer.
     * If the final commit is interrupted, reject unknown partial data and
     * require explicit recovery rather than silently erasing it. */
#if MASHINA_FLAT_PROJECTS
    if(fpt_initialize_blank() || fpl_owner_commit())return 2;
#else
    memset(proj_wire_u.raw,0,MPR_MAX_RECORD);
    if(mprs_save(0u,proj_wire_u.raw))return 2;
#endif
    /* The physical caller must reboot to reload empty USER/project slots,
     * default global settings/song selection and no RESTORE LAST / voice
     * bank. Unreferenced retired project sectors remain untouched.
     * No destructive command is exposed in downloadable firmware. */
    return 0;
#else
    return 2;
#endif
}

#if defined(FELUCCA_LIB96) && FELUCCA_LIB96 && FELUCCA_PUBLIC_LAYOUT
/* First boot before loading settings, projects or USER. A compatible marker
 * leaves everything untouched; an incompatible layout is deliberately reset.
 * The only successful completion marker is committed AFTER all owned erases.
 * On a power cut a later boot resumes the clean initialization from scratch. */
static int clean_layout_boot(uint8_t *writes)
{
    *writes=0u;
#if MASHINA_FLAT_PROJECTS
    int owned=fpl_layout_owned();
    if(owned==FPT_OK){*writes=1u;return 0;}
    if(owned!=FPT_INVALID)return 2; /* never format after an I/O failure */
    *writes=1u;
    int rc=clean_layout_initialize();
    *writes=0u;
    if(rc || fpl_layout_owned())return 2;
#else
    mprs_head_t marker;
    if(mprs_valid(0u,0u,&marker)||mprs_valid(0u,1u,&marker)){
        *writes=1u;return 0;
    }
    *writes=1u;
    int rc=clean_layout_initialize();
    *writes=0u;
    if(rc || !(mprs_valid(0u,0u,&marker)||mprs_valid(0u,1u,&marker)))return 2;
#endif
    *writes=1u;
    return 0;
}
#endif
