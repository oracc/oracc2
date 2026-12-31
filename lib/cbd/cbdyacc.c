#include <oraccsys.h>
#include <ctype128.h>
#include <wchar.h>
#include <wctype.h>
#include <hash.h>
#include <mesg.h>
#include <lng.h>
#include <bits.h>
#include <gdllib.h>
#include <gt.h>
#include "cbd.h"
#include "cbd.tab.h"

extern int bang, star, base_comma;
static List *curr_base_list = NULL;
struct parts *curr_parts;
List *cmt_queue = NULL;

int cbd_dotforms = 0;
int dupform_reverse = 0; /* report the first instance not the
			    duplicate; useful for stepping through
			    epsd2/sux.forms rather than sux.glo */

Cbds *csetp, cbdset;

static void cbd_bld_set(void);

Hash *cbds = NULL;
static Hash *hprefs = NULL, *hentry_lines = NULL;

#define cmts(l) (l) = cmt_queue , cmt_queue = NULL;

void
cbd_set_prefs(Hash *h)
{
  hprefs = h;
}

void
cbd_set_entry_lines(Hash *h)
{
  hentry_lines = h;
}

struct alias *
cbd_bld_alias(YYLTYPE l, struct entry *e)
{
  struct alias *a = memo_new(e->owner->aliasmem);
  a->l = l;
  cmts(a->l.user);
  list_add(e->aliases, a);
  a->cgp = cgp_get_one();
  hash_add(e->owner->haliases, a->cgp->tight, e);
  return a;
}

void
cbd_bld_allow(YYLTYPE l, struct entry *e, unsigned char *lhs, unsigned char *rhs)
{
  struct allow *ap = NULL;
  Hash *h_a, *h_b;

  if (!e->b_allow)
    e->b_allow = hash_create(1024);
  if (!e->allows)
    e->allows = list_create(LIST_SINGLE);

  ap = memo_new(e->owner->allowmem);
  ap->lhs = lhs;
  ap->rhs = rhs;
  ap->l = l;
  cmts(ap->l.user);
  list_add(e->allows, ap);

  h_a = hash_find(e->b_allow, lhs);
  h_b = hash_find(e->b_allow, rhs);
  if (!h_a)
    {
      h_a = hash_create(1);
      hash_add(h_a, rhs, ap);
      hash_add(e->b_allow, lhs, h_a);
    }
  if (!h_b)
    {
      h_b = hash_create(1);
      hash_add(h_b, lhs, ap);
      hash_add(e->b_allow, rhs, h_b);
    }
}

static char cbdsignindicator[256] = {
  ['A'] = 1,
  ['E'] = 1,
  ['I'] = 1,
  ['U'] = 1,
  ['F'] = 1,
  ['N'] = 1,
  ['O'] = 1,
  ['P'] = 1,
  ['S'] = 1,
  ['X'] = 1
};

/* At parse time we just save the bases in a list of lists */
void
cbd_bld_bases_pri(YYLTYPE l, struct entry *e, unsigned char *lang, unsigned char *p)
{
  if (p && strlen((ccp)p))
    {
      if ('\n' == *p)
	{
	  if (!list_len(e->bases))
	    mesg_verr(&l, "empty @bases entry");
	}
      else
	{
	  /* trap missing space before alt base */
	  unsigned char *paren = (ucp)strchr((ccp)p, '(');
	  if (paren)
	    {
	      if (paren > p)
		{
		  if (isdigit(paren[-1])) /* allow 1(diš) */
		    goto POK;
		}
	      ++paren;
	      while (')' != *paren)
		{
		  if (cbdsignindicator[*paren])
		    goto POK;
		  else
		    ++paren;
		}
	      if (')' == *paren)
		mesg_verr(&l, "missing space before '(' of alt base '%s'", p);
	    }
	POK:
	  {
	    struct loctok *ltp = cbd_bld_loctok(&l,e,p);
	    ltp->lang = (const char*)lang;
	    if (!e->bases)
	      e->bases = list_create(LIST_SINGLE);
	    list_add(e->bases, (curr_base_list = list_create(LIST_SINGLE)));
	    list_add(curr_base_list, ltp);
	  }
	}
    }
  else
    {
      mesg_err(&l, "zero-length primary base (misplaced ';'?)");
    }
}

