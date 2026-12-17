#include <oraccsys.h>
#include <sll.h>
#include <gdllib.h>
#include "gvl.h"

void
gvl_n(Node *ynp)
{
  Node *nnp = ynp;
  gvl_g *nq = NULL;
  unsigned const char *l = NULL;
  unsigned char *p = NULL;

  if (!nnp->kids->text && nnp->kids->next->text)
    nnp = nnp->kids;

  /* This pool_alloc is persistent because it goes into the sl hash */
#if 1
  char n[strlen(nnp->kids->text) + strlen(nnp->kids->next->text) + 3];
  sprintf(n, "%s(%s)", nnp->kids->text, nnp->kids->next->text);
  p = (ucp)hpool_copy((uccp)n, curr_sl->p);
#else
  p = (ucp)pool_alloc(strlen(nnp->kids->text) + strlen(nnp->kids->next->text) + 3, curr_sl->p);
  sprintf((char*)p, "%s(%s)", nnp->kids->text, nnp->kids->next->text);
#endif

  if (ynp->kids && ynp->kids->next && N_U_GVL == ynp->kids->next->utype)
    {
      const char *m = (ccp)((gvl_g*)ynp->kids->next->user)->mess;
      if (m && strstr(m, "unknown sign name"))
	{
	  ((gvl_g*)ynp->kids->next->user)->mess = NULL;
	  mesg_remove_error(ynp->kids->next->mloc->file, ynp->kids->next->mloc->line, "unknown sign name");
	}
    }
  
  /* make sure these are all fixed even if the num is in the hash */
  ynp->name = "g:n";
  ynp->kids->name = "g:r";

  if (gdl_pending_varo)
    {
      gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "g:varo", gdl_pending_varo);
      gdl_pending_varo = NULL;
    }

  if (lst)
    {
      /* reset state: copy lst (which points to last grapheme in g:n),
	 zero lst, and create a new lst which belongs to the g:n node; OR
	 this with the g:r node state */
      gdlstate_t *rstp = prop_state(ynp->kids, 0L);
      gdlstate_t rstx = *rstp;
      *rstp = 0L;  
      gdlstate_t nst = *lst;
      *lst = (gdlstate_t)0;
      lst = prop_state(ynp, rstx|nst);
    }
  
  /* WATCHME: is this coercion to g:s or g:v really safe? */
  if (strcmp(ynp->kids->next->name, "g:c"))
    ynp->kids->next->name = ((sll_has_sign_indicator((uccp)ynp->kids->next->text) ? "g:s" : "g:v"));

  if (!(nq = hash_find(curr_sl->h, p)))
    {
      nq = memo_new(curr_sl->m);
      nq->utype = N_U_GVL;
      nq->type = "n";
      nq->c10e = nq->orig = (uccp)p; /* no c10e for numbers yet */
      hash_add(curr_sl->h, nq->orig, nq); /* nq->orig is in curr_sl->p */
      if ((l = gvl_lookup(p)))
	{
	  nq->oid = (ccp)l;
	  nq->sign = gvl_lookup(sll_tmp_key(l,""));
	}
      else
	{
	  const unsigned char *lg = utf_lcase(p);
	  if ((l = gvl_lookup(p)) || (l = gvl_lookup(lg)))
	    {
	      nq->oid = (ccp)l;
	      nq->sign = gvl_lookup(sll_tmp_key(l,""));
	    }
	  else if ('n' == *lg)
	    {
	      char *oneify = strdup((ccp)p);
	      *oneify = '1';
	      if (!(l = gvl_lookup((uccp)oneify)))
		{
		  free(oneify);
		  oneify = strdup((ccp)lg);
		  *oneify = '1';
		  l = gvl_lookup((uccp)oneify);
		}
	      if (l)
		{
		  nq->oid = (ccp)l;
		  nq->sign = gvl_lookup(sll_tmp_key(l,""));
		}
	      else
		{
		  if (!gvl_void_messages)
		    nq->mess = gvl_vmess("expected to validate %s via %s but %s doesn't exist", p, oneify, oneify);
		}
	      if (oneify)
		free(oneify);
	    }
	  else
	    {
	      if (!gvl_void_messages)
		nq->mess = gvl_vmess("unknown numeric sign: %s", p);
	    }
	}
    }
  if (gdl_orig_mode)
    {
      ynp->text = (ccp)nq->orig;
      gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)nq->orig);
    }
  else
    {
      /* This will change if we start c10e for g:n */
      ynp->text = (ccp)nq->orig;
      gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)nq->orig);
    }
  ynp->user = nq;
  ynp->utype = N_U_GVL;
}

