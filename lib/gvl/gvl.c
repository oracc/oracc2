/* Grapheme Validation Library */

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <wchar.h>
#include <wctype.h>

#include <oraccsys.h>
#include <memo.h>
#include <pool.h>
#include <hash.h>
#include <tree.h>
#include <lang.h>

#include <gdllib.h>

#include "gvl.h"

extern struct lang_context *gdl_lang_context;

int gvl_no_mesg_add = 0;
int gvl_sans_report = 0;
int gvl_trace = 0;
int gvl_strict = 0;

gvl_lookup_ptr gvl_lookup = gvl_lookup_sl;

unsigned char *gvl_v_from_h(const unsigned char *b, const unsigned char *qsub);
unsigned char *gvl_val_base(const unsigned char *v);

#define ccp const char *
#define ucp unsigned char *
#define uccp unsigned const char *

ucp c10e_compound(uccp g){ return (ucp)g; }

#define gvl_t_BAD ""
#define gvl_t_v "v"
#define gvl_t_s "s"
#define gvl_t_n "n"
#define gvl_t_p "p"
#define gvl_t_c "c"
#define gvl_t_q "q"

static int
gnr(const char *g)
{
  return ((*g == 'n' || *g == 'N') && (g[1]=='(' || g[1]=='+')) ? '1' : 0;
}

static const char *
gvl_type(unsigned const char *g)
{
  if ((*g > 127 || isalpha(*g) || *g == '\'') && !gnr((const char *)g))
    {
      if (strchr((ccp)g,'('))
	{
	  while (*g)
	    if ('!' == *g)
	      return gvl_t_v;
	    else if ('(' == *g)
	      return gvl_t_q;
	    else
	      ++g;
	  abort(); /* can't happen */
	}
      else
	{
	  if (u_isupper(g))
	    {
	      g += mbtowc(NULL,(const char *)g,6);
	      while (*g)
		if (u_islower(g))
		  return gvl_t_v;
		else if (isdigit(*g) || '@' == *g || '~' == *g)
		  break;
		else
		  g += mbtowc(NULL,(const char *)g,6);
	      return gvl_t_s;
	    }
	  else
	    return gvl_t_v;
	}
    }
  else if (isdigit(*g) || *g == 'n' || *g == 'N')
    return gvl_t_n;
  else if (*g == '|')
    {
      register unsigned const char *e = g;
      while (*++e != '|')
	;
      if (*e == '(')
	return gvl_t_q;
      else
	return gvl_t_c;
    }
  else if (*g == '*' || *g == ':' || *g == '/')
    return gvl_t_p;
  else
    return gvl_t_BAD;
}

unsigned const char *
gvl_ucode(gvl_g*gg)
{
  if (gg)
    {
      if (!gg->uhex)
	gg->uhex = gvl_lookup(sll_tmp_key((uccp)gg->oid,"ucode"));
      return gg->uhex;
    }
  else
    return NULL;
}

unsigned const char *
gvl_get_id(unsigned const char *g)
{
  gvl_g*gg = gvl_validate(g);
  if (gg)
    return (uccp)gg->oid;
  else
    return NULL;
}

unsigned const char *
gvl_get_sname(unsigned const char *g)
{
  gvl_g*gg = gvl_validate(g);
  if (gg)
    return gg->sign;
  else
    return NULL;
}

int
gvl_is_sname(unsigned const char *g)
{
  gvl_g*gg = gvl_validate(g);
  if (gg)
    return gg->type && *gg->type == 's';
  else
    return 0;
}

/* Backward compatibility so ox can work with c2/gdl  */
int
gvl_psl_lookup(unsigned const char *g)
{
  return gvl_lookup(g) != NULL;
}

int
gvl_looks_like_sname(unsigned const char *g)
{
  return sll_has_sign_indicator(g);
}

/* using gvl_validate here changes the semantics of

     #define psl_is_value gvl_is_value

   because gvl_validate succeeds on
   graphemes spelled with heth and psl_is_value fails
 */
