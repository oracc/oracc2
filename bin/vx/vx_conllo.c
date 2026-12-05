#include <oraccsys.h>
#include <gdllib.h>
#include "gdlr.h"
#include "vx.h"
#include "conll.h"

Node **tnodes;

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
  return list_join(wl, " ");
}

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
	  w->c.FORM = (ccp)gdl_render_str((uccp)w->c.FORM, vx_catf_config);
	  if ('_' != *w->c.LEMMA)
	    {
	      w->c.LEMMA = (ccp)gdl_render_str((uccp)w->c.LEMMA, vx_catf_config);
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
	    w->p.BASE = (ccp)gdl_render_str((uccp)w->p.BASE, vx_catf_config);
	}
      else if (w->dis)
	conll_misc(w, "LId", w->dis);

      conll_dump_word(w, fp);
    }
}

/* In CoNLL-O lines mode each line masquerades as a sentence */
void
vxc_lines(Conll_doc *d, Node **snp, Node **tnp, FILE *fp)
{
  extern int s_words;
  int i;
  for (i = 0; i < d->nsents; ++i)
    {
      List *w = list_create(LIST_SINGLE);
      Node *np, *end;
      for (np = snp[i], end = snp[i+1]; np; np = np->next)
	{
	  if (!strcmp(np->name, "xcl:l"))
	    list_add(w, np);
	  else if (!strcmp(np->name, "xcl:c"))
	    list_add_list(w, vx_tags(np, "xcl:l"));
	  else if (np == end)
	    break;
	}

      Conll_sent *s = conll_sent(d, list_len(w));

      s_words = 0;
      s->text = (char*)vxc_atf(w);

      size_t ignored;
      s_words = 0;
      FILE *cunp = open_memstream(&s->xsux, &ignored);
      for (np = list_first(w); np; np = list_next(w))
	vxc_cun(np, cunp);
      fclose(cunp);

      if (tnp && tnp[i])
	{
	  s_words = 0;
	  FILE *trap = open_memstream(&s->tren, &ignored);
	  node_iterator(tnp[i], trap, (nodehandler)vxc_tra, NULL);
	  fclose(trap);
	}

      vxc_words(s, w, fp);
    }
}

void
vxc_sentences(Conll_doc *d, Node **snp, Node **tnp, FILE *fp)
{
  extern int s_words;
  int i;
  for (i = 0; i < d->nsents; ++i)
    {
      List *w = vx_tags(snp[i], "xcl:l");
      Conll_sent *s = conll_sent(d, list_len(w));

      s_words = 0;
      s->text = (char*)vxc_atf(w);
      size_t ignored;
      s_words = 0;
      FILE *cunp = open_memstream(&s->xsux, &ignored);
      node_iterator(snp[i], cunp, (nodehandler)vxc_cun, NULL);
      fclose(cunp);

      if (tnp && tnp[i])
	{
	  s_words = 0;
	  FILE *trap = open_memstream(&s->tren, &ignored);
	  node_iterator(tnp[i], trap, (nodehandler)vxc_tra, NULL);
	  fclose(trap);
	}

      vxc_words(s, w, fp);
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
      Conll_doc *d = conll_doc(r, id, nm, 0);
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
	}
      else
	{
	  Node **snodes = vxc_snodes(tp, &d->nsents);
	  Node **tnodes = vxc_tnodes(tp, &ntran);
	  vxc_sentences(d, snodes, tnodes, fp);
	}
    }
}

void
vx_conllo(Tree *tp, FILE *fp)
{
  Conll_run *r = conll_init();
  vxc_doc(r, tp, fp);
  fputs("\n", fp);
  conll_term(r);
}