void
gvl_n_sexify(Node *ynp)
{
  unsigned char *p = (ucp)pool_alloc(strlen(ynp->text) + strlen("diš") + 3, curr_sl->p);
  sprintf((char*)p, "%s(%s)", ynp->text, "diš");

#if 0
  /* ignore caching for now because it's complicated to repeat the
     actions here for subsequent occurrences of the same sexified
     decimal */
  gvl_g *nq = NULL;
  if (!(nq = hash_find(curr_sl->h, p)))
    {
#endif
      Tree *ntp = tree_init_mem(ynp->tree->tm);
      Node *top = NULL;
      int sexnum = atoi(ynp->text);

      memo_list(ntp);
      top = tree_root(ntp, NS_GDL, "g:gg", 1, ynp->mloc);
      gdl_prop_kv(top, GP_ATTRIBUTE, PG_GDL_INFO, "g:type", "diszless");

      if (sexnum > 0)
	{
	  if (!gdl_no_xml_ids)
	    gdl_prop_kv(top, GP_ATTRIBUTE, PG_GDL_INFO, "xml:id",
			(ccp)pool_copy((uccp)gdl_grapheme_id(), gdlpool));

	  int gnx = gdl_no_xml_ids;
	  gdl_no_xml_ids = 1;
	  char *lnp = NULL;
	  /* sexify the decimal number */
	  unsigned char *snum = sexify(sexnum, "d");
	  
	  /* split it into a list if it is, e.g., 1(u) 2(diš) */
	  List *sl = list_from_str((char *)snum, NULL, LIST_SINGLE);

	  /* create a q-node for each element in the list */
	  for (lnp = list_first(sl); lnp; lnp = list_next(sl))
	    {
	      char *n = NULL, *q = NULL;
	      char *tmp = strdup(lnp);
	      Node *qnp = NULL;
	      n = q = tmp;
	      while (*q && '(' != *q)
		++q;
	      if ('(' == *q)
		{
		  char *qt = NULL;
		  *q++ = '\0';
		  qt = q;
		  while (*qt && ')' != *qt)
		    ++qt;
		  if (*qt)
		    *qt = '\0';
		}
	      else
		mesg_err(ynp->mloc, "internal error: sexify returned number without parens");	      
	      gdl_push(ntp, "g:q");
	      qnp = gdl_number(ynp->mloc, ntp, (ccp)pool_copy((uccp)n,ynp->tree->tm->pool));
	      qnp = qnp->rent;

	      if (*q)
		gdl_graph(ynp->mloc,ntp,(ccp)pool_copy((uccp)q,ynp->tree->tm->pool));
	      
	      /* process each q-node as though it were a regular qualified number */
	      gvl_n(qnp);
	      gdl_pop(ntp, "g:q");
	      free(tmp);
	    }

	  list_free(sl, NULL);
	  
	  /* on the singleton or group set a property that this has been
	     sexified and record the original number in the text field */
	  gdl_prop(top, GP_SEXIFY, PG_GDL_INFO);
	  top->text = (void*)ynp->text;

	  /* transfer any other properties from the original node to
	     the g:gp; this ensures that in '1!' the '!' is raised to
	     the top level */
	  prop_merge(top->props, ynp->props);
	  prop_drop_kv(top->props, "xml:id", NULL);
	  /* update the ynp data with the sexified data */
	  node_replace(top, ynp);
	  lgp = ynp; /* set lgp to that g:delim will be put on the g:gg */

	  /* transfer g:r props to g:n props */
	  prop_merge(top->kids->props, top->kids->kids->props);
#if 1
	  top->kids->kids->props = NULL;
#else
	  prop_drop_kv(top->kids->kids->props, "xml:id", NULL);
#endif
	  gdl_no_xml_ids = gnx;
	}
      else if (!strcmp(ynp->text, "00"))
	{
	  gvl_g*gp = memo_new(curr_sl->m);
	  gp->utype = N_U_GVL;
	  ynp->name = "g:n";
	  gp->orig = (uccp)ynp->text;
	  gp->type = ynp->name + 2;
	  if ((gp->oid = (ccp)gvl_lookup(gp->orig)))
	    gp->sign = gvl_lookup((uccp)gp->oid);
	  else
	    gp->sign = gp->orig;
	  gp->c10e = gp->orig;
	  ynp->user = gp;
	  ynp->utype = N_U_GVL;
	}      
      else
	{
	  /* n/N */;
	}
#if 0
    }
#endif
}
