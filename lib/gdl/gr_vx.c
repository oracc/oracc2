#include <oraccsys.h>
#include <unidef.h>
#include "gdllib.h"
#include "gdlr.h"

Node *vx_top_node = NULL;
static int gdlr_vx_g(Node *np, FILE *fp);
static int gdlr_vx_x(Node *np, FILE *fp);

int
gr_node_vx(Node *np, FILE *fp)
{
  if ('g' == np->name[0])
    {
      gdlr_openers(np, fp);
      if (!np->name[3])
	(void)gr_funcs[(int)np->name[2]](np, fp);
      else
	{
	  if (!strcmp(np->name, "g:gloss"))
	    (void)gr_funcs['G'](np, fp);
	  else if (strlen(np->name) == 4 && ('g' == np->name[3] || 'p' == np->name[3]))
	    gdlr_vx_g(np, fp); /*(void)gr_funcs[(int)np->name[3]](np, fp);*/ /* g:gg | g:gp */
	  else if (!strcmp(np->name, "g:nonw"))
	    gdlr_vx_x(np, fp);
	  else if (!strcmp(np->name, "g:sur"))
	    {
	      Node *k;
	      for (k = np->kids; k; k = k->next)
		gdlr_node(k, fp);
	    }
	  else
	    mesg_verr(np->mloc, "gr_node_vx: unhandled g: node %s", np->name);
	}
      gdlr_flags(np, fp);
      gdlr_closers(np, fp);
      if (np != vx_top_node)
	{
	  const char *d = prop_val(np, "g:delim");
	  if (d)
	    fputs(d, fp);
	}
    }
  else if ('n' == np->name[0])
    {
      gdlr_openers(np, fp);
      (void)gr_funcs[(int)np->name[2]](np, fp);
      gdlr_flags(np, fp);
      gdlr_closers(np, fp);
    }
  else
    mesg_verr(np->mloc, "gr_node_vx: unhandled node %s", np->name);

  if ('w' == np->name[2] && np->next)
    fputc(' ', fp);
  
  return 0;
}

/* This routine needs to use smart aliasing to normalize
   transliterations according to the lemmatization (and possibly the
   morphology) */
int
gdlr_oatf_text(Node *np, FILE *fp)
{
#if 0
  if (np->text)
    {
      if ('.' == *np->text || 'X' == *np->text || ('d' == *np->text && !np->text[1]))
	fputs(np->text, fp);
      else
	{
	  if (sll_has_sign_indicator((uccp)np->text))
	    {
	      const char *catf = hash_find(h_catf_sn, (uccp)np->text);
	      if (!catf)
		{
		  uccp lc = utf_lcase((uccp)np->text);
		  if (!(catf = hash_find(h_catf_sn, (uccp)lc)))
		    {
		      mesg_verr(np->mloc, "sign %s not found in C-ATF map\n", np->text);
		      catf = (ccp)utf2atf((uccp)np->text);
		    }
		}
	      fputs(catf, fp);
	    }
	  else
	    {
	      const char *catf = hash_find(h_catf, (uccp)np->text);
	      if (!catf)
		{
		  mesg_verr(np->mloc, "text %s not in C-ATF map\n", np->text);
		  catf = (ccp)utf2atf((uccp)np->text);
		}
	      fputs(catf, fp);
	    }
	}
    }
#endif
  return 0;
}

int
gdlr_vxc_openers(Node *np, FILE *fp)
{
  const char *o = prop_val(np, "g:o");
#if 0
  const char *ao = prop_val(np, "atf:o");
#endif
  if (o)
    fputs(o, fp);

#if 0
  if (ao)
    fputs(ao, fp);
#endif
  
  return 0;
}

int
gdlr_vxo_openers(Node *np, FILE *fp)
{
  const char *o = prop_val(np, "g:o");
#if 0
  const char *ao = prop_val(np, "atf:o");
#endif
  const char *ho = prop_val(np, "g:ho");
  if (o)
    fputs(o, fp);
  if (ho)
    fputs(U_ulhsq_u8str, fp);

#if 0
  if (ao)
    fputs(ao, fp);
#endif

  return 0;
}

int
gdlr_vxc_closers(Node *np, FILE *fp)
{
  const char *c = prop_val(np, "g:c");
#if 0
  const char *ac = prop_val(np, "atf:c");
#endif  
  const char *h = prop_val(np, "g:break");

  if (h && 'd' == *h)
    fputc('#', fp);

#if 0
  if (ac)
    fputs(ac, fp);
#endif
  
  if (c)
    fputs(c, fp);
  return 0;
}

