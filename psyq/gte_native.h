#ifndef PSYQ_GTE_NATIVE_H
#define PSYQ_GTE_NATIVE_H

/* Native build: all 50+ gte.h macros from Armored Core's include/gte.h as C calls into
 * psyq/gte.c, backed by the C GTE model (psyq/gte_core.h) shared with libgte. */

void GteC_ldv0(const void *r0);
void GteC_ldv0u(const void *r0);
void GteC_ldv3(const void *r0, const void *r1, const void *r2);
void GteC_ldlv0(const void *r0);
void GteC_ldlvl(const void *r0);
void GteC_ldclmv(const void *r0);
void GteC_ldsv(const void *r0);
void GteC_ldcv(const void *r0);
void GteC_ldsvrtrow0(const void *r0);
void GteC_lddp(int r0);
void GteC_ldrgb(const void *r0);
void GteC_ldlzc(int r0);
void GteC_ldsxy3(int r0, int r1, int r2);
void GteC_ldsz3(int r0, int r1, int r2);

void GteC_SetRotMatrix(const void *r0);
void GteC_SetTransMatrix(const void *r0);
void GteC_SetLightMatrix(const void *r0);

void GteC_rtps(void);
void GteC_rtpt(void);
void GteC_rtir(void);
void GteC_rtir_sf0(void);
void GteC_rtv0(void);
void GteC_rtv0tr(void);
void GteC_ncs(void);
void GteC_nccs(void);
void GteC_ncct(void);
void GteC_ncds(void);
void GteC_ncdt(void);
void GteC_dpcs(void);
void GteC_dpcl(void);
void GteC_nclip(void);
void GteC_avsz3(void);
void GteC_sqr0(void);
void GteC_gpf12(void);
void GteC_gpl12(void);

void GteC_stflg(void *r0);
void GteC_stsxy(void *r0);
void GteC_stsxy3(void *r0, void *r1, void *r2);
void GteC_stszotz(void *r0);
void GteC_stotz(void *r0);
void GteC_strgb(void *r0);
void GteC_strgb3(void *r0, void *r1, void *r2);
void GteC_stclmv(void *r0);
void GteC_stsv(void *r0);
void GteC_stcv(void *r0);
void GteC_stdp(void *r0);
void GteC_stlvnl(void *r0);
void GteC_stlvnl0(void *r0);
void GteC_stlzc(void *r0);
void GteC_stopz(void *r0);

#define gte_ldv0(r0) GteC_ldv0((const void *)(r0))
#define gte_ldv0u(r0) GteC_ldv0u((const void *)(r0))
#define gte_ldv3(r0, r1, r2) GteC_ldv3((const void *)(r0), (const void *)(r1), (const void *)(r2))
#define gte_ldlv0(r0) GteC_ldlv0((const void *)(r0))
#define gte_ldlvl(r0) GteC_ldlvl((const void *)(r0))
#define gte_ldclmv(r0) GteC_ldclmv((const void *)(r0))
#define gte_ldsv(r0) GteC_ldsv((const void *)(r0))
#define gte_ldcv(r0) GteC_ldcv((const void *)(r0))
#define gte_ldsvrtrow0(r0) GteC_ldsvrtrow0((const void *)(r0))
#define gte_lddp(r0) GteC_lddp((int)(r0))
#define gte_ldrgb(r0) GteC_ldrgb((const void *)(r0))
#define gte_ldlzc(r0) GteC_ldlzc((int)(r0))
#define gte_ldsxy3(r0, r1, r2) GteC_ldsxy3((int)(r0), (int)(r1), (int)(r2))
#define gte_ldsz3(r0, r1, r2) GteC_ldsz3((int)(r0), (int)(r1), (int)(r2))

#define gte_SetRotMatrix(r0) GteC_SetRotMatrix((const void *)(r0))
#define gte_SetTransMatrix(r0) GteC_SetTransMatrix((const void *)(r0))
#define gte_SetLightMatrix(r0) GteC_SetLightMatrix((const void *)(r0))

#define gte_rtps() GteC_rtps()
#define gte_rtpt() GteC_rtpt()
#define gte_rtir() GteC_rtir()
#define gte_rtir_sf0() GteC_rtir_sf0()
#define gte_rtv0() GteC_rtv0()
#define gte_rtv0tr() GteC_rtv0tr()
#define gte_ncs() GteC_ncs()
#define gte_nccs() GteC_nccs()
#define gte_ncct() GteC_ncct()
#define gte_ncds() GteC_ncds()
#define gte_ncdt() GteC_ncdt()
#define gte_dpcs() GteC_dpcs()
#define gte_dpcl() GteC_dpcl()
#define gte_nclip() GteC_nclip()
#define gte_avsz3() GteC_avsz3()
#define gte_sqr0() GteC_sqr0()
#define gte_gpf12() GteC_gpf12()
#define gte_gpl12() GteC_gpl12()
#define gte_nop() ((void)0)

#define gte_stflg(r0) GteC_stflg((void *)(r0))
#define gte_stsxy(r0) GteC_stsxy((void *)(r0))
#define gte_stsxy3(r0, r1, r2) GteC_stsxy3((void *)(r0), (void *)(r1), (void *)(r2))
#define gte_stszotz(r0) GteC_stszotz((void *)(r0))
#define gte_stotz(r0) GteC_stotz((void *)(r0))
#define gte_strgb(r0) GteC_strgb((void *)(r0))
#define gte_strgb3(r0, r1, r2) GteC_strgb3((void *)(r0), (void *)(r1), (void *)(r2))
#define gte_stclmv(r0) GteC_stclmv((void *)(r0))
#define gte_stsv(r0) GteC_stsv((void *)(r0))
#define gte_stcv(r0) GteC_stcv((void *)(r0))
#define gte_stdp(r0) GteC_stdp((void *)(r0))
#define gte_stlvnl(r0) GteC_stlvnl((void *)(r0))
#define gte_stlvnl0(r0) GteC_stlvnl0((void *)(r0))
#define gte_stlzc(r0) GteC_stlzc((void *)(r0))
#define gte_stopz(r0) GteC_stopz((void *)(r0))

#endif /* PSYQ_GTE_NATIVE_H */
