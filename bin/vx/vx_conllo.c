#include <oraccsys.h>
#include <gdllib.h>
#include "gdlr.h"
#include "vx.h"
#include "conll.h"

Node **tnodes;

#if 1
static void
vxc_atf(List *w, FILE *fp)
{
  Node *np;
  for (np = list_first(w); np; np = list_next(w))
    {
      if (!strcmp(np->name, "xcl:l"))
	{
	  const char *ref = vx_att(np, "ref");
	  Node *gdl_np = vx_top_node = hash_find(xmlid_h, (uccp)ref);
	  gdl_render_fp(gdl_np, conllo_text == OM_CATF ? vx_catf_config : vx_oatf_config, fp);
	}
    }
}
#else
static unsigned char *
vxc_atf(List *w)
{
  List *wl = list_create(LIST_SINGLE);
  Node *np;
  for (np = list_first(w); np; np = list_next(w))
    {
      if (!strcmp(np->name, "xcl:l"))
	{
	  const char *ref = vx_att(np, "ref");
	  Node *gdl_np = vx_top_node = hash_find(xmlid_h, (uccp)ref);
	  if (conllo_text == OM_CATF)
	    list_add(wl, gdl_render(gdl_np, vx_catf_config));
	  else
	    list_add(wl, gdl_render(gdl_np, vx_oatf_config));
	}
    }
  ucp ret = list_join(wl, " ");
  free(wl);
  return ret;
}
#endif

static void
vxc_cun(Node *np, FILE *fp)
{
  if (!strcmp(np->name, "xcl:l"))
    {
      const char *ref = vx_att(np, "ref");
      Node *gdl_np = hash_find(xmlid_h, (uccp)ref);
      vx_cun_node(gdl_np, fp);
    }
}

static void
vxc_tra(Node *np, FILE *fp)
{
  vx_tra_node(np, fp);
}

void
vxc_words(Conll_sent *s, List *wl, FILE *fp)
{
  Node *lp;
  for (lp = list_first(wl); lp; lp = list_next(wl))
    {
      Conll_word *w = conll_word(s);
      Node *xff = lp->kids;
      w->c.ID = (ccp)pool_copy((uccp)itoa(s->windex), tm_pool(s->doc->tree));
      w->c.FORM = vx_att(xff, "form");
      char *bs = strchr(w->c.FORM, '\\'); if (bs) *bs = '\0';
      w->c.UPOS = vx_att(xff, "epos");
      w->c.XPOS = w->c.FEATS = w->c.HEAD = w->c.DEPREL = w->c.DEPS = "_";
      w->p.LANG = vx_att(xff, "xml:lang");
      w->p.CF = vx_att(xff, "cf");
      w->p.GW = vx_att(xff, "gw");
      w->p.SENSE = vx_att(xff, "sense");
      w->p.POS = vx_att(xff, "pos");
      w->p.EPOS = vx_att(xff, "epos");
      w->p.BASE = vx_att(xff, "base");
      w->p.CONT = vx_att(xff, "cont");
      w->p.M1 = vx_att(xff, "morph");
      w->p.M2 = vx_att(xff, "morph2");
      w->p.STEM = vx_att(xff, "stem");
      w->p.NORM = vx_att(xff, "norm");
      if (w->p.CF)
	{
	  char cgp[strlen(w->p.CF)+strlen(w->p.GW)+strlen(w->p.POS)+strlen("[]0")];
	  sprintf(cgp, "%s[%s]%s", w->p.CF, w->p.GW, w->p.POS);
	  w->c.LEMMA = vx_epsd_cft(cgp);
	  w->dis = vx_epsd_dis(cgp);
	  w->p.OID = vx_epsd_oid(cgp);
	  char cgspe[strlen(cgp)+strlen(w->p.SENSE)+strlen(w->p.EPOS)+strlen("//'0")];
	  sprintf(cgspe, "%s[%s//%s]%s'%s", w->p.CF, w->p.GW, w->p.SENSE, w->p.POS, w->p.EPOS);
	  w->p.SENSEID = vx_epsd_sid(cgspe);
	  w->p.LEMMAC = vx_epsd_ucun(w->c.LEMMA);
	  w->p.FORMC = vx_epsd_ucun(w->c.FORM);
	  if (w->p.BASE)
	    w->p.BASEC = vx_epsd_ucun(w->p.BASE);
	}
      else
	{
	  w->c.LEMMA = "_";
	  w->c.UPOS = "X";
	}
      w->ref = vx_att(lp, "ref");
      w->lp = lp;
      w->wp = hash_find(xmlid_h, (uccp)w->ref);
      w->atfl = vx_att(w->wp, "atfl");
      w->atfw = vx_att(w->wp, "atfw");
      w->wid = vx_att(w->wp, "xml:id");
      w->lid = vx_att(w->wp->rent, "xml:id");
      w->lbl = vx_att(w->wp->rent, "label");
      /* Defer C-ATF of requisite fields until after the ePSD-related
       * data has been setup because that needs to be in O-ATF
       */
      if (conllo_text == OM_CATF)
	{
	  ucp f = hash_find(h_catf_str, (uccp)w->c.FORM);
	  if (!f)
	    {
	      ucp rf = gdl_render_str(lp->mloc, (uccp)w->c.FORM, vx_catf_config);
	      f = hpool_copy((uccp)rf,p_catf);
	      free(rf);
	      if (strcmp((ccp)f, w->c.FORM))
		hash_add(h_catf_str, (uccp)hpool_copy((uccp)w->c.FORM,p_catf), (void*)f);
	      else
		hash_add(h_catf_str, f, f);
	    }
	  w->c.FORM = (ccp)f;
	  if ('_' != *w->c.LEMMA)
	    {
	      f = hash_find(h_catf_str, (uccp)w->c.LEMMA);
	      if (!f)
		{
		  ucp rf = gdl_render_str(lp->mloc, (uccp)w->c.LEMMA, vx_catf_config);
		  f = hpool_copy((uccp)rf,p_catf);
		  free(rf);
		  if (strcmp((ccp)f, w->c.LEMMA))
		    hash_add(h_catf_str, (uccp)hpool_copy((uccp)w->c.LEMMA,p_catf), (void*)f);
		  else
		    hash_add(h_catf_str, f, f);
		}
	      w->c.LEMMA = (ccp)f;

	      if (w->dis && '_' != *w->dis)
		{
		  const char *dis = strrchr(w->dis, '-');
		  char buf[strlen(w->c.LEMMA)+strlen(w->dis)+1];
		  strcpy(buf, w->c.LEMMA);
		  if (dis)
		    strcat(buf, dis);
		  w->dis = (ccp)pool_copy((uccp)buf, tm_pool(s->doc->tree));
		  conll_misc(w, "LId", w->dis);
		}
	    }
	  if (w->p.BASE)
	    {
	      f = hash_find(h_catf_str, (uccp)w->p.BASE);
	      if (!f)
		{
		  ucp rf = gdl_render_str(lp->mloc, (uccp)w->p.BASE, vx_catf_config);
		  f = hpool_copy((uccp)rf,p_catf);
		  free(rf);
		  if (strcmp((ccp)f, w->p.BASE))
		    hash_add(h_catf_str, (uccp)hpool_copy((uccp)w->p.BASE,p_catf), (void*)f);
		  else
		    hash_add(h_catf_str, f, f);
		}
	      w->p.BASE = (ccp)f;
	    }
	}
      else if (w->dis)
	conll_misc(w, "LId", w->dis);

      conll_dump_word(w, fp);

      if (w->lmisc)
	list_free(w->lmisc, NULL);
    }
}

