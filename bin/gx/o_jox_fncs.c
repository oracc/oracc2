#include "iterator.h"

static void o_jox_aliases(struct entry *e);
static void o_jox_allow(struct entry *e);
/*static void o_jox_bases(void *e);*/
static void o_jox_cbd(struct cbd *c);
static void o_jox_dcfs(struct entry *c);
static void o_jox_end_cbd(struct cbd *c);
static void o_jox_end_entry(struct entry *e);
static void o_jox_entry(struct entry *e);
static void o_jox_forms(void *e);
static void o_jox_meta(struct entry *e);
static void o_jox_parts(struct entry *e);
static void o_jox_phon(struct entry *e);
static void o_jox_root(struct entry *e);
static void o_jox_senses(struct entry *e);
static void o_jox_stems(struct entry *e);
static void o_jox_letter(struct letter *lp);
static void o_jox_end_letter(struct letter *lp);

static struct ifnc_map imap[] = {
  { if_alias , (iterator_fnc)o_jox_aliases },
  { if_allow , (iterator_fnc)o_jox_allow },
  { if_bases , (iterator_fnc)NULL },
  { if_cbd , (iterator_fnc)o_jox_cbd },
  { if_dcfs , (iterator_fnc)o_jox_dcfs },
  { if_entry , (iterator_fnc)o_jox_entry },
  { if_end_cbd , (iterator_fnc)o_jox_end_cbd },
  { if_end_entry , (iterator_fnc)o_jox_end_entry },
  { if_forms , (iterator_fnc)o_jox_forms },
  { if_meta , (iterator_fnc)o_jox_meta },
  { if_norms , NULL },
  { if_parts , (iterator_fnc)o_jox_parts },
  { if_phon , (iterator_fnc)o_jox_phon },
  { if_root , (iterator_fnc)o_jox_root },
  { if_senses , (iterator_fnc)o_jox_senses },
  { if_stems , (iterator_fnc)o_jox_stems },
  { if_letter , (iterator_fnc)o_jox_letter },
  { if_end_letter , (iterator_fnc)o_jox_end_letter },
  { if_top , NULL },
};

static iterator_fnc *fncs;

static iterator_fnc *
ifnc_init(void)
{
  int i;
  fncs = calloc(1+if_top, sizeof(iterator_fnc));
  for (i = 0; i < if_top; ++i)
    fncs[imap[i].ix] = imap[i].fnc;
  return fncs;
}