void
cbd_bld_bases_alt(YYLTYPE l, struct entry *e, unsigned char *a)
{
  if (a && strlen((ccp)a))
    {
      if ('\n' == *a)
	{
	  if (!list_len(e->bases))
	    mesg_verr(&l, "empty alernatives list in @bases");
	}
      else
	{
	  /* 20260527: new lexer leaves the closing ')' on the alt but
	     we need to leave ')' on the token if it was followed by
	     ',' */
	  if (!base_comma)
	    {
	      int n = strlen((ccp)a);
	      if (')' == a[n-1])
		a[n-1] = '\0';
	    }
	  else
	    base_comma = 0;
	  if (curr_base_list)
	    list_add(curr_base_list, cbd_bld_loctok(&l,e,a));
	}
    }
  else
    {
      mesg_err(&l, "zero-length alternate base (misplaced ','?)");
    }
}

struct cbd *
cbd_bld_cbd(void)
{
  struct cbd *c = NULL;
  extern const char *file; /*FIXME*/
  if (!csetp)
    cbd_bld_set();
  c = memo_new(csetp->cbdmem);
  list_add(csetp->lcbds, c);
  c->aliasmem = memo_init(sizeof(struct alias), 1024);
  c->allowmem = memo_init(sizeof(struct allow), 1024);
  c->cgpmem = memo_init(sizeof(struct cgp), 1024);
  c->editmem = memo_init(sizeof(struct edit), 1024);
  c->equivmem = memo_init(sizeof(struct equiv), 1024);
  c->entrymem = memo_init(sizeof(struct entry), 1024);
  c->i18nmem = memo_init(sizeof(struct i18n), 1024);
  c->metamem = memo_init(sizeof(struct meta), 1024);
  c->locatormem = memo_init(sizeof(locator), 1024);
  c->loctokmem = memo_init(sizeof(struct loctok), 1024);
  c->metaordermem = memo_init(sizeof(struct metaorder), 1024);
  c->partsmem = memo_init(sizeof(struct parts), 1024);
  c->pleiadesmem = memo_init(sizeof(struct pleiades), 1024);
  c->sensesmem = memo_init(sizeof(struct sense), 1024);
  c->tagmem = memo_init(sizeof(struct tag), 1024);
  c->taglmem = memo_init(sizeof(struct tagl), 1024);
  c->hletters = hash_create(1);
  c->entries = list_create(LIST_SINGLE);
  c->edits = list_create(LIST_SINGLE);
  c->propss = list_create(LIST_SINGLE);
  c->reldefs = list_create(LIST_SINGLE);
  c->haliases = hash_create(16);
  c->hentries = hash_create(1024);
  c->hfcgps = hash_create(1024);
  c->hfutures = hash_create(10); /* for >> renames in entries */
#if 0
  c->hsenses = hash_create(1024);
#endif
  c->l.file = (char *)file;
  c->l.line = 1;
  return c;
}

void
cbd_bld_cbd_setup(struct cbd*c)
{
  c->iname = malloc(strlen((ccp)c->project) + strlen((ccp)c->lang) + 2);
  sprintf((char*)c->iname, "%s:%s", c->project, c->lang);
  hash_add(csetp->hcbds, c->iname, c);
  /* xpdinit */
  /* cuneify_init(c->xpd); */
}

void
cbd_bld_cbd_term(struct cbd*c)
{
  pool_term(csetp->pool);
  hash_add(cbds, c->iname, NULL);
  /*cuneify_term();*/
  free(c);
}