static void
vxc_sent_line(Conll_doc *d, Node **snp, Node **tnp, FILE *fp, int i, List *w)
{
  extern int s_words;

  Conll_sent *s = conll_sent(d, list_len(w));

  fprintf(fp, "# sent_id = %s.%c%s\n", d->doc_id, *d->mode, s->sent_id);

  s_words = 0;
  fputs("# text = ", fp);
  vxc_atf(w, fp);
  fputc('\n', fp);
  
  if (tnp && tnp[i])
    {
      s_words = 0;
      fputs("# text_en = ", fp);
      node_iterator(tnp[i], fp, (nodehandler)vxc_tra, NULL);
      fputc('\n', fp);
    }

  fputs("# xsux = ", fp);
  if ('l' == d->mode[0])
    {
      Node *np;
      for (np = list_first(w); np; np = list_next(w))
        vxc_cun(np, fp);
    }
  else
    node_iterator(snp[i], fp, (nodehandler)vxc_cun, NULL);
  fputc('\n', fp);
  
  vxc_words(s, w, fp);
  fputc('\n', fp);

  list_free(w, NULL);
}

/* In CoNLL-O lines mode each line masquerades as a sentence */
void
vxc_lines(Conll_doc *d, Node **snp, Node **tnp, FILE *fp)
{
  extern int s_words;
  int i;
  d->sents = memo_new_array(d->run->m_sent, d->nsents);
  for (i = 0; i < d->nsents; ++i)
    {
      List *w = list_create(LIST_SINGLE);
      Node *np, *end;
      for (np = snp[i], end = snp[i+1]; np; np = np->next)
	{
	  if (!strcmp(np->name, "xcl:l"))
	    list_add(w, np);
	  else if (!strcmp(np->name, "xcl:c"))
	    {
	      List *c = vx_tags(np, "xcl:l");
	      list_add_list(w, c);
	      memo_list_list(c);
	    }
	  else if (np == end)
	    break;
	}

      vxc_sent_line(d, snp, tnp, fp, i, w);
    }
}

