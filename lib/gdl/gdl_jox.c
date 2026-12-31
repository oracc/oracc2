#include <stdio.h>
#include <tree.h>
#include <rnvxml.h>
#include <gdltype.h>
#include <gdllib.h>
#include <joxer.h>

#if 0
extern int trace_mode;
#endif

/**This module requires rnvif setup to have been done first
 *
 * oflag gives an opener status [not currently used; probably needs deprecating]
 *
 * nflag is 0 for no processing of np->next; 1 for do processing of np->next
 */
static void
grx_jox_node(Node *np, int oflag, int nflag)
{
  Node *npp;
  int need_closer = 1;
  const char *nodename = np->name;
  Ratts *r = NULL;
  const char **p = NULL;

#if 0
  if (!strcmp(nodename, "g:field"))
    nodename = "f";
  else if (!strcmp(nodename, "g:cell"))
    nodename = "c";

  if (trace_mode)
    fprintf(stderr, "grx_jox_node: nodename=%s; text=%s; oflag=%d; nflag=%d\n", nodename, np->text, oflag, nflag);
#endif
  
  if (!strcmp(np->name, "g:z"))
    return;
  
  if (!strcmp(np->name, "g:l"))
    nodename = "g:s";
  else if (!strcmp(np->name, "g:gp"))
    nodename = "g:g";
  
  if (!strcmp(nodename, "g:w") || !strcmp(nodename, "n:w"))
    {
      if (joxer_mode != JOXER_XML)
	joxer_ao("j:w");
      joxer_ea(np->mloc, nodename,
	       (r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)))));
      need_closer = 3;
      if (p)
	{
	  free(p);
	  p = NULL;
	}
      if (r)
	{
	  free(r->atts);
	  free(r->qatts);
	  free(r);
	  r = NULL;
	}
    }
  else if (!strcmp(np->name, "g:o"))
    {
      const char *type = NULL;
      char text[2];
      text[0] = '\0';
      switch (*(unsigned char *)np->text)
	{
	case '-':
	case '\0':
	  type = NULL;
	  break;
	case ':':
	  type = "reordered";
	  break;
	case '.':
	  type = "beside";
	  break;
	case '&':
	  type = "above";
	  break;
	case '@':
	  type = "opposing";
	  break;
	case '%':
	  type = "crossing";
	  break;
	case '+':
	  type = "joining";
	  break;
	case 0xc3:
	  type = "containing";
	  break;
	case '3':
	case '4':
	  type = "repeated";
	  *text = *np->text;
	  text[1] = '\0';
	  break;
	default:
	  fprintf(stderr, "unhandled character '%c' in delimiter node\n", *np->text);
	  break;
	}
      if (type)
	{
	  struct rnvval_atts *r;
	  if (*text)
	    joxer_eto(np->mloc, "g:o", r = rnvval_aa("x", "g:type", type, NULL), text);
	  else
	    joxer_ec(np->mloc, "g:o", r = rnvval_aa("x", "g:type", type, NULL));
	  rnvval_free_atts(r);
	}
      else
	return; /* don't go any further because we don't want to process np->next */
      
      need_closer = 0;
    }
  else if (!np->kids && (!strcmp(nodename, "g:s") || !strcmp(nodename, "g:v")
			 || !strcmp(nodename, "g:b") || !strcmp(nodename, "g:m")
			 || !strcmp(nodename, "g:a") || !strcmp(nodename, "g:p")
			 || !strcmp(nodename, "g:r") || !strcmp(nodename, "g:t")
			 || !strcmp(nodename, "n:s")
			 ))
    {
      gdlstate_t s = prop_get_state(np);
      if (s)
	gdlstate_props(np, s);
      Rats *r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)));
      if (1/*oflag*/)
	joxer_eto(np->mloc, nodename, r, np->user ? (ccp)((gvl_g*)np->user)->orig : np->text);
      else
	joxer_et(np->mloc, nodename, r, np->user ? (ccp)((gvl_g*)np->user)->orig : np->text);
      need_closer = 0;
      if (p)
	{
	  free(p);
	  p = NULL;
	}
      if (r)
	{
	  free(r->atts);
	  free(r->qatts);
	  free(r);
	  r = NULL;
	}
    }
  else if (!strcmp(nodename, "g:s") || !strcmp(nodename, "g:v")
	   || !strcmp(nodename, "g:c") || !strcmp(nodename, "g:g")
	   || !strcmp(nodename, "g:n"))
    /* singleton with kids, i.e., g:b and mods */
    {
      gdlstate_t s = prop_get_state(np);
      if (s)
	gdlstate_props(np, s);
      char jname[4]; strcpy(jname,nodename); *jname = 'j';
      joxer_ea(np->mloc, nodename,
	       (r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)))));
      joxer_ao(jname);
      need_closer = 4;
      if (p)
	{
	  free(p);
	  p = NULL;
	}
      if (r)
	{
	  free(r->atts);
	  free(r->qatts);
	  free(r);
	  r = NULL;
	}
    }
  else if (!strcmp(np->name, "g:b"))
    {
      need_closer = 0;
    }
  else if (!strcmp(np->name, "g:x")
	   || (!strcmp(np->name, "g:nonw") && !np->kids))
    {
      gdlstate_t s = prop_get_state(np);
      if (s)
	gdlstate_props(np, s);
      if (np->text)
	joxer_et(np->mloc, nodename,
		 (r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)))),
		 np->text);
      else
	joxer_ec(np->mloc, nodename,
		 (r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)))));
      need_closer = 0;
      if (p)
	{
	  free(p);
	  p = NULL;
	}
      if (r)
	{
	  free(r->atts);
	  free(r->qatts);
	  free(r);
	  r = NULL;
	}
      /*return;*/
    }
  else
    {
      gdlstate_t s = prop_get_state(np);
      if (s)
	gdlstate_props(np, s);
      joxer_ea(np->mloc, nodename,
	       (r = rnvval_aa_ccpp((p = prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)))));
      if (p)
	{
	  free(p);
	  p = NULL;
	}
      if (r)
	{
	  free(r->atts);
	  free(r->qatts);
	  free(r);
	  r = NULL;
	}
      if (!strcmp(np->name, "g:gg") && prop_find_kv(np->props, "g:type", "diszless"))
	joxer_eto(np->mloc, "g:t", NULL, np->text);
    }

  for (npp = np->kids; npp; npp = npp->next)
    grx_jox_node(npp, need_closer, 0);

  switch (need_closer)
    {
    case 1:
      joxer_ac();
      joxer_ee(np->mloc, nodename);
      joxer_ac();
      break;
    case 2:
      joxer_ee(np->mloc, nodename);
      break;
    case 3:
      joxer_ee(np->mloc, nodename);
      joxer_ac();
      break;
    case 4:
      joxer_ac();
      joxer_ee(np->mloc, nodename);
      break;
    }

  if (nflag && np->next)
    grx_jox_node(np->next, 0, 1);
}

void
grx_jox(Node *np, const char *gdltag)
{
  if (gdltag)
    {
      joxer_ea(np->mloc, gdltag, rnvval_aa_ccpp(prop_ccpp(np->props, GP_ATTRIBUTE, PG_GDL_INFO)));
      if (joxer_mode != JOXER_XML)
	joxer_ao("j:w");
    }

  grx_jox_node(np, 0, 1);

  if (joxer_mode != JOXER_XML)
    {
      joxer_ac();
      if (gdltag)
	joxer_ee(np->mloc, gdltag);
    }
}

/* Caller ax uses this for any node that has ns=NS_GDL */
int
grx_jox_gdl(Node *np, Node *gdl)
{
  if (np)
    grx_jox_node(np, 0, 0);
  return 0;
}

void
grx_jox_tx_o_wrapper(Node *np, void *user)
{
  grx_jox_gdl(np, NULL);
}

void
grx_jox_tx_c_wrapper(Node *np, void *user)
{
}
