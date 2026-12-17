/* SPDX-License-Identifier: GPL-3.0-only
 * FPS1 hardware backend, using the established MPR flash driver windows.
 * Do not include in an active legacy-layout path: both own A0000..BFFFF.
 * The existing driver checks flash identity, exact range, transport,
 * clean-layout write lock, LCD synchronization, audio silence and IRQs.
 * The HAL parks the second core before disabling XIP.
 */
_Static_assert(FPS_BASE==MPRS_BASE &&
               FPS_END==MPRS_BASE+MPRS_BANKS*2u*MPRS_SECTOR,
               "flat project reservation must match guarded driver");
static int fps_read(uint32_t off,void *dst,uint32_t n)
{
    return mprs_read(off,dst,n);
}
static int fps_erase(uint32_t off)
{
    return mprs_erase(off);
}
static int fps_prog(uint32_t off,const void *src,uint32_t n)
{
    return mprs_prog(off,src,n);
}