List *
cbd_bld_cmt_append(List *to, List *from)
{
  if (!to)
    to = from;
  else if (to == from)
    return to;
  else
    {
      List_node *lp;
      for (lp = from->first; lp; lp = lp->next)
	list_add(to, lp->data);
      list_free(from, NULL);
    }
  return to;
}

void
cbd_bld_cmt_queue(locator *lp, unsigned char *cmt)
{
  if (curr_entry)
    {
      if (!cmt_queue)
	cmt_queue = list_create(LIST_SINGLE);
      list_add(cmt_queue, cmt);
    }
  else
    mesg_err(lp, "#comments are only allowed inside entries");
}

void
cbd_bld_cof(locator *lp, Entry *ep)
{
}

void
cbd_bld_dcf(YYLTYPE l, struct entry *e, unsigned char *dcf, unsigned char *dcfarg)
{
  struct tag *tp;
  if (!e->dcfs)
    e->dcfs = list_create(LIST_SINGLE);
  if (!e->hdcfs)
    e->hdcfs = hash_create(1024);
  tp = memo_new(e->owner->tagmem);
  tp->l = l;
  cmts(tp->l.user);
  tp->name = (ccp)dcf;
  tp->val = dcfarg;
  if (tp->val[0] == '=' && !tp->val[1])
    {
      struct cbdrws *cp = cbdrws(tp->name, strlen(tp->name));
      if (cp)
	e->lang = (const char *)cp->lang;
    }
  list_add(e->dcfs, dcf);
  hash_add(e->hdcfs, dcf, tp);
}

void
cbd_bld_discl(YYLTYPE l, struct entry *e, const char *lang, unsigned char *text, int e_or_s)
{
  if (e_or_s) /* apply to sense */
    {
      struct sense *sp = list_last(e->senses);
      struct sense *senselp = NULL;
      List_node *tmp;
      for (tmp = sp->sensels->first; tmp; tmp = tmp->next)
	{
	  if (!strcmp(lang, (const char*)((struct sense *)(tmp->data))->lng))
	    {
	      senselp = tmp->data;
	      break;
	    }
	}
      if (senselp)
	senselp->disc = cbd_bld_tag(l, e, "discl", text);
      else
	fprintf(stderr, "lang %s not found in sensels\n", lang);
    }
  else
    {
      struct i18n *i18 = memo_new(e->owner->i18nmem);
      i18->l = l;
      cmts(i18->l.user);
      i18->lang = lang;
      i18->data = text;
      if (!e->discls)
	e->discls = list_create(LIST_SINGLE);
      list_add(e->discls, i18);
    }
}

void
cbd_bld_edit(struct entry *e, char ctxt, char type)
{
  struct edit *ed = memo_new(e->owner->editmem);
  /*struct sense *snode = NULL;*/
  if (ctxt == 's')
    {
      struct sense *sp = list_last(e->senses);
      ed->owner = sp;
      sp->ed = ed;
      ed->lp = &sp->l;
    }
  else
    {
      ed->owner = e;
      e->ed = ed;
      ed->lp = &e->l;
    }
  switch (type)
    {
    case '+':
      ed->type = (ctxt == 'e' ? ADD_E : ADD_S);
      if ('s' == ctxt)
	ed->sp = curr_sense;
      break;
    case '-':
      ed->type = (ctxt == 'e' ? DEL_E : DEL_S);
      if ('s' == ctxt)
	ed->sp = curr_sense;
      break;
    case '>':
      ed->type = (ctxt == 'e' ? REN_E : REN_S);
      ed->target = cgp_get_one();
      if (REN_E == ed->type)
	hash_add(e->owner->hfutures, ed->target->loose, e);
      break;
    case '|':
      ed->type = (ctxt == 'e' ? MRG_E : MRG_S);
      ed->target = cgp_get_one();
      break;
    default:
      break;
    }
}

void
cbd_bld_edit_entry(struct entry *e, char type)
{
  cbd_bld_edit(e, 'e', type);
}

