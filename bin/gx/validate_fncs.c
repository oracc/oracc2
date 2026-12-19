#include "iterator.h"

static void v_aliases(struct entry *e);
static void v_allow(struct entry *e);
static void v_bases(struct entry *e);
static void v_cbd(struct cbd *c);

static void v_dcfs(struct entry *c);
static void v_end_cbd(struct cbd *c);
static void v_end_entry(struct entry *e);
static void v_entry(struct entry *e);

static void v_forms(struct entry *e);
static void v_meta(struct entry *e);
static void v_parts(struct entry *e);
static void v_phon(struct entry *e);

static void v_root(struct entry *e);
static void v_senses(struct entry *e);
static void v_stems(struct entry *e);

static struct ifnc_map imap[] = {
  { if_alias , (iterator_fnc)v_aliases },
  { if_allow , (iterator_fnc)v_allow },
  { if_bases , (iterator_fnc)v_bases },
  { if_cbd , (iterator_fnc)v_cbd },
  { if_dcfs , (iterator_fnc)v_dcfs },
  { if_entry , (iterator_fnc)v_entry },
  { if_end_cbd , (iterator_fnc)v_end_cbd },
  { if_end_entry , (iterator_fnc)v_end_entry },
  { if_forms , (iterator_fnc)v_forms },
  { if_meta , (iterator_fnc)v_meta },
  { if_norms , NULL },
  { if_parts , (iterator_fnc)v_parts },
  { if_phon , (iterator_fnc)v_phon },
  { if_root , (iterator_fnc)v_root },
  { if_senses , (iterator_fnc)v_senses },
  { if_stems , (iterator_fnc)v_stems },
  { if_letter , NULL },
  { if_end_letter , NULL },
  { if_top , NULL },
};

static iterator_fnc *fncs;

static iterator_fnc *
ifnc_init(void)
{
  int i;
  fncs = calloc(if_top, sizeof(iterator_fnc));
  /*fprintf(stderr, "ifnc_init if_top=%d\n", if_top);*/
  for (i = 0; i < if_top; ++i)
    {
#if 0
      fprintf(stderr, "ifnc_init i=%d; imap[i].ix=%d\n", i, imap[i].ix);
#endif
      fncs[imap[i].ix] = imap[i].fnc;
    }
  return fncs;
}
