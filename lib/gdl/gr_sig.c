#include <oraccsys.h>
#include <unidef.h>
#include "gdllib.h"
#include "gdlparse.h"
#include "gdlr.h"

/* Render the GDL tree as a signature.  In addition to custom
 * iteration we use custom gr_funcs[1], i.e., gdlr_text, formatters
 * which emit oids (or deep signatures if deep sigs are requested)
 */

static int gr_sig_in_c = 0;

static int gr_sig_oid_deep(Node *np, FILE *fp);
static int gr_sig_oid_norm(Node *np, FILE *fp);

unsigned char *
gdl_sig_str(Mloc *mp, unsigned char *atf, int frag_ok, int deep)
{
  unsigned char *sig = NULL;
  gdlparse_reset();
  gdlparse_string(mp, (char*)atf);
  if (tcurr)
    sig = gdl_render_sig(tcurr->root, deep);
  return sig;
}

unsigned char *
gdl_render_sig(Node *np, int deep)
{
  gr_funcs = gdlr_sig_config;
  if (deep)
    gr_funcs[1] = gr_sig_oid_deep;
  else
    gr_funcs[1] = gr_sig_oid_norm;
  char *wf_buf = NULL;
  size_t wf_len = 0;
  FILE *wf_fp = open_memstream(&wf_buf, &wf_len);
  if (!strcmp(np->name, "g:gdl"))
    {
      Node *k;
      for (k = np->kids; k; k = k->next)
	{
	  gdlr_node(k, wf_fp);
	  if (k->next)
	    fputc('_', wf_fp);
	}
    }
  else
    gdlr_node(np, wf_fp);
  fclose(wf_fp);
  return (ucp)wf_buf;
}

void
gr_sig_delim(Node *np, FILE *fp)
{
  if (!gr_sig_in_c)
    {
      const char *sep = NULL;
      if (np->next && 'w' == np->name[2]) /* cheat for g:w */
	sep = "_";
      else
	{
	  if (np->rent && !strcmp(np->rent->name, "g:gg"))
	    {
	      Prop *d = prop_find_kv(np->props, "g:delim", NULL);
#if 1
	      /* elide differences between a:da a+da a-da so the sigs reflect same underlying signs */
	      if (d)
		sep = ".";
#else
	      if (d && ':' == *d->u.k->v)
		sep = ":";
	      else if (d)
		sep = ".";
#endif
	    }
	  else
	    {
	      Prop *d = prop_find_kv(np->props, "g:delim", NULL);
	      if (d)
	      sepswitch:
		{
		  sep = d->u.k->v;
		  switch (*sep)
		    {
		    case '/':
		    case '.':
		    case '-':
		    case ':':
		    case '+':
		      sep = ".";
		      break;
		    case '3':
		    case '4':
		      /* can't happen? */;
		      break;
		    default:
		      if ((unsigned char)(*sep) > 127)
			sep = "*";
		    }
		}
	      else
		{
		  if (strcmp(np->rent->name, "g:w"))
		    {
		      d = prop_find_kv(np->rent->props, "g:delim", NULL);
		      if (d)
			goto sepswitch;
		    }
		}
	    }
	}
      if (sep)
	fputs(sep, fp);
    }
}

static int
gr_sig_oid_norm(Node *np, FILE *fp)
{
  if (np->user && ((Node*)np->user)->utype == N_U_GVL)
    {
      if (((gvl_g*)np->user)->oid)
	fputs(((gvl_g*)np->user)->oid, fp);
      else
	fputs("q9o", fp); /* q9o is a good grapheme with a bad OID */
    }
  else
    fputs("q9g", fp); /* q9g is a bad grapheme in a sig */
  gr_sig_delim(np, fp);
  return 0;
}

static int
gr_sig_oid_deep(Node *np, FILE *fp)
{
  if (np->user && ((Node*)np->user)->utype == N_U_GVL)
    {
      const char *o = ((gvl_g*)np->user)->oid;
      if (o)
	{
	  const char *d = (ccp)gvl_lookup(sll_tmp_key((uccp)o, "d"));
	  if (d)
	    fputs(d, fp);
	  else
	    fputs(o, fp);
	}
      else
	fputs("q9o", fp); /* q9o is a good grapheme with a bad OID */
    }
  else
    fputs("q9g", fp); /* q9g is a bad grapheme in a sig */
  gr_sig_delim(np, fp);
  return 0;
}

