#include <stdio.h>
#include <assert.h>
#include "rnvif.h"
#include "xmlify.h"
#include "list.h"
#include "mesg.h"
#include "pool.h"
#include "xnn.h"
#include "rnvval.h"
#include "../rnv/erbit.h"
#include "../rnv/m.h"
#include "../rnv/rnv.h"
#include "../rnv/rnx.h"
#include "rnvxml.h"
#include <oraccsys.h>
#include <json.h>
#include "joxer.h"

enum joxer_mode joxer_mode = JOXER_NONE;

extern FILE *f_xml;
extern int rnx_n_exp;

static int joxer_inl = 0;

struct rnvval_atts *ratts;

static struct pool *xgi_pool;
static List *xgi_stack;
static char xgi_flags[5];

struct xnn_nstab *jsn_xmlns_atts, *xml_xmlns_atts;
extern Mloc *xo_loc;
static Mloc *ehmp;
#define joxer_mloc(l) xo_loc=ehmp=(l)

#if 0
extern int (*er_printf)(char *format,...);
extern int (*er_vprintf)(char *format,...);
#endif

void
joxer_attr(List *ap, const char *name, const char *value)
{
  if (value && *value)
    list_pair(ap, name, value);
}

void
joxer_attr_i(List *ap, const char *name, int value)
{
  /* if (value >= 0) */
  list_pair(ap,name, itoa(value));
}

int
joxer_get_inl(void)
{
  return joxer_inl;
}

void
joxer_set_inl(int i)
{
  joxer_inl = i;
}

static void
jox_verror_handler(int erno,va_list ap)
{
#define xvh_err(msg) mesg_averr(ehmp,(msg),ap);
  if(erno&ERBIT_RNL)
    {
      rnl_verror_handler(erno&~ERBIT_RNL,ap);
    }
  else if (erno&ERBIT_RNC)
    {
      rnc_default_verror_handler(erno&!ERBIT_RNC,ap);
    }
  else
    {
      const char *xphase = phase;
      phase = "rnv-jox";
      switch(erno)
	{
	case RNV_ER_ELEM: xvh_err("element %s^%s not allowed"); break;
	case RNV_ER_AKEY: xvh_err("attribute %s^%s not allowed"); break;
	case RNV_ER_AVAL: xvh_err("attribute %s^%s with invalid value \"%s\""); break;
	case RNV_ER_EMIS: xvh_err("incomplete content"); break;
	case RNV_ER_AMIS: xvh_err("missing attributes of %s^%s"); break;
	case RNV_ER_UFIN: xvh_err("unfinished content of element %s^%s"); break;
	case RNV_ER_TEXT: xvh_err("invalid data or text not allowed"); break;
	case RNV_ER_NOTX: xvh_err("text not allowed"); break;
	default: assert(0);
	}
#if 0
      xm = rnv_xmsg();
      mesg_append((char*)pool_copy((uccp)xm, xgi_pool));
      free((void*)xm);
#endif
      phase = xphase;
    }
}

void (*joxer_ao)(const char *name);
void (*joxer_ac)(void);
void (*joxer_ch)(Mloc *mp, const char *ch);
void (*joxer_ea)(Mloc *mp, const char *pname, Rats *rats);
void (*joxer_ee)(Mloc *mp, const char *pname);
void (*joxer_eaa)(Mloc *mp, const char *pname, Rats *rats);
void (*joxer_eea)(Mloc *mp, const char *pname);
void (*joxer_eaaa)(Mloc *mp, const char *pname, Rats *rats);
void (*joxer_eeaa)(Mloc *mp, const char *pname);
void (*joxer_ec)(Mloc *mp, const char *pname, Rats *rats);
void (*joxer_et)(Mloc *mp, const char *pname, Rats *rats, const char *ch);
void (*joxer_eto)(Mloc *mp, const char *pname, Rats *rats, const char *ch);

static void
joxer_ao_vxj(const char *name)
{
  jox_jsn_ao(name);
}

static void
joxer_ac_vxj(void)
{
  jox_jsn_ac();
}

static void
joxer_ch_vxj(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  const char *xch = (ccp)xmlify((ucp)ch);
  rnvval_ch(xch);
  jox_xml_ch(xch);
  jox_jsn_ch(ch);
}

static void
joxer_ea_vxj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  jox_jsn_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_vxj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
  jox_jsn_ee(pname);
}