int
gvl_is_value(unsigned const char *g)
{
#if 1
  return gvl_lookup(g) != NULL;
#else
  return gvl_validate(g) != NULL;
#endif
}

unsigned const char *
gvl_lookup_sl(unsigned const char *key)
{
  if (gvl_trace)
    {
      if (key)
	{
	  uccp res = hash_find(curr_sl->sl, (const unsigned char *)key);
	  if (res)
	    fprintf(stderr, "gvl: gvl_lookup found %s for key %s\n", res, key);
	  return res;
	}
      else
	return NULL;
    }
  else
    return key ? hash_find(curr_sl->sl, (const unsigned char *)key) : NULL;
  return NULL;
}

gvl_g *
gvl_make_gp(unsigned const char *g, unsigned const char *mess)
{
  gvl_g *gp = memo_new(curr_sl->m);
  gp->utype = N_U_GVL;
  gp->orig = (uccp)pool_copy(g, curr_sl->p);
  gp->mess = mess;
  return gp;
}

gvl_g *
gvl_validate(unsigned const char *g)
{
  gvl_g *gp = NULL;
  const char *oid = NULL;

  if ((gp = hash_find(curr_sl->h,g)))
    return gp;
  else if ((oid = hash_find(curr_sl->sl,g)))
    {
      gp = memo_new(curr_sl->m);
      gp->utype = N_U_GVL;
      gp->orig = (uccp)pool_copy(g, curr_sl->p);
      gp->sign = hash_find(curr_sl->sl, (uccp)oid);
      gp->oid = (ccp)pool_copy((uccp)oid, curr_sl->p);
      gp->type = gvl_type(g);
      hash_add(curr_sl->h,gp->orig,gp); /* gp->orig is in curr_sl->p */
      return gp;
    }
  else
    return NULL;
}

static void
gvl_c_dangling_gp(Node *first)
{
  Node *last;

  for (last = first->next; last; last = last->next)
    {
      if (!last->next || strcmp(last->next->name, "g:m") || strcmp(last->next->name, "g:a"))
	break;
    }
  
  Node *gp = node_group(first, first, last);
  gp->name = "g:gp";

  gdl_prop_kv(gp, GP_INFO, PG_GVL_INFO, "dangling", "1");
  gdl_prop_kv(gp, GP_ATTRIBUTE, PG_GDL_INFO, "implicit", "1");
  gdl_prop_kv(gp, GP_ATTRIBUTE, PG_GDL_INFO, "g:type", "c");

  unsigned char *gp_orig = gvl_c_orig(gp);
#if 0
  unsigned char *gp_c10e = gvl_c_c10e(gp);
  fprintf(stderr, "implicit group orig=%s; c10e=%s\n", gp_orig, gp_c10e);
#endif

  gp->text = (ccp)pool_copy(gp_orig, curr_sl->p);
}

/* In constructs like 3×AN the '3×' is treated as a delimiter so
   dlm->prev can be a preceding delimiter.

   When dlm->prev->prev is NULL the group is the first child of the
   parent so gp->rent->kids needs to be reset.
*/
static void
gvl_c_implicit_gp(Node *dlm, Node *last)
{
  Node *first = NULL;

  /* Constructs like |BA.3×AN| need special handling on the left side */
  if (*dlm->text == '3' || *dlm->text == '4')
    first = dlm;
  else
    first = dlm->prev;

  if (last && !strcmp(last->name, "g:o"))
    last = last->next;

  Node *gp = node_group(dlm, first, last);
  gp->name = "g:gp";

  gdl_prop_kv(gp, GP_ATTRIBUTE, PG_GDL_INFO, "implicit", "1");
  gdl_prop_kv(gp, GP_ATTRIBUTE, PG_GDL_INFO, "g:type", "c");

  unsigned char *gp_orig = gvl_c_orig(gp);
#if 0
  unsigned char *gp_c10e = gvl_c_c10e(gp);
  fprintf(stderr, "implicit group orig=%s; c10e=%s\n", gp_orig, gp_c10e);
#endif
  gp->text = (ccp)pool_copy(gp_orig, curr_sl->p);
}