struct sense *
cbd_bld_edit_sense(struct entry *e, char type)
{
  cbd_bld_edit(e, 's', type);
  if ('-' == type || '+' == type) /* curr_sense already set up for these */
    return NULL;
  else
    return ((struct sense *)(list_last(e->senses)))->ed->sp = memo_new(e->owner->sensesmem);
}

void
cbd_bld_edit_why(struct entry *e, char *why)
{
  if (e->ed)
    e->ed->why = (ucp)why;
  /* should error if @why: doesn't follow an edit and valid it's only after -@entry */
}

struct entry *
cbd_bld_entry(YYLTYPE l, struct cbd* c)
{
  struct entry *e = memo_new(c->entrymem);
  e->aliases = list_create(LIST_SINGLE);
  e->hforms = hash_create(128);
  e->forms = list_create(LIST_SINGLE);
  e->senses = list_create(LIST_SINGLE);
  e->owner = c;
  e->lang = (const char *)c->lang;
  list_add(c->entries, e);
  e->meta = memo_new(c->metamem);
  e->l = l;
  cmts(e->l.user);
  if (bang)
    {
      bang = 0;
      e->rank = 4; /* This is only used to propagate a rank onto all @form in @entry */
    }
  if (star)
    {
      star = 0;
      e->usage = 1;
    }
  return e;
}

void
cbd_bld_entry_cgp(struct entry *e)
{
  e->cgp = cgp_get_one();
  e->cgp->owner = e;
  hash_add(e->owner->hentries, e->cgp->tight, e);
  /*fprintf(stderr, "bld_entry: added %s to %p\n", e->cgp->tight, e->owner->hentries);*/
  wchar_t w[2] = { *e->cgp->tight < 128 ? (wchar_t)toupper(*e->cgp->tight) :
		   towupper(utf1char(e->cgp->tight, NULL)), L'\0' };
  const unsigned char *c = wcs2utf(w, 1);
  Hash *le = hash_find(e->owner->hletters, c);
  if (!le)
    hash_add(e->owner->hletters, (c = pool_copy(c, csetp->pool)), (le = hash_create(1)));
  hash_add(le, e->cgp->tight, e);
  cbd_oid_e(curr_entry);
  cbd_field_id(curr_entry);
  if (hentry_lines)
    {
      const char *lnum = hash_find(hentry_lines, e->cgp->loose);
      if (lnum)
	{
	  long l = strtoul(lnum, NULL, 10);
	  if (l != e->l.line)
	    fputc('!', stderr);
	  fprintf(stderr, "%s hentry %ld == mloc %d\n", e->cgp->loose, l, e->l.line);
	}
      else
	fprintf(stderr, "hentry: %s not found in hentry_lines\n", e->cgp->loose);
    }
}

#if 0
static void
cbd_bld_entry_term(struct entry *e)
{
  if (e->b_pri)
    {
      hash_free(e->b_pri, NULL);
      hash_free(e->b_alt, NULL);
      hash_free(e->b_sig, NULL);
      e->b_pri = e->b_alt = e->b_sig = e->b_allow = NULL;
    }
  if (e->b_allow)
    {
      hash_free(e->b_allow, NULL);
      e->b_allow = NULL;
    }
}
#endif

struct equiv *
cbd_bld_equiv(struct entry *e, unsigned char *lang, unsigned char *text)
{
  struct equiv *eq = memo_new(e->owner->equivmem);
  eq->lang = lang;
  eq->text = text;
  return eq;
}

Cform *
cbd_bld_form(YYLTYPE l, struct entry *e)
{
  static Cform *cfp;
  cfp = memo_new(csetp->cformsmem);
  cfp->l = l;
  cfp->e = e;
  cfp->f.file = (ucp)l.file;
  cfp->f.lnum = l.line;
  cmts(cfp->f.user);
  if (bang || e->rank)
    {
      bang = 0;
      cfp->f.rank = 4;
    }
  return cfp;
}

