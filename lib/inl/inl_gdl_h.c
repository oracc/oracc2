#include <oraccsys.h>
#include <gt.h>
#include <gdllib.h>
#include <gdlparse.h>
#include "inl.h"

static Tree *inl_gdl_t = NULL;

void
inl_gdl_init(void)
{
  if (!inl_gdl_t)
    {
      inl_gdl_t = tree_init_mini();
      inl_gdl_t->user = gdl_GDL();
      gdlparse_init(inl_gdl_t->tm, inl_gdl_t->user);
    }
}

void
inl_gdl_term(void)
{
  if (inl_gdl_t)
    {
      gdl_GDL_free(inl_gdl_t->user);
      tree_term(inl_gdl_t);
      gdlparse_term();
    }
}

void
inl_gdl_h(Scan *sp, Scanseg *ssp, Tree *tp, char *s)
{
  if (!inl_gdl_t)
    inl_gdl_init();

  ssp->np = tree_add(sp->tree, NS_GDL, "g:gdl", sp->tree->curr->depth, NULL);
  ssp->np->mloc = &sp->mp;

  char buf[strlen(s)+(ssp->attr ? strlen(ssp->attr) : 0) + 2];
  if (ssp->attr && '%' == *ssp->attr)
    sprintf(buf, "%s %s", ssp->attr, s);
  else
    strcpy(buf, s);
  Tree *gtp = gt_get_tree();
  gdlparse_init(gtp->tm, gtp->user);
  Tree *ptp = gdlparse_string(&sp->mp, buf);
  tree_graft(ssp->np, ptp);
}