void
vxc_sentences(Conll_doc *d, Node **snp, Node **tnp, FILE *fp)
{
  extern int s_words;
  int i;
  d->sents = memo_new_array(d->run->m_sent, d->nsents);
  for (i = 0; i < d->nsents; ++i)
    {
      List *w = vx_tags(snp[i], "xcl:l");

      vxc_sent_line(d, snp, tnp, fp, i, w);

#if 0
      Conll_sent *s = conll_sent(d, list_len(w));

      fprintf(fp, "# sent_id = %s.%c%s\n", d->doc_id, *d->mode, s->sent_id);

      s_words = 0;
      fputs("# text = ", fp);
      vxc_atf(w, fp);
      fputc('\n', fp);

      if (tnp && tnp[i])
	{
	  size_t ignored;
	  s_words = 0;
	  FILE *trap = open_memstream(&s->tren, &ignored);
	  node_iterator(tnp[i], trap, (nodehandler)vxc_tra, NULL);
	  fclose(trap);
	  if (s->tren)
	    {
	      fprintf(fp, "# text_en = %s\n", s->tren);
	      free(s->tren);
	    }
	}

      fprintf(fp, "# xsux = ",);
      node_iterator(snp[i], fp, (nodehandler)vxc_cun, NULL);
#endif
    }
}

static Node **
vxc_lnodes(Tree *tp, int *nsp)
{
  Node *xcl = vx_component(tp, "xcl:xcl");
  if (xcl)
    {
      List *s = vx_tags_by_attr(xcl, "xcl:d", "type", "line-start", 0);
      if (s)
	{
	  *nsp = list_len(s);
	  Node **ret = (Node**)list2array(s);
	  list_free(s, NULL);
	  return ret;
	}
      else
	{
	  *nsp = 0;
	  return NULL;
	}      
    }
  return NULL;
}

static Node **
vxc_snodes(Tree *tp, int *nsp)
{
  Node *xcl = vx_component(tp, "xcl:xcl");
  if (xcl)
    {
      List *s = vx_tags_by_attr(xcl, "xcl:c", "type", "sentence", 0);
      if (s)
	{
	  *nsp = list_len(s);
	  return (Node**)list2array(s);
	}
      else
	{
	  *nsp = 0;
	  return NULL;
	}      
    }
  return NULL;
}

Node **
vxc_tnodes(Tree *tp, int *ntp)
{
   Node *tra = vx_component(tp, "xtr:translation");
   if (tra)
     {
       List *divs = vx_tags_by_attr(tra, "xh:div", "data-unit", NULL, 0);
       if (list_len(divs))
	 {
	   *ntp = list_len(divs);
	   return (Node**)list2array(divs);
	 }
       else
	 {
	   *ntp = 0;
	   return NULL;
	 }
     }
   return NULL;
}

void
vxc_doc(Conll_run *r, Tree *tp, FILE *fp)
{
  int ntran;
  Node *tlit = vx_component(tp, "composite");
  if (!tlit)
    tlit = vx_component(tp, "transliteration");
  if (tlit)
    {
      const char *id = (ccp)pool_copy((uccp)vx_att(tlit, "xml:id"), tm_pool(tp));
      const char *nm = (ccp)pool_copy((uccp)vx_att(tlit, "n"), tm_pool(tp));
      Conll_doc *d = conll_doc(r, id, nm);
      d->tree = tp;
      d->start = tlit;
      d->atff = vx_att(tp->root, "atff");
      d->project = vx_att(tlit, "project");

      Node *xcl = vx_component(d->tree, "xcl:xcl");
      if (xcl)
	{
	  const char *line_is_unit = prop_val(xcl, "line-is-unit");
	  if (line_is_unit || conll_lines)
	    d->mode = "lines";
	  else
	    d->mode = "sentences";
	}
      else
	{
	  fprintf(stderr, "vx: no xcl found in %s\n", d->atff);
	  return;
	}
      
      conll_dump_dochead(d, fp);

      if (conll_lines)
	{
	  Node **lnodes = vxc_lnodes(tp, &d->nsents);
	  Node **tnodes = vxc_tnodes(tp, &ntran);
	  vxc_lines(d, lnodes, tnodes, fp);
	  free(lnodes);
	  if (tnodes)
	    free(tnodes);
	}
      else
	{
	  Node **snodes = vxc_snodes(tp, &d->nsents);
	  Node **tnodes = vxc_tnodes(tp, &ntran);
	  vxc_sentences(d, snodes, tnodes, fp);
	  free(snodes);
	  if (tnodes)
	    free(tnodes);
	}
    }
}

void
vx_conllo(Tree *tp, FILE *fp)
{
  Conll_run *r = conll_init();
  vxc_doc(r, tp, fp);
  conll_term(r);
}