static void
joxer_eaa_vxj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  jox_jsn_eaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_vxj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
  jox_jsn_eea(pname);
}

static void
joxer_eaaa_vxj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  jox_jsn_eaaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_vxj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
  jox_jsn_eeaa(pname);
}

static void
joxer_ec_vxj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_vxj(mp, pname, rats);
  joxer_ee_vxj(mp, pname);
}

static void
joxer_et_vxj(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  rnvval_ch(xch);
  rnvval_ee(pname);
  jox_xml_ea(pname, rats);
  jox_xml_ch(xch);
  jox_xml_ee(pname);
  jox_jsn_et(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_vxj(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  if (joxer_inl)
    jox_xml_inl(mp, (char*)ch); /* does its own rnvval_xxx calls */
  else
    {
      rnvval_ea(pname, rats);
      rnvval_ch(xch);
      rnvval_ee(pname);
    }
  jox_xml_ea(pname, rats);
  /*fprintf(stderr, "calling jox_xml_ch from joxer_eto_vxj\n");*/
  jox_xml_ch(xch);
  jox_xml_ee(pname);
  jox_jsn_eto(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}
static void
joxer_set_vxj(void)
{
  joxer_ch = joxer_ch_vxj;
  joxer_ea = joxer_ea_vxj;
  joxer_ee = joxer_ee_vxj;
  joxer_eaa = joxer_eaa_vxj;
  joxer_eea = joxer_eea_vxj;
  joxer_eaaa = joxer_eaaa_vxj;
  joxer_eeaa = joxer_eeaa_vxj;
  joxer_ec = joxer_ec_vxj;
  joxer_et = joxer_et_vxj;
  joxer_eto = joxer_eto_vxj;
  joxer_ao = joxer_ao_vxj;
  joxer_ac = joxer_ac_vxj;
}

/*** joxer_vj ***/
static void
joxer_ao_vj(const char *name)
{
  jox_jsn_ao(name);
}

static void
joxer_ac_vj(void)
{
  jox_jsn_ac();
}

static void
joxer_ch_vj(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  const char *xch = (ccp)xmlify((ucp)ch);
  rnvval_ch(xch);
  jox_jsn_ch(ch);
}

static void
joxer_ea_vj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_jsn_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_vj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_jsn_ee(pname);
}

static void
joxer_eaa_vj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_jsn_eaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_vj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_jsn_eea(pname);
}

static void
joxer_eaaa_vj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_jsn_eaaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_vj(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_jsn_eeaa(pname);
}

static void
joxer_ec_vj(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_vj(mp, pname, rats);
  joxer_ee_vj(mp, pname);
}

static void
joxer_et_vj(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  rnvval_ch(xch);
  rnvval_ee(pname);
  jox_jsn_et(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_vj(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  rnvval_ch(xch);
  rnvval_ee(pname);
  jox_jsn_eto(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

/*** joxer_vx ***/
static void
joxer_ao_vx(const char *name)
{
}

static void
joxer_ac_vx(void)
{
}

static void
joxer_ch_vx(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  const char *xch = (ccp)xmlify((ucp)ch);
  rnvval_ch(xch);
  jox_xml_ch(xch);
}

static void
joxer_ea_vx(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_vx(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
}

static void
joxer_eaa_vx(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_vx(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
}

static void
joxer_eaaa_vx(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_vx(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
  jox_xml_ee(pname);
}

static void
joxer_ec_vx(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_vx(mp, pname, rats);
  joxer_ee_vx(mp, pname);
}

static void
joxer_et_vx(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  rnvval_ch(xch);
  rnvval_ee(pname);
  jox_xml_ea(pname, rats);
  jox_xml_ch(xch);
  jox_xml_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_vx(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);

  jox_xml_ea(pname, rats);
  /*fprintf(stderr, "calling jox_xml_ch from joxer_eto_vx\n");*/
  if (joxer_inl)
    jox_xml_inl(mp, (char*)ch); /* does its own rnvval_xxx calls */
  else
    {
      rnvval_ch(xch);
      jox_xml_ch(xch);
    }

  rnvval_ee(pname);
  jox_xml_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

/*** joxer_j ***/
static void
joxer_ao_j(const char *name)
{
  jox_jsn_ao(name);
}

static void
joxer_ac_j(void)
{
  jox_jsn_ac();
}

static void
joxer_ch_j(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  jox_jsn_ch(ch);
}

static void
joxer_ea_j(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_jsn_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_j(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_jsn_ee(pname);
}

static void
joxer_eaa_j(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_jsn_eaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_j(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_jsn_eea(pname);
}

static void
joxer_eaaa_j(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_jsn_eaaa(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_j(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_jsn_eeaa(pname);
}

static void
joxer_ec_j(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_j(mp, pname, rats);
  joxer_ee_j(mp, pname);
}

static void
joxer_et_j(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  joxer_mloc(mp);
  jox_jsn_et(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_j(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  joxer_mloc(mp);
  jox_jsn_eto(pname, rats, ch);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

/*** joxer_v ***/
static void
joxer_ao_v(const char *name)
{
}

static void
joxer_ac_v(void)
{
}

static void
joxer_ch_v(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  const char *xch = (ccp)xmlify((ucp)ch);
  rnvval_ch(xch);
}

static void
joxer_ea_v(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_v(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
}

static void
joxer_eaa_v(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_v(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
}

static void
joxer_eaaa_v(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_v(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  rnvval_ee(pname);
}

static void
joxer_ec_v(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_v(mp, pname, rats);
  joxer_ee_v(mp, pname);
}

static void
joxer_et_v(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  rnvval_ch(xch);
  rnvval_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_v(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  rnvval_ea(pname, rats);
  if (joxer_inl)
    jox_xml_inl(mp, (char*)ch); /* does its own rnvval_xxx calls */
  else
    rnvval_ch(xch);
  rnvval_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

/*** joxer_x ***/
static void
joxer_ao_x(const char *name)
{
}

static void
joxer_ac_x(void)
{
}

static void
joxer_ch_x(Mloc *mp, const char *ch)
{
  joxer_mloc(mp);
  const char *xch = (ccp)xmlify((ucp)ch);
  jox_xml_ch(xch);
}

static void
joxer_ea_x(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_ee_x(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_xml_ee(pname);
}

static void
joxer_eaa_x(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eea_x(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_xml_ee(pname);
}

static void
joxer_eaaa_x(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_mloc(mp);
  jox_xml_ea(pname, rats);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eeaa_x(Mloc *mp, const char *pname)
{
  joxer_mloc(mp);
  jox_xml_ee(pname);
}

static void
joxer_ec_x(Mloc *mp, const char *pname, Rats *rats)
{
  joxer_ea_x(mp, pname, rats);
  joxer_ee_x(mp, pname);
}

static void
joxer_et_x(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);
  jox_xml_ea(pname, rats);
  jox_xml_ch(xch);
  jox_xml_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_eto_x(Mloc *mp, const char *pname, Rats *rats, const char *ch)
{
  const char *xch = (ccp)xmlify((ucp)ch);
  joxer_mloc(mp);

  jox_xml_ea(pname, rats);
  /*fprintf(stderr, "calling jox_xml_ch from joxer_eto_x\n");*/
  if (joxer_inl)
    jox_xml_inl(mp, (char*)ch); /* does its own rnvval_xxx calls */
  else
    jox_xml_ch(xch);

  jox_xml_ee(pname);
  if (rats && ratts)
    {
      rnvval_free_atts(ratts);
      ratts = NULL;
    }
}

static void
joxer_set_vx(void)
{
  joxer_ch = joxer_ch_vx;
  joxer_ea = joxer_ea_vx;
  joxer_ee = joxer_ee_vx;
  joxer_eaa = joxer_eaa_vx;
  joxer_eea = joxer_eea_vx;
  joxer_eaaa = joxer_eaaa_vx;
  joxer_eeaa = joxer_eeaa_vx;
  joxer_ec = joxer_ec_vx;
  joxer_et = joxer_et_vx;
  joxer_eto = joxer_eto_vx;
  joxer_ao = joxer_ao_vx;
  joxer_ac = joxer_ac_vx;
}
static void
joxer_set_vj(void)
{
  joxer_ch = joxer_ch_vj;
  joxer_ea = joxer_ea_vj;
  joxer_ee = joxer_ee_vj;
  joxer_eaa = joxer_eaa_vj;
  joxer_eea = joxer_eea_vj;
  joxer_eaaa = joxer_eaaa_vj;
  joxer_eeaa = joxer_eeaa_vj;
  joxer_ec = joxer_ec_vj;
  joxer_et = joxer_et_vj;
  joxer_eto = joxer_eto_vj;
  joxer_ao = joxer_ao_vj;
  joxer_ac = joxer_ac_vj;
}
static void
joxer_set_v(void)
{
  joxer_ch = joxer_ch_v;
  joxer_ea = joxer_ea_v;
  joxer_ee = joxer_ee_v;
  joxer_eaa = joxer_eaa_v;
  joxer_eea = joxer_eea_v;
  joxer_eaaa = joxer_eaaa_v;
  joxer_eeaa = joxer_eeaa_v;
  joxer_ec = joxer_ec_v;
  joxer_et = joxer_et_v;
  joxer_eto = joxer_eto_v;
  joxer_ao = joxer_ao_v;
  joxer_ac = joxer_ac_v;
}
static void
joxer_set_xj(void)
{
  fprintf(stderr, "joxer selection 'xj' not yet implemented. Stop\n");
  exit(1);
}
static void
joxer_set_x(void)
{
  joxer_ch = joxer_ch_x;
  joxer_ea = joxer_ea_x;
  joxer_ee = joxer_ee_x;
  joxer_eaa = joxer_eaa_x;
  joxer_eea = joxer_eea_x;
  joxer_eaaa = joxer_eaaa_x;
  joxer_eeaa = joxer_eeaa_x;
  joxer_ec = joxer_ec_x;
  joxer_et = joxer_et_x;
  joxer_eto = joxer_eto_x;
  joxer_ao = joxer_ao_x;
  joxer_ac = joxer_ac_x;
#if 0
  fprintf(stderr, "joxer selection 'x' not yet implemented. Stop\n");
  exit(1);
#endif
}
static void
joxer_set_j(void)
{
  joxer_ch = joxer_ch_j;
  joxer_ea = joxer_ea_j;
  joxer_ee = joxer_ee_j;
  joxer_eaa = joxer_eaa_j;
  joxer_eea = joxer_eea_j;
  joxer_eaaa = joxer_eaaa_j;
  joxer_eeaa = joxer_eeaa_j;
  joxer_ec = joxer_ec_j;
  joxer_et = joxer_et_j;
  joxer_eto = joxer_eto_j;
  joxer_ao = joxer_ao_j;
  joxer_ac = joxer_ac_j;
}

void
joxer_init(struct xnn_data *xdp, const char *rncbase, int val, FILE *xml, FILE *jsn)
{
  int rnv_initialized = 0;
 
  if (val)
    {
      rnvval_init_err(jox_verror_handler);
      rnvif_init();
      rnv_initialized = 1;
      rnvval_init(xdp, rncbase);
      rnv_validate_start();
    }
  
  if (xml)
    {
      if (!rnv_initialized++)
	{
	  if (!val)
	    rnvxml_init_err();
	  if (val)
	    rnvif_init();
	  rnvval_init_2(xdp);
	}
      f_xml = xml;
      xml_xmlns_atts = xdp->nstab;
      xgi_pool = pool_init();
      xgi_stack = list_create(LIST_LIFO);
      xgi_flags[0] = '\0';
      joxer_mode = JOXER_XML;
    }

  if (jsn)
    {
      jsn_xmlns_atts = xdp->nstab;
      jw_init(jsn);
      joxer_mode = (joxer_mode==JOXER_XML ? JOXER_BOTH : JOXER_JSN);
      /*jw_object_o();*/
    }

  if (val && xml && jsn)
    joxer_set_vxj();
  else if (val && xml)
    joxer_set_vx();
  else if (val && jsn)
    joxer_set_vj();
  else if (val)
    joxer_set_v();
  else if (xml && jsn)
    joxer_set_xj();
  else if (xml)
    joxer_set_x();
  else if (jsn)
    joxer_set_j();
  else
    ; /* no validation or output */
}

void
joxer_term(FILE *xfp, FILE *jfp)
{
  if (jfp)
    {
      /*jw_object_c();*/
      jw_term();
    }
  if (xgi_pool)
    {
      pool_term(xgi_pool);
      xgi_pool = NULL;
      list_free(xgi_stack, NULL);
      xgi_stack = NULL;
    }
  rnvif_term();
  rnvval_term();
  jox_xml_output(NULL);
  jox_jsn_output(NULL);
}