void
cbd_bld_form_setup(struct entry *e, Cform* cfp)
{
  if (!cfp->f.lang)
    cfp->f.lang = (ucp)e->lang;
  cfp->f.core = langcore_of((ccp)cfp->f.lang);
  if (!cfp->f.core)
    {
      const char *atftag = langtag_atf((ccp)cfp->f.lang, cfp->l.file, cfp->l.line);
      if (!atftag)
	atftag = "sux";
      cfp->f.lang = (uccp)atftag;
      cfp->f.core = langcore_of(atftag);
    }
  if (bit_get(cfp->f.core->features, LF_UOF))
    {
      Cform *dup = NULL;
      if (cfp->f.form && (dup = hash_find(e->hforms, cfp->f.form)))
	mesg_verr(dupform_reverse ? &dup->l : &cfp->l,
		  "entry %s has duplicate form %s\n", e->cgp->tight, cfp->f.form);
      else
	hash_add(e->hforms, cfp->f.form, cfp);
    }
  list_add(e->forms, cfp);
  cfp->f.project = e->owner->project;
  cfp->f.id = cbd_field_id(e);
  cfp->f.cf = e->cgp->cf;
  cfp->f.gw = e->cgp->gw;
  cfp->f.pos = e->cgp->pos;
  cfp->f.user = e; /* set form->user to entry that this form belongs to */
  if (!cfp->f.norm && !strncmp((ccp)cfp->f.lang, "sux", 3))
    normify_form(&cfp->f, csetp->pool);
  else if (!cfp->f.stem)
    cfp->f.stem = (uccp)"B";
#if 0
  /* leave _ in place for cbd_psus to deal with */
  char *uscore;
  while ((uscore = strchr((ccp)cfp->f.form, '_')))
    *uscore++ = '\0';
#endif
  unsigned const char *bslash = (uccp)strchr((ccp)cfp->f.form, '\\');
  unsigned char *ftok = (ucp)cfp->f.form;
  if (bslash)
    {
      int len = bslash - cfp->f.form;
      ftok = pool_alloc(len+1, csetp->pool);
      strncpy((char*)ftok, (char*)cfp->f.form, len);
      ftok[len] = '\0';
    }
  gdl_set_lang(&cfp->l, (ccp)cfp->f.lang, NULL);
  if (!(cfp->t = gt_token(&cfp->l, ftok, 0, NULL)))
    if (gdl_last_bad_sig)
      {
	mesg_verr(&cfp->l, "form %s generated bad sig %s\n", ftok, gdl_last_bad_sig);
	mesg_print(stderr);
	mesg_init();
      }

  if (cfp->f.base)
    if (!(cfp->b = gt_token(&cfp->l, (ucp)cfp->f.base, 0, NULL)))
      if (gdl_last_bad_sig)
	{
	  mesg_verr(&cfp->l, "base %s generated bad sig %s\n", cfp->f.base, gdl_last_bad_sig);
	  mesg_print(stderr);
	  mesg_init();
	}

  if (cfp->f.norm && ('(' == *cfp->f.norm || strstr((ccp)cfp->f.norm, "$(")))
    cbd_cof_register(cfp);

  cfp->fcgp = (ccp)pool_alloc(strlen((ccp)cfp->f.form)+strlen((ccp)e->cgp->tight)+2,csetp->pool);
  sprintf((char*)cfp->fcgp, "%s=%s", cfp->f.form, (ccp)e->cgp->tight);
  hash_add(curr_cbd->hfcgps, (uccp)cfp->fcgp, cfp);
}

void
cbd_bld_gwl(YYLTYPE l, struct entry *e, const char *lang, unsigned char *text)
{
  struct i18n *i18 = memo_new(e->owner->i18nmem);
  i18->l = l;
  cmts(i18->l.user);
  i18->lang = lang;
  i18->data = text;
  if (!e->gwls)
    e->gwls = list_create(LIST_SINGLE);
  list_add(e->gwls, i18);
}

locator *
cbd_bld_locator(YYLTYPE l)
{
  locator *lp = memo_new(curr_cbd->locatormem);
  *lp = l;
  return lp;
}