int
gdlr_vxo_closers(Node *np, FILE *fp)
{
  const char *c = prop_val(np, "g:c");
#if 0
  const char *ac = prop_val(np, "atf:c");
#endif
  const char *h = prop_val(np, "g:break");
  const char *hc = prop_val(np, "g:hc");

  if (hc)
    fputs(U_urhsq_u8str, fp);
  else if (h && 'd' == *h)
    fputc('#', fp);

#if 0
  if (ac)
    fputs(ac, fp);
#endif

  if (c)
    fputs(c, fp);
  return 0;
}

static int
gdlr_vx_g(Node *np, FILE *fp)
{
  Prop *p = prop_find_kv(np->props, "g:type", NULL);
  if (p)
    {
      if (!strcmp(p->u.k->v, "correction"))
	{
	  gdlr_node(np->kids, fp);
	  fputc('!', fp);
	  gdlr_node(np->kids->next, fp);
	}
      else if (!strcmp(p->u.k->v, "alternation"))
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	  Prop *d = prop_find_kv(np->last->props, "g:delim", NULL);
	  if (d)
	    fputs(d->u.k->v, fp);
	}
      else if (!strcmp(p->u.k->v, "diszless"))
	fputs(np->text, fp);
      else if (!strcmp(p->u.k->v, "reordering") || !strcmp(p->u.k->v, "c"))
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	}
      else if (np->text)
	gdlr_text(np, fp);
      else
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	}
    }
  else if (np->text)
    gdlr_text(np, fp);
  else
    {
      Node *k;
      for (k = np->kids; k; k = k->next)
	gdlr_node(k, fp);
    }

  return 0;
}

static int
gdlr_vx_x(Node *np, FILE *fp)
{
  Prop *p = prop_find_kv(np->props, "g:type", NULL);
  const char *type = p ? p->u.k->v : "";
  if (!strcmp(type, "vari"))
    {
      fputs("(:", fp);
      fputs(np->text, fp);
      fputs(":) ", fp);
    }
  else if (!strcmp(type, "comment"))
    {
      fputs("(#", fp);
      fputs(np->text, fp);
      fputs("#) ", fp);      
    }
  else if (!strcmp(type, "dollar"))
    {
      fputs("($", fp);
      fputs(np->text, fp);
      fputs("$) ", fp);      
    }
  else if (!strcmp(type, "linebreak"))
    {
      fputs(" / ", fp);
    }
  else if (type)
    {
      mesg_verr(np->mloc, "gdrr_vx_x: unhandled g:x/g:nonw type `%s'\n", type);
    }
  else
    {
      if (!strcmp(np->text, "..."))
	{
	  gdlr_openers(np, fp);
	  fputs("...", fp);
	  gdlr_flags(np, fp);
	  gdlr_closers(np, fp);
	}
      else
	{
	  fputs(" (", fp);
	  fputs(np->text, fp);
	  fputs(") ", fp);
	}
    }
  return 0;
}

int
gdlr_vx_flags(Node *np, FILE *fp)
{
  const char *gc = (prop_val(np, "g:collated") ? "*" : "");
  const char *gq = (prop_val(np, "g:queried")  ? "?" : "");
  const char *gr = (prop_val(np, "g:remarked") ? "!" : "");
  const char *gu1 = prop_val(np, "g:uflag1");
  const char *gu2 = prop_val(np, "g:uflag2");
  const char *gu3 = prop_val(np, "g:uflag3");
  const char *gu4 = prop_val(np, "g:uflag4");
  if (gu1 || gu2 || gu3 || gu4)
    fprintf(stderr, "vxa_status_flag: no output defined for user flags.\n");
  fprintf(fp, "%s%s%s", gc, gr, gq);
  return 0;
}

GDLR_config *
gdl_render_setup_vx(int gdl_vx_mode, gdlr_node_fnc textfunc)
{
  GDLR_config *cp = &gdlr_wfa_config;
  (*cp)[0] = gr_node_vx;
  if (textfunc)
    (*cp)[1] = textfunc;
  else
    (*cp)[1] = gdlr_orig_text;
  if (bit_get(gdl_vx_mode, GDLR_VX_CATF))
    {
      (*cp)[2] = gdlr_vxc_openers;
      (*cp)[3] = gdlr_vxc_closers;
      (*cp)[4] = gdlr_vx_flags;
    }
  else if (bit_get(gdl_vx_mode, GDLR_VX_OATF))
    {
      (*cp)[2] = gdlr_vxo_openers;
      (*cp)[3] = gdlr_vxo_closers;
      (*cp)[4] = gdlr_vx_flags;
    }
  else /* GDLR_VX_IDENTITY */
    {
      (*cp)[2] = gdlr_vxo_openers;
      (*cp)[3] = gdlr_vxo_closers;
      (*cp)[4] = gdlr_vx_flags;
    }
  return cp;
}
