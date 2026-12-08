#include <oraccsys.h>
#include <unidef.h>
#include "gdllib.h"
#include "gdlr.h"

extern int gdl_word_excisions;

/* Functions and accessor array for gr_wf_funcs */
#define grf(x) gr_wf_##x

int
grf(a)(Node *np, FILE *fp)
{
  fprintf(fp, "~%s", np->text);
  return 0;
}

/* GDL Render Word Form functions */

int
grf(b)(Node *np, FILE *fp)
{
  if (np->kids)
    {
      Node *k;
      for (k = np->kids->next; k; k = k->next)
	gdlr_node(k, fp);
    }
  else
    gdlr_text(np, fp);
  return 0;
}

int
grf(c)(Node *np, FILE *fp)
{
  fputc('|', fp);
  if (np->kids && !strcmp(np->kids->name, "g:b"))
    {
      gdlr_node(np->kids, fp);
      fputc('|', fp);
      Node *k;
      for (k = np->kids->next; k; k = k->next)
	gdlr_node(k, fp);
    }
  else
    {
      Node *k;
      for (k = np->kids; k; k = k->next)
	gdlr_node(k, fp);
      fputc('|', fp);
    }  
  return 0;
}

int
grf(d)(Node *np, FILE *fp)
{
  /* Determinatives within normalized words are not included in the
     n:w/@form */
  if (*np->rent->name == 'n')
    return 0;

  gdlstate_t s = 0L;
  if (np->kids)
    s = prop_get_state(np->kids);
  else
    mesg_verr(np->mloc, "gr_node: found a g:d with no ->kids");
  if (!gs_is(s,gs_excised))
    fputc('{', fp);
  Prop *p = prop_find_kv(np->props, "g:char", NULL);
  if (p)
    fputs(p->u.k->v, fp);
  Node *k;
  for (k = np->kids; k; k = k->next)
    gdlr_node(k, fp);
  if (!gs_is(s,gs_excised))
    fputc('}', fp);
  return 0;
}

int
grf(f)(Node *np, FILE *fp)
{
  /* graphetics not used in word forms */
  return 0;
}