/* Create compound forms for groups like |(PAN&PAN)| */
static void
gvl_c_explicit_gp(Node *gp)
{
  unsigned char *gp_orig = gvl_c_orig(gp);
#if 0
  unsigned char *gp_c10e = gvl_c_c10e(gp);
#endif
  gp->text = (ccp)pool_copy(gp_orig, curr_sl->p);
}

#if 0
static Node *
gvl_next_nonz(Node *np)
{
  while (np->next)
    {
      np = np->next;
      if (np->next && !strcmp(np->next->name, "g:z"))
	np = np->next;
    }
  return np;
}
#endif

void
gvl_compound(Node *ynp)
{
  if (!ynp || !ynp->kids)
    return;

  if (gvl_trace)
    fprintf(stderr, "gvl_compound: called\n");

  /* In |A.A|~a ynp is currently at the g:b wrapper which is first
     child of g:c node */
  if (!strcmp(ynp->name, "g:b"))
    ynp = ynp->rent;

  /* This can only be done if lst is non-NULL: when we do gdlparse
     followed by gdlparse_deep, the latter does not process meta
     tokens so it never sets lst */
  if (lst)
    {
      /* gvl_compound is called after the closing '|' so reset lst to
       * the g:c node's state property without modifying it
       */
#if 0
      gdlstate_t nst = *lst;
      *lst = (gdlstate_t)0;
#endif
      lst = prop_state(ynp, 0L);
    }

  if (!strcmp(ynp->name, "g:c"))
    {
      gvl_g *cp = NULL;
      unsigned char *c_orig = gvl_c_orig(ynp);
      if (!c_delim_sentinel)
	mesg_verr(ynp->mloc, "unnecessary pipes on '%s'", c_orig);
      
      if (!(cp = hash_find(curr_sl->h, c_orig)))
	{
	  cp = memo_new(curr_sl->m);
	  cp->utype = N_U_GVL;
	  cp->type = "c";
	  cp->orig = pool_copy(c_orig, curr_sl->p);
	  cp->c10e = pool_copy(gvl_c_c10e(ynp), curr_sl->p);

	  if (ynp->prev)
	    gdl_corrq = gvl_corrq(ynp->prev);

	  gvl_c(cp);

	  if (cp->sign)
	    g_attr(ynp, cp);
#if 0
	  /* temp? removal */
	  hash_add(curr_sl->h, cp->orig, cp);
#endif

#if 0
	  /*UPDATE: it's always an error to hash c10e in this way
	    because after finding |MUL.BAR| input |3×AN.BAR| gets
	    treated as |MUL.BAR| */
	  /* In gdl_orig_mode it's an error to make the c10e version
	     map to the orig version; if |GIŠ₃&GIŠ₃| comes before
	     |UŠ&UŠ| then |UŠ&UŠ| wrongly maps to |GIŠ₃&GIŠ₃|.
	   */
	  if (!gdl_orig_mode && strcmp((ccp)cp->orig, (ccp)cp->c10e))
	    hash_add(curr_sl->h, cp->c10e, cp);
#endif
	}
      else if (!cp->c10e)
	cp->c10e = cp->orig;

      ynp->user = cp;
      ynp->utype = N_U_GVL;
      if (gdl_orig_mode)
	{
	  ynp->text = (ccp)cp->orig;
	  gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)cp->orig);
	}
      else
	{
	  ynp->text = (ccp)cp->c10e;
	  gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)cp->c10e);
	}

      if (c_dangling_gps)
	{
	  Node *gp;
	  for (gp = list_first(c_dangling_gps); gp; gp = list_next(c_dangling_gps))
	    gvl_c_dangling_gp(gp);
	}
      
      if (c_implicit_gps)
	{
	  Node *gp;
	  for (gp = list_first(c_implicit_gps); gp; gp = list_next(c_implicit_gps))
	    {
	      /* Set the last node of the group; for a simple unary/binary this is
		 gp->next; but for multi-delim groups this has to be set to the
		 next node of the last delim that is the same kind as gp->text */
	      const char *d = gp->text;
	      Node *last = gp->next;
	      /* Don't generate implicit groups when there is a parse error */
	      if (last)
		{
		  while (1)
		    {
		      if (last->next && !strcmp(last->next->name, "g:o")
			  && (!strcmp(last->next->text, d) || !strcmp(last->next->text, "×")))
			{
			  Node *nxt = last->next;
			  if (nxt)
			    last = nxt; /* now last is the RHS of the next delim */
			  else
			    break; /* this can only happen if there's a parse error
				      that has left delim with no RHS; we will already
				      have complained about that */
			}
		      else if (last->next && last->next->next
			       && !strcmp(last->next->next->name, "g:o")
			       && (last->next->next->text
				   && (!strcmp(last->next->next->text, d)
				       || !strcmp(last->next->next->text, "×"))))
			{
			  last = last->next->next; /* now last is the next g:d */
			}
		      else
			break;
		    }
		}
	      if ((gp->prev && gp->prev->prev) || (last && last->next))
		gvl_c_implicit_gp(gp, last);
	    }
	  list_free(c_implicit_gps, NULL);
	  c_implicit_gps = NULL;
	}

      if (c_explicit_gps)
	{
	  Node *gp;
	  for (gp = list_first(c_explicit_gps); gp; gp = list_next(c_explicit_gps))
	    gvl_c_explicit_gp(gp);
	}
      
      if (cp->mess && !gvl_no_mesg_add)
	mesg_err(ynp->mloc, (ccp)cp->mess);
    }
}