struct loctok *
cbd_bld_loctok(YYLTYPE *lp, struct entry *e, unsigned char *tok)
{
  struct loctok *ltp = memo_new(e->owner->loctokmem);
  ltp->l = *lp;
  cmts(ltp->l.user);
  ltp->tok = tok;
  return ltp;
}

struct meta *
cbd_bld_meta_create(struct entry *e)
{
  return memo_new(e->owner->metamem);
}

void
cbd_bld_meta_add(YYLTYPE l, struct entry *e, struct meta *mp, int tok, const char *name, void *val)
{
  List *lp = NULL;
  struct metaorder *orderp;
  switch (tok)
    {
    case BIB:
      if (!mp->bib)
	mp->bib = list_create(LIST_SINGLE);
      lp = mp->bib;
      break;
    case COLLO:
      if (!mp->collo)
	mp->collo = list_create(LIST_SINGLE);
      lp = mp->collo;
      break;
    case EQUIV:
      if (!mp->equiv)
	mp->equiv = list_create(LIST_SINGLE);
      lp = mp->equiv;
      break;
    case INOTE:
      if (!mp->inote)
	mp->inote = list_create(LIST_SINGLE);
      lp = mp->inote;
      break;
    case ISSLP:
      if (!mp->isslp)
	mp->isslp = list_create(LIST_SINGLE);
      lp = mp->isslp;
      break;
    case NOTE:
      if (!mp->note)
	mp->note = list_create(LIST_SINGLE);
      lp = mp->note;
      break;
    case OID:
      if (!mp->oid)
	mp->oid = list_create(LIST_SINGLE);
      lp = mp->oid;
      break;
    case PROP:
      if (!mp->prop)
	mp->prop = list_create(LIST_SINGLE);
      lp = mp->prop;
      break;
    case PL_COORD:
      if (!mp->pleiades)
	mp->pleiades = list_create(LIST_SINGLE);
      lp = mp->pleiades;
      break;
#if 0
    case REL:
      lp = mp->rel;
      break;
#endif
    default:
      fprintf(stderr, "meta_add: unhandled token %d\n", tok);
      break;
    }
  if (lp)
    {
      list_add(lp, val);
      orderp = memo_new(e->owner->metaordermem);
      orderp->l = l;
      cmts(orderp->l.user);
      orderp->name = name;
      orderp->tok = tok;
      orderp->val = val;
      if (!mp->order)
	mp->order = list_create(LIST_SINGLE);
      list_add(mp->order, orderp);
    }
}

void
cbd_bld_note(YYLTYPE l, struct entry *e, struct meta *curr_meta, unsigned char *text)
{
  struct tagl *tlp = memo_new(e->owner->taglmem);
  tlp->l = l;
  cmts(tlp->l.user);
  tlp->data = text;
  if (!curr_meta->note)
    curr_meta->note = list_create(LIST_SINGLE);
  list_add(curr_meta->note, tlp);
}

void
cbd_bld_notel(YYLTYPE l, struct entry *e, struct meta *curr_meta, const char *lang, unsigned char *text)
{
  struct i18n *i18p = memo_new(e->owner->i18nmem);
  struct tagl *tp = list_last(curr_meta->note);
  i18p->l = l;
  cmts(i18p->l.user);
  i18p->data = text;
  list_add(tp->i18n, i18p);
}

struct parts *
cbd_bld_parts(YYLTYPE l, struct entry *e)
{
  struct parts *pp = memo_new(e->owner->partsmem);
  if (!e->parts)
    {
      e->parts = list_create(LIST_SINGLE);
      list_add(csetp->ewithparts, e);
    }
  list_add(e->parts, pp);
  list_add(csetp->parts, pp); /* global registry of @parts */
  pp->l = l;
  pp->owner = e;
  pp->psu_type = FORM_FLAGS_PSU_PART;
  cmts(pp->l.user);
  return pp;
}