/* Functions and accessor array for gr_sig */
#define grf(x) gr_sig_##x

int
grf(a)(Node *np, FILE *fp)
{
  return 0;
}

/* GDL Render Word Form functions */

int
grf(b)(Node *np, FILE *fp)
{
  return 0;
}

int
grf(c)(Node *np, FILE *fp)
{
  gdlr_text(np, fp);
  return 0;
}

int
grf(d)(Node *np, FILE *fp)
{
  /* Normalized words have no grapheme signature */
  if (*np->rent->name == 'n')
    return 0;

  gdlstate_t s = 0L;
  if (np->kids)
    s = prop_get_state(np->kids);
  else
    {
      mesg_verr(np->mloc, "gr_node: found a g:d with no ->kids");
      return 0;
    }
  /* excised signs do not contribute to the grapheme signature */
  if (gs_is(s,gs_excised))
    return 0;

  /* Post-dets have no delim before them so provide one here */
  Prop *p = prop_find_kv(np->props, "g:pos", NULL);
  if (p && !strcmp(p->u.k->v, "post"))
    fputs(".", fp);

  /* This is where the g:d's signs are processed */
  Node *k;
  for (k = np->kids; k; k = k->next)
    gdlr_node(k, fp);

  /* Pre-dets have no delim after them so provide one here */
  if (p && !strcmp(p->u.k->v, "pre"))
    fputs(".", fp);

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
	gdlr_node(np->kids, fp);
      else if (!strcmp(p->u.k->v, "alternation"))
	{
	  gdlr_node(np->kids, fp);
	  /* by convention alternation only contributes the first alternate to sigs */
	}
      else if (!strcmp(p->u.k->v, "diszless"))
	{
	  /* diszless numbers have been sexified and the signature is that of the sexified value */
	  gdlr_node(np->kids, fp);
	  /* the delim is on the gg node */
	  if (np->next)
	    fputs(".", fp);
	}
      else if (!strcmp(p->u.k->v, "reordering") || !strcmp(p->u.k->v, "c"))
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	}
      else if (np->text)
	fputs("q9t", fp); /* new: q9 sigs are bad; q9t is resort to text literal in group */
      else
	{
	  Node *k;
	  for (k = np->kids; k; k = k->next)
	    gdlr_node(k, fp);
	}
    }
  else if (np->text)
    fputs("q9t", fp);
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
  Node *k;
  for (k = np->kids; k; k = k->next)
    gdlr_node(k, fp);
  return 0;
}

/* grf(l) is g:l==list handled by grf(s) */

int
grf(m)(Node *np, FILE *fp)
{
  return 0;
}
/* cdli.atf can produce np->name = "g:N" with no kids; needs looking into */
int
grf(n)(Node *np, FILE *fp)
{
  gdlr_text(np, fp);
  return 0;
}

int
grf(o)(Node *np, FILE *fp)
{
  /* compounds don't decompose 3× and 4× constructs even in deep mode */
  if ('3' != *np->text && '4' != *np->text)
    fputs(np->text, fp);
  return 0;
}

int
grf(p)(Node *np, FILE *fp)
{
  gdlr_text(np, fp);
  return 0;
}

/* qualified signs only contribute the signs in parens to the sig */
int
grf(q)(Node *np, FILE *fp)
{
  gdlr_node(np->kids->next, fp);
  return 0;
}

int
grf(r)(Node *np, FILE *fp)
{
  return 0;
}

int
grf(s)(Node *np, FILE *fp)
{
  gdlr_text(np, fp);
  return 0;
}

int
grf(t)(Node *np, FILE *fp)
{
  return 0;
}

int
grf(v)(Node *np, FILE *fp)
{
  gdlr_text(np, fp);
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
      gr_sig_delim(np, fp);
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

int
gr_node_sig(Node *np, FILE *fp)
{
  gdlstate_t s = prop_get_state(np);
  if (!gs_is(s,gs_excised))
    {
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
	  
	}
      else if ('n' == np->name[0])
	{
	  (void)gr_funcs[(int)np->name[2]](np, fp);
	}
    }
  return 0;
}

GDLR_config gdlr_sig_config =
  {
    [0] = gr_node_sig,
    [1] = gr_sig_oid_norm,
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
