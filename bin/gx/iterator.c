#include "gx.h"
#include "iterator.h"

static iterator_fnc *curr_fncs;

void
iterate_entry_body(Entry *e)
{
  if (list_len(e->aliases))
    curr_fncs[if_alias](e);
  if (list_len(e->dcfs))
    curr_fncs[if_dcfs](e);
  if (e->parts)
    curr_fncs[if_parts](e);
  if (list_len(e->bases) && curr_fncs[if_bases])
    curr_fncs[if_bases](e);
  if (list_len(e->allows))
    curr_fncs[if_allow](e);
  if (e->phon)
    curr_fncs[if_phon](e);
  if (e->root)
    curr_fncs[if_root](e);
  if (e->stems)
    curr_fncs[if_stems](e);
  if (e->forms || e->hshary[EFLD_FORM])
    curr_fncs[if_forms](e);
  if (e->senses)
    curr_fncs[if_senses](e);
  if (e->meta)
    curr_fncs[if_meta](e);
}

void
iterator_fncs(iterator_fnc *fncs)
{
  curr_fncs = fncs;
}

void
iterate_entry(struct entry *e)
{
  curr_fncs[if_entry](e);
  iterate_entry_body(e);
  curr_fncs[if_end_entry](e);
}

static void
iterate_letter(Letter *lp)
{
  if (lp->entries)
    {
      extern locator *xo_loc;
      xo_loc = &lp->entries[0]->l;
      if (curr_fncs[if_letter])
	curr_fncs[if_letter](lp);
      int i;
      for (i = 0; lp->entries[i]; ++i)
	iterate_entry(lp->entries[i]);
      if (curr_fncs[if_end_letter])
	curr_fncs[if_end_letter](lp);
    }
}

void
iterator(struct cbd *c, iterator_fnc *fncs)
{
  iterator_fncs(fncs);
  curr_fncs[if_cbd](c);
#if 1
  int l;
  for (l = 0; l < c->nletters; ++l)
    iterate_letter(&c->letters[l]);
#else
    list_exec(c->entries, (list_exec_func*)iterate_entries);
#endif
  curr_fncs[if_end_cbd](c);
}