struct pleiades *
cbd_bld_pl_id(YYLTYPE l, struct entry *e, unsigned char *id)
{
  struct pleiades *p = memo_new(e->owner->pleiadesmem);
  p->l_id = l;
  cmts(p->l_id.user);
  p->id = id;
  return p;
}

void
cbd_bld_pl_coord(YYLTYPE l, struct pleiades *p, unsigned char *coord)
{
  p->l_coord = l;
  cmts(p->l_coord.user);
  p->coord = coord;
}

void
cbd_bld_pl_alias(YYLTYPE l, struct pleiades *p, const char *lang, unsigned char *alias)
{
  struct loctok *ltp = memo_new(curr_cbd->loctokmem);
  if (!p->pl_aliases)
    p->pl_aliases = list_create(LIST_SINGLE);
  list_add(p->pl_aliases, ltp);
  ltp->l = l;
  cmts(ltp->l.user);
  ltp->lang = (ccp)lang;
  ltp->tok = alias;
}

void
cbd_bld_props(struct cbd *c, char *text)
{
  if (!c->propss)
    c->propss = list_create(LIST_SINGLE);
  list_add(c->propss, text);
}

void
cbd_bld_reldef(struct cbd *c, char *text)
{
  if (!c->reldefs)
    c->reldefs = list_create(LIST_SINGLE);
  list_add(c->reldefs, text);
}

struct sense *
cbd_bld_sense(YYLTYPE l, struct entry *e)
{
  struct sense *sp = memo_new(e->owner->sensesmem);
  sp->owner = curr_entry;
  sp->hsigs = hash_create(5);
  sp->l = l;
  cmts(sp->l.user);
  list_add(e->senses, sp);
  if (bang)
    {
      bang = 0;
      /* Perl implementation set sp->rank == 1 when nsenses==1 but I
	 don't see how that can be useful */
      sp->rank = 2;
    }
  else if (list_len(e->senses) == 1)
    sp->rank = 1;
  return sp;
}

struct sense *
cbd_bld_sensel(YYLTYPE l, struct entry *e)
{
  struct sense *sp = memo_new(e->owner->sensesmem);
  struct sense *currsns = list_last(e->senses);
  sp->l = l;
  cmts(sp->l.user);
  list_add(currsns->sensels, sp);
  return sp;
}

static void
cbd_bld_set(void)
{
  csetp = &cbdset;
  csetp->lcbds = list_create(LIST_SINGLE);
  csetp->cof_heads = hash_create(64);
  csetp->cof_tails = malloc(sizeof(Hash*));
  csetp->cof_tails[0] = hash_create(128);
  csetp->ntails = 1;
  csetp->hgdl = hash_create(1024);
  csetp->lngs = hash_create(8);
  csetp->parts = list_create(LIST_SINGLE);
  csetp->ewithparts = list_create(LIST_SINGLE);
  csetp->hpsus = hash_create(1024);
  MWE_type mt;
  for (mt = M_SIMPLE; mt < M_TOP; ++mt)
    csetp->hhm[mt] = hash_create(8);
  csetp->cbdmem = memo_init(sizeof(Cbd), 8);
  csetp->cofmem = memo_init(sizeof(Cof), 16);
  csetp->formsmem = memo_init(sizeof(Form), 512);
  csetp->formspmem = memo_init(sizeof(Form*), 512);
  csetp->cformsmem = memo_init(sizeof(Cform), 512);
  csetp->fieldsmem = memo_init(sizeof(Field), 512);
  csetp->lsigmem = memo_init(sizeof(struct lemsig), 1024);
  csetp->nmfmsmem = memo_init(sizeof(NmFm), 512);
  csetp->pool = pool_init();
  cgp_set_pool(csetp->pool);
  cbd_oid_init();
}

void
cbd_bld_stem(YYLTYPE l, struct entry *e, unsigned char *stem)
{
  if (!e->stems)
    e->stems = hash_create(5);
  
  hash_add(e->stems, stem, cbd_bld_loctok(&l,e,stem));
}

