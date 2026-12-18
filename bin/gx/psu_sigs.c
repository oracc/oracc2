#include <oraccsys.h>
#include <cbd.h>
#include "gx.h"

static int eds;
extern int future_mode;

#if 0
static void
psu_ngms_list(List *sigs, MWE_type mt)
{
  char *sig;
  int psu_sense_rank = 1;
  for (sig = list_first(sigs); sig; sig = list_next(sigs))
    if (out_stdout)
      fprintf(stdout, "%s\n", sig);
    else
      cbd_sig_add_one((uccp)sig, psu_sense_rank-- > 0? 1 : 0, mt);
}
#endif

static void
psu_sigs_list(List *sigs, MWE_type mt)
{
  char *sig;
  int psu_sense_rank = 1;
  for (sig = list_first(sigs); sig; sig = list_next(sigs))
    if (out_stdout)
      fprintf(stdout, "%s\n", sig);
    else
      cbd_sig_add_one((uccp)sig, psu_sense_rank-- > 0 ? 1 : 0, mt);
}

unsigned char *
make_cgspe(Cgp *cp, Sense *sp)
{
  if (cp && cp->tight && sp && sp->mng && sp->pos)
    {
      char buf[strlen((ccp)cp->tight)
	       +strlen((ccp)sp->mng)+strlen((ccp)sp->pos)+strlen("//'0")];
      strcpy(buf, (ccp)cp->tight);
      char *brack = strchr(buf, ']');
      sprintf(brack, "//%s]%s'%s", sp->mng, cp->pos, sp->pos);
      return (ucp)strdup(buf);
    }
  else
    return NULL;
}

void
psu_ngms(Parts *p)
{
  Entry *ep = p->owner;
  Sense *sp;
  int psu_sense_rank = 1;
  if (ep->ed)
    ++eds;
  for (sp = list_first(ep->senses); sp; sp = list_next(ep->senses))
    {
      unsigned const char *cgspe, *dup = NULL;
      if (future_mode && (ep->ed || sp->ed))
	{
	  dup = cgspe = make_cgspe((ep->ed&&ep->ed->target) ? ep->ed->target : ep->cgp,
			     sp->ed ? sp->ed->sp : sp);
	}
      else
	{
	  if (sp->ed)
	    ++eds;
	  cgspe = sp->cgspe;
	}
      if (cgspe)
	{
	  char *buf = (char*)pool_alloc(strlen(p->owner->lang)+strlen((ccp)p->ngram)+strlen((ccp)cgspe)+strlen("%: +=  0"),
					csetp->pool);
	  sprintf(buf, "%%%s:%s += %s", p->owner->lang, p->ngram, cgspe);
	  if (dup)
	    free((char*)dup);
	  cbd_sig_add_one((uccp)buf, psu_sense_rank-- > 0 ? 1 : 0, ep->usage ? M_MWE_NGM : M_PSU_NGM);
	}
    }
}

int
psu_sigs(Entry *ep)
{
  eds = 0;
  Parts *p;
  for (p = list_first(ep->parts); p; p = list_next(ep->parts))
    psu_ngms(p);

  Cform *cfp;
  for (cfp = list_first(ep->forms); cfp; cfp = list_next(ep->forms))
    {
      List *sigs = cbd_psu_sigs(&cfp->f);
      if (sigs)
	psu_sigs_list(sigs, ep->usage ? M_MWE_SIG : M_PSU_SIG);
    }
  return eds;
}
