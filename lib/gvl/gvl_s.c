#include <stdlib.h>
#include <wctype.h>
#include <memo.h>
#include <pool.h>
#include <oraccsys.h>
#include <lng.h>
#include <gdllib.h>
#include "gvl.h"
#include "unidef.h"

extern int gvl_strict;
extern int gvl_trace;

static const char *report = "https://oracc.museum.upenn.edu/osl/reportingnewvalues/";

extern struct lang_context *gdl_lang_context;

gvl_g *
gvl_s(Node *ynp)
{
  gvl_g *gp = NULL;
  unsigned const char *l = NULL;

  gp = memo_new(curr_sl->m);
  gp->utype = N_U_GVL;
  
  gp->orig = pool_copy((uccp)ynp->text, curr_sl->p);
  gp->type = ynp->name + 2;
  if ('g' == *gp->type)
    {
      if (sll_has_sign_indicator(gp->orig))
	{
	  gp->type = "s";
	  ynp->name = "g:s";
	}
      else
	{
	  gp->type = "v";
	  ynp->name = "g:v";
	}
    }
  else if ('B' == *gp->type)
    {
      /* This is a barenum--we need to sexify and return the result */
      if (strcmp(ynp->text, "0"))
	gvl_n_sexify(ynp);
      else
	{
	  gp->type = "n";
	  ynp->name = "g:n";
	}
      /*2026-04-07: changes to GDL tree mean this should need to return kids->user not ->user*/
      return NULL /*ynp->kids->user*/; /*A barenum sexify group can't have a user*/
    }
  else if ('N' == *gp->type)
    {
      /* This is N01 as @sign */
      gp->type = "s";
      ynp->name = "g:s";
    }
#if 0
  else if ('R' == *gp->type)
    {
      /* can't change this--gvl_valuqual/gvl_n rely on it */
    }
#endif

#if 1
  if (gdl_lang_context && !bit_get(gdl_lang_context->core->features, LF_PC|LF_SAC))
    return gp;
#else
  if ('a' != curr_lang && 's' != curr_lang && (curr_lang < '0' || curr_lang > '9'))
    return gp;
#endif
  if ((l = gvl_lookup(gp->orig)))
    {
      /* best case: g is a known sign or value; only n or N can have type 'R' here */
      if ('R' == *gp->type)
	{
	  gp->type = "n";
	  ynp->name = "g:n";
	  gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", ynp->text);
	}
      gp->oid = (ccp)l;
      gp->sign = gvl_lookup(sll_tmp_key(l,""));
      gp->c10e = gp->orig;
    }
  else if ('s' == *gp->type || 'N' == *gp->type)
    {
      const unsigned char *lg = NULL, *l = NULL;
      unsigned const char *c10e = NULL;
      if ((lg = utf_lcase(gp->orig)))
	c10e = gvl_s_c10e(lg);
      if (c10e)
	{
	  gp->oid = (ccp)gvl_lookup(c10e);
	  if ('N' == *gp->type)
	    gp->c10e = gp->orig;
	  else
	    gp->c10e = gp->sign = c10e;
	  if (gvl_strict && 'N' != *gp->type)
	    gp->mess = gvl_vmess("pseudo-signname %s should be %s", gp->orig, gp->sign);
	}
      else if (lg && (l = gvl_lookup(sll_tmp_key(lg, "q"))))
	{
	  gp->c10e = gp->sign = l; /* we should really set gp->sign to, say, #q and store l in a prop */
	  gp->mess = gvl_vmess("pseudo-signname %s must be qualified by one of %s",gp->orig,l);
	  gp->oid = ""; /* use empty string to mean value is known but not resolved yet */
	}
      else if (('3' == *lg || '4' == *lg) && 0xc3 == lg[1] && 0x97 == lg[2])
	{
	  char v[strlen((ccp)gp->orig)+3];
	  sprintf(v, "|%s|", gp->orig);
	  if ((l = gvl_lookup(sll_tmp_key((uccp)v,""))))
	    {
	      gp->c10e = gp->sign = l;
	      gp->oid = (ccp)gvl_lookup(l);
	    }
	  else if (!gvl_void_messages)
	      gp->mess = gvl_vmess("unknown 3× or 4× sign: %s", gp->orig);
	}
      else
	{
	  if (!gdl_legacy_check(ynp, gp->orig))
	    if (!gvl_void_messages
		&& (!ynp->next
		    || (strcmp(ynp->next->name, "g:a") && strcmp(ynp->next->name, "g:m"))))
	      gp->mess = gvl_vmess("unknown sign name: %s", gp->orig);
	}
    }
  else if ('l' == *gp->type)
    {
      if ((l = gvl_lookup(sll_tmp_key(gp->orig,"l"))))
	{
	  gp->type = "l";
	  gp->oid = (ccp)l;
	  gp->sign = gvl_lookup(l);
	  gp->c10e = gp->orig;
	}
      else
	{
	  if (!gdl_legacy_check(ynp, gp->orig))
	    if (!gvl_void_messages)
	      gp->mess = gvl_vmess("unknown signlist name: %s", gp->orig);
	}

    }
  else
    {
      const unsigned char *gq = gvl_lookup(sll_tmp_key(gp->orig,"q"));
      if (gq)
	{
	  char *gqo = NULL;
	  if ('o' == *gq)
	    gqo = (char*)sll_snames_of(gq);
	  gp->mess = gvl_vmess("value %s must be qualified with one of %s", gp->orig, gqo ? gqo : (char*)gq);
	  gp->oid = ""; /* use empty string to mean value is known but not resolved yet */
	  if (gqo)
	    free(gqo);
	}
      else if (*gp->orig == '*' && !gp->orig[1])
	{
	  gp->type = "p";
	  gp->c10e = gp->sign = (uccp)"DIŠ";
	  gp->oid = (ccp)gvl_lookup(gp->sign);
	}
      else
	{
	  unsigned char *u = gdl_unlegacy_str(ynp->mloc, gp->orig);
	  if (strcmp((ccp)u,(ccp)gp->orig))
	    {
	      if (!gdl_legacy && gdl_legacy_accented)
		mesg_verr(ynp->mloc, "must have #atf: use legacy when using accents like %s",
			  gp->orig);
	      gp->c10e = pool_copy(u, gdlpool);
#if 0
	      /* This currently assumes .atf but gvl* is used for other things as well */
	      (void)gdl_legacy_check(ynp,u);
#endif
	      if ((l = gvl_lookup(u)))
		{
		  gp->oid = (ccp)l;
		  gp->sign = gvl_lookup(sll_tmp_key(l,""));
		}
	    }
	  else
	    {
	      /* we can reach this with n or N when using a void signlist */
	      if ('R' == *gp->type && strlen((ccp)gp->orig) == 1 && (*gp->orig == 'n' || *gp->orig == 'N'))
		{
		  gp->type = "n";
		  ynp->name = "g:n";
		  if ('n' == *gp->orig)
		    {
		      gp->oid = (ccp)gvl_lookup((uccp)"N");
		      gp->sign = (uccp)"N";
		    }
		  gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", ynp->text);
		}
	      else
		{
		  /* don't warn about numbers/fractions because there
		     may be a qualification coming up */
		  unsigned const char *s = u;
		  while (isdigit(*s) || '/' == *s)
		    ++s;
		  if (*s)
		    {
		      if (!gvl_void_messages
			  && (!ynp->next
			      || (strcmp(ynp->next->name, "g:a")
				  && strcmp(ynp->next->name, "g:m"))))
			{
			  if (gvl_sans_report)
			    gp->mess = gvl_vmess("unknown sign/value: %s.", gp->orig);
			  else
			    gp->mess = gvl_vmess("unknown sign/value: %s. To request adding it please visit:\n\t%s",
						 gp->orig, report);			  
			}
		    }
		}
	    }
	}
    }

  return gp;
}

unsigned const char *
gvl_s_c10e(unsigned const char *orig)
{
  unsigned const char *l;
  if ((l = gvl_lookup(orig)))
    return gvl_lookup(sll_tmp_key(l,""));
  else
    return NULL;
}