void
g_attr(Node *ynp, gvl_g *gp)
{
  if ('b' == ynp->name[2])
    return;

  if (gp->oid)
    gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "oid", (ccp)gp->oid);
	  
  gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "g:sign", (ccp)gp->sign);

  gp->utf8 = gvl_cuneify(gp->sign);
  if (gp->utf8)
    gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "g:utf8", (ccp)gp->utf8);
      
  gp->key = gvl_key(gp, gdlpool);
  if (gp->key)
    gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "key", (ccp)gp->key);
	  
  if (ynp->kids)
    gdl_prop_kv(ynp, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)gp->orig);	  
}

const char *gvl_name_from_type[256] = {
  ['g'] = "g:s",
  ['n'] = "g:n",
  ['p'] = "g:p",
  ['s'] = "g:s",
  ['v'] = "g:v"
};
void
gvl_simplexg(Node *ynp)
{
  gvl_g *gp = NULL;
  unsigned const char *g = NULL;

  if (!ynp || !ynp->text || ynp->name[2] == 'x' || !strcmp(ynp->name, "g:gp")
      || /*'n' == curr_lang*/ /* gdl_lang_context->mode != m_graphemic */ 'g' != *ynp->name)
    return;

  g = (uccp)ynp->text;

  if (gvl_trace)
    fprintf(stderr, "gvl_simplexg: called with g=%s\n", g);

  if (!(gp = hash_find(curr_sl->h,g)) || !strcmp(ynp->name, "g:B"))/* don't retrieve gp from hash if barenum */
    {
      if ((gp = gvl_s(ynp)) && (g[1] || ('n' != g[0] && 'N' != g[0]))) /* don't hash 'n' */
	hash_add(curr_sl->h,gp->orig,gp); /* gp->orig is in curr_sl->p */
    }
  else if (!strcmp(ynp->name, "g:g"))
    {
      if (!(ynp->name = gvl_name_from_type[*(unsigned char*)gp->type]))
	{
	  if ('N' == *gp->type)
	    {
	      ynp->name = sll_has_sign_indicator(gp->orig) ? "g:s" : "g:v";
	    }
	  else
	    {
	      mesg_verr(ynp->mloc, "gvl_simplexg: internal error: %s not in gvl_name_from_type (orig=%s)\n",
			gp->type, gp->orig);
	      ynp->name = "g:s";
	    }
	}
    }
  
  /* it isn't an error for gp to be NULL because when we gvl_n_sexify
     in gvl_s the result ynp is a g:gp and doesn't have a gp node */
  if (gp)
    {
      ynp->user = gp;
      ynp->utype = N_U_GVL;

      if (!strcmp(ynp->name, "g:N"))
	ynp->name = *gp->type == 's' ? "g:s" : "g:v";	

      if (gp->sign)
	g_attr(ynp, gp);

      if (gp->mess && !gvl_no_mesg_add)
	mesg_err(ynp->mloc, (ccp)gp->mess);
    }
}