struct tag *
cbd_bld_tag(YYLTYPE l, struct entry *e, const char *name, unsigned char *val)
{
  struct tag *tp;
  tp = memo_new(e->owner->tagmem);
  tp->l = l;
  cmts(tp->l.user);
  tp->name = name;
  tp->val = val;
  return tp;
}

static void
cbd_add_dotforms(Entry *ep)
{
  List *lp = cbd_df_get(ep->cgp->loose);
  if (lp)
    {
      Cform *cfp;
      for (cfp = list_first(lp); cfp; cfp = list_next(lp))
	{
	  cfp->e = ep;
	  /*cfp->l = ep->l;*/ /*NO: set this to the dotforms file/line on parse*/
	  cbd_bld_form_setup(ep, cfp);
	}
    }
}

void
cbd_end_entry(YYLTYPE l)
{
  /* load @forms from .forms file */
  if (cbd_dotforms)
    cbd_add_dotforms(curr_entry);

  /* create basic @form for any base that does not occur as a @form
     with absolute morph (i.e., #~) */
  if (curr_entry->bases)
    cbd_no_form_bases(curr_entry);
  
  curr_entry->end_entry = cbd_bld_locator(l);
  if (!strncmp(curr_entry->lang, "sux", 3))
    {
      if (hprefs)
	curr_entry->pref = hash_find(hprefs, curr_entry->cgp->tight);
      if (!curr_entry->pref)
	{
	  if (curr_entry->bases)
	    {
	      List *o = list_first(curr_entry->bases);
	      struct loctok *l = list_first(o);
	      curr_entry->pref = l->tok;
	    }
	  else
	    curr_entry->pref = curr_entry->cgp->cf; /* entry is bad if this happens */
	}
    }
  else
    curr_entry->pref = curr_entry->cgp->cf;
  hash_free(curr_entry->hforms, NULL);
  curr_entry = NULL;
  curr_sense = NULL;
}

void
cbd_end_sense(void)
{
  char buf[strlen((ccp)curr_sense->owner->cgp->tight)
	   +strlen((ccp)curr_sense->mng)+strlen((ccp)curr_sense->pos)+strlen("//'0")];
  strcpy(buf, (ccp)curr_sense->owner->cgp->tight);
  char *brack = strchr(buf, ']');
  sprintf(brack, "//%s]%s'%s", curr_sense->mng, curr_sense->owner->cgp->pos, curr_sense->pos);
  curr_sense->cgspe = pool_copy((uccp)buf, csetp->pool);
#if 0
  /* This creates a global hash of senses; why do it? */
  hash_add(curr_sense->owner->owner->hsenses, curr_sense->cgspe, curr_entry);
#endif
  cbd_oid_s(curr_sense);
  #if 0  
  fprintf(stderr, "cbd_end_sense: added %s to hash\n", buf);
#endif
}

static int entrycmp(const void *a, const void *b)
{
  Entry *ea = *(Entry**)a;
  Entry *eb = *(Entry**)a;
  return cmpu8normp(&ea->cgp->tight, &eb->cgp->tight);
}

void
cbd_wrapup(void)
{
  const unsigned char **kk = (uccp*)hash_keys2(curr_cbd->hletters, &curr_cbd->nletters);
  qsort(kk, curr_cbd->nletters, sizeof(const unsigned char *), cmpu8normp);
  curr_cbd->letters = calloc(curr_cbd->nletters, sizeof(Letter));
  int i;
  for (i = 0; i < curr_cbd->nletters; ++i)
    {
      curr_cbd->letters[i].l = pool_copy(kk[i], csetp->pool);
      int n_e;
      curr_cbd->letters[i].entries = (Entry**)hash_vals2(hash_find(curr_cbd->hletters, kk[i]), &n_e);
      qsort(curr_cbd->letters[i].entries, n_e, sizeof(Entry*), entrycmp);
    }
}