int
grf(g)(Node *np, FILE *fp)
{
  Prop *p = prop_find_kv(np->props, "g:type", NULL);
  if (p)
    {
      if (!strcmp(p->u.k->v, "correction"))
	fputs(np->kids->text, fp);
      else if (!strcmp(p->u.k->v, "alternation"))
	{
	  fputs(np->kids->text, fp);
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

/* G is used for g:gloss */
int
grf(G)(Node *np, FILE *fp)
{
#if 0
  Node *k;
  for (k = np->kids; k; k = k->next)
    gdlr_node(k, fp);
#endif
  return 0;
}

/* grf(l) is g:l==list handled by grf(s) */

int
grf(m)(Node *np, FILE *fp)
{
  fprintf(fp, "@%s", np->text);
  return 0;
}
/* cdli.atf can produce np->name = "g:N" with no kids; needs looking into */
int
grf(n)(Node *np, FILE *fp)
{
  if (np->kids)
    {
      gdlr_node(np->kids, fp);
      if (np->kids->next)
	{
	  fputc('(', fp);
	  gdlr_node(np->kids->next, fp);
	  fputc(')', fp);
	  if (np->kids->next->next) /* modifiers after closing paren */
	    {
	      Node *n;
	      for (n = np->kids->next->next; n; n = n->next)
		gdlr_node(n, fp);
	    }
	}
    }
  else if (np->text)
    fputs(np->text, fp);
  else
    {
      Prop *p =  prop_find_kv(np->props, "form", NULL);
      if (p)
	fputs(p->u.k->v, fp);
      else
	mesg_verr(np->mloc, "NULL kids/text/@form in g:n");
    }
  return 0;
}

int
grf(o)(Node *np, FILE *fp)
{
  fputs(np->text, fp);
  if ('3' == *np->text || '4' == *np->text)
    fputs(U_X_u8str, fp);
  return 0;
}

int
grf(o_a)(Node *np, FILE *fp)
{
  if ((unsigned int)*np->text > 127)
    fputc('x', fp);
  else
    fputs(np->text, fp);
  if ('3' == *np->text || '4' == *np->text)
    fputc('x', fp);
  return 0;
}

int
grf(p)(Node *np, FILE *fp)
{
  Prop *p = prop_find_kv(np->props, "g:type", NULL);
  if (p)
    {
      if (!strcmp(p->u.k->v, "c"))
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	}
    }
  else
    {
      /* need to put a @type on g:gp if it's not supposed to be output on word form */
      fputc('(', fp);
      Node *k;
      for (k = np->kids; k; k = k->next)
	gdlr_node(k, fp);
      fputc(')', fp);
    }
  return 0;
}

int
grf(q)(Node *np, FILE *fp)
{
  gdlr_node(np->kids, fp);
  fputc('(', fp);
  gdlr_node(np->kids->next, fp);
  fputc(')', fp);
  return 0;
}

int
grf(r)(Node *np, FILE *fp)
{
  fputs(np->text, fp);
  return 0;
}

int
grf(s)(Node *np, FILE *fp)
{
  if (np->kids && !strcmp(np->kids->name, "g:b"))
    {
      Node *k;
      for (k = np->kids; k; k = k->next)
	gdlr_node(k, fp);
    }
  else
    {
      gdlr_text(np, fp);
    }
  return 0;
}

int
grf(t)(Node *np, FILE *fp)
{
  fputs(np->text, fp);
  return 0;
}

int
grf(v)(Node *np, FILE *fp)
{
  if (np->kids && !strcmp(np->kids->name, "g:b"))
    {
      Node *k;
      for (k = np->kids; k; k = k->next)
	gdlr_node(k, fp);
    }
  else
    {
      gdlr_text(np, fp);
    }
  return 0;
}

int
grf(w)(Node *np, FILE *fp)
{
  Node *k;
  for (k = np->kids; k; k = k->next)
    gdlr_node(k, fp);  
  return 0;
}

int
grf(x)(Node *np, FILE *fp)
{
  /*int no_post_x_delim = 0;*/
  Prop *p = prop_find_kv(np->props, "g:type", NULL);
  if (!strcmp(np->text, "..."))
    {
      fputc('x', fp);
    }
  else
    {
      if (!p
	  || (p->u.k->v
	      && strcmp(p->u.k->v, "comment")
	      && strcmp(p->u.k->v, "dollar")
	      && strcmp(p->u.k->v, "linebreak")))
	mesg_verr(np->mloc, "gr_node: unhandled g:x text `%s'\n", np->text);
      else if (p && (!strcmp(p->u.k->v, "comment") || !strcmp(p->u.k->v, "dollar")))
	/*no_post_x_delim = 1*/;
    }
  return 0;
}

static Prop *
gdl_wf_deep_delim(Node *c)
{
  while (c && strcmp(c->name, "g:w"))
    c = c->last;
  if (c && c->last)
    return prop_find_kv(c->last->props, "g:delim", NULL);
  else
    return NULL;
}

int
gr_node_wf(Node *np, FILE *fp)
{
  gdlstate_t s = prop_get_state(np);
  if (!gs_is(s,gs_excised))
    {
      gdlstate_t n = np->next ? prop_get_state(np->next) : 0L;
      if ('g' == np->name[0])
	{
	  if (!np->name[3])
	    (void)gr_funcs[(int)np->name[2]](np, fp);
	  else
	    {
	      if (!strcmp(np->name, "g:gloss"))
		(void)gr_funcs['G'](np, fp);
	      else if (strlen(np->name) == 4 && ('g' == np->name[3] || 'p' == np->name[3]))
		(void)gr_funcs[(int)np->name[3]](np, fp); /* g:gg | g:gp */
	      else if (!strcmp(np->name, "g:nonw") || !strcmp(np->name, "g:sur"))
		; /* no-op in word-form */
	      else
		mesg_verr(np->mloc, "gr_node_wf: unhandled g: node %s", np->name);
	    }
	  if ((np->next && 'w' != np->name[2]) /* cheat for g:w */
	      || (!np->next && np->rent && !strcmp(np->rent->name, "g:gg")))
	    {
	      Prop *d = prop_find_kv(np->props, "g:delim", NULL);
	      if ((!gs_is(n, gs_excised) || np->next->next)
		  && (d || (d = gdl_wf_deep_delim(np->next))))
		fputs(('/' == *d->u.k->v || ':' == *d->u.k->v) ? "-" : d->u.k->v, fp);
	    }
	}
      else if ('n' == np->name[0])
	{
	  (void)gr_funcs[(int)np->name[2]](np, fp);
	}
    }
  else
    {
      ++gdl_word_excisions;
    }
  return 0;
}

/*gdlr_node_fnc grf(fncs)[128] =*/
GDLR_config gdlr_wfa_config =
  {
    [0] = gr_node_wf,
    [1] = gdlr_ascii_text,
    ['a'] = grf(a),
    ['A'] = grf(a),
    ['b'] = grf(b),
    ['B'] = grf(b),
    ['c'] = grf(c),
    ['d'] = grf(d),
    ['f'] = grf(f),
    ['g'] = grf(g),
    ['G'] = grf(G), /* g:gloss */
    ['l'] = grf(s), /* g:l is internal gdl for list-names, serialized as g:s */
    ['m'] = grf(m),
    ['M'] = grf(m),
    ['n'] = grf(n),
    ['N'] = grf(n),
    ['o'] = gr_wf_o_a,
    ['p'] = grf(p),
    ['q'] = grf(q),
    ['r'] = grf(r),
    ['R'] = grf(r),
    ['s'] = grf(s),
    ['t'] = grf(t),
    ['v'] = grf(v),
    ['w'] = grf(w),
    ['x'] = grf(x)
  };

GDLR_config gdlr_wfc_config =
  {
    [0] = gr_node_wf,
    [1] = gdlr_c10e_text,
    ['a'] = grf(a),
    ['A'] = grf(a),
    ['b'] = grf(b),
    ['B'] = grf(b),
    ['c'] = grf(c),
    ['d'] = grf(d),
    ['f'] = grf(f),
    ['g'] = grf(g),
    ['G'] = grf(G), /* g:gloss */
    ['l'] = grf(s), /* g:l is internal gdl for list-names, serialized as g:s */
    ['m'] = grf(m),
    ['M'] = grf(m),
    ['n'] = grf(n),
    ['N'] = grf(n),
    ['o'] = grf(o),
    ['p'] = grf(p),
    ['q'] = grf(q),
    ['r'] = grf(r),
    ['R'] = grf(r),
    ['s'] = grf(s),
    ['t'] = grf(t),
    ['v'] = grf(v),
    ['w'] = grf(w),
    ['x'] = grf(x)
  };

GDLR_config gdlr_wfo_config =
  {
    [0] = gr_node_wf,
    [1] = gdlr_orig_text,
    ['a'] = grf(a),
    ['A'] = grf(a),
    ['b'] = grf(b),
    ['B'] = grf(b),
    ['c'] = grf(c),
    ['d'] = grf(d),
    ['f'] = grf(f),
    ['g'] = grf(g),
    ['G'] = grf(G), /* g:gloss */
    ['l'] = grf(s), /* g:l is internal gdl for list-names, serialized as g:s */
    ['m'] = grf(m),
    ['M'] = grf(m),
    ['n'] = grf(n),
    ['N'] = grf(n),
    ['o'] = grf(o),
    ['p'] = grf(p),
    ['q'] = grf(q),
    ['r'] = grf(r),
    ['R'] = grf(r),
    ['s'] = grf(s),
    ['t'] = grf(t),
    ['v'] = grf(v),
    ['w'] = grf(w),
    ['x'] = grf(x)
  };