static int
ndig(const char *text)
{
  return 'N' == *text && isdigit(text[1]);
}

void
gvl_valuqual(Node *vqnp)
{
  if (!vqnp || !vqnp->kids || !vqnp->kids->next)
    return;

  if (gvl_trace)
    fprintf(stderr, "gvl_valuqual: called\n");

#if 0
  if (strcmp(vqnp->name, "g:q") && !strcmp(vqnp->rent->name, "g:q"))
    vqnp = vqnp->rent;
#endif
  
  if ('q' == vqnp->name[2])
    {
      vqnp->mloc = vqnp->kids->mloc;
      
      if ('R' == vqnp->kids->name[2]
	  || 'N' == vqnp->kids->name[2]
	  || (vqnp->kids->text && !strcmp(vqnp->kids->text, "X")
	      && vqnp->kids->next && ndig(vqnp->kids->next->text))
	  || ('n' == vqnp->kids->name[2] && !vqnp->kids->kids)
	  ) /* gvl_s make n or N type g:n; but parsed 'g:n', e.g., 1(diš), stays as a g:q, not a further g:n parse */
	{
	  gvl_n(vqnp);
	  gvl_g *qgp = (gvl_g*)vqnp->user;
	  if (qgp->oid)
	    {
	      if (qgp->sign)
		{
		  g_attr(vqnp, qgp);
		  if (vqnp->kids)
		    {
		      Prop *xprop = prop_find_kv(vqnp->kids->props, "xml:id", NULL);
		      if (xprop)
			{
			  prop_drop_kv(vqnp->kids->props, "xml:id", NULL);
			  gdl_prop_kv(vqnp, GP_ATTRIBUTE, PG_GDL_INFO, "xml:id", xprop->u.k->v);
			}
		    }
		}
	    }
	}
      else
	{
	  gvl_q(vqnp);
	  gvl_g *qgp = (gvl_g*)vqnp->user;
	  if (qgp && qgp->type && 'q' == *qgp->type && qgp->oid)
	    {
	      if (qgp->sign)
		g_attr(vqnp, qgp);
	      gvl_g *vp = vqnp->kids->user;
	      gvl_g *qp = vqnp->kids->next->user;
	      uccp v = vp->c10e ? vp->c10e : vp->orig;
	      if (sll_has_sign_indicator(v))
		v = utf_lcase(v);
	      char fvp[strlen((ccp)v) + 10];
	      sprintf(fvp,"%s.%s",qp->oid,v);
	      ((gvl_g*)(vqnp->user))->sp_oid = (ccp)sll_lookup(sll_tmp_key((ucp)fvp, "fvp"));
	      /*if (!*((gvl_g*)vqnp->user)->oid)*/ /* We always want the vqpn oid to be the qualifier */
		((gvl_g*)vqnp->user)->oid = qp->oid;
	    }
	}
      
      if (strcmp(vqnp->name, "g:corr"))
	{
	  if (vqnp->user)
	    {
	      if (((gvl_g*)vqnp->user)->mess && !gvl_no_mesg_add)
		mesg_err(vqnp->mloc, (ccp)((gvl_g*)(vqnp->user))->mess);
	    }
	  else	
	    {
	      mesg_verr(vqnp->mloc, "failed to create grapheme structure from '%s'", vqnp->text);
	    }
	}
      else
	{
	  vqnp->name = "g:gg";
	  gdl_prop_kv(vqnp, GP_ATTRIBUTE, PG_GDL_INFO, "g:type", "correction");
	}
    }
}
