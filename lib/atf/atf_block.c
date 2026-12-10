#include <oraccsys.h>
#include <mesg.h>
#include <scan.h>
#include "gdllib.h"
#include "atf.h"
#include "atf_bld.h"
#include "blocktok.h"
#include "otf-defs.h"

static int kirflag = 0;
static int segflag = 0;
static int tabflag = 0;
static int verflag = 0;
static int non_label_div = 0;

static void block_div(Mloc l, Block *bp, char *rest);
static void block_hdr(Mloc l, Block *bp, char *rest);
static void block_lev(Mloc l, Block *bp, char *rest);
static char *scan_flags(Mloc l, const char *s, char *f);
static int at_prime(unsigned char *s, unsigned char **p);
static void atf_implicit(const char *n);
static void m_types(const char *s, const char **typep, const char **subtp);
static char *obj_args(Mloc l, Block *bp, char *s, char flags[]);
static char *srf_args(Mloc l, Block *bp, char *s, char flags[]);
static char *frg_args(Mloc l, Block *bp, char *s, char flags[]);
static char *col_args(Mloc l, Block *bp, char *s, char flags[]);
static const char *xid_block(void);

static Node *ancestor_or_self_level_as(Node *np, Block_level b, int auto_set);

Stck *div_stck;
static int xid = 0;

static char block_flags[256] = { ['?'] = 1, ['!'] = 1 , ['*'] = 1 };
const char *primes[] = {"′","″","‴","⁗","⁗′","⁗″","⁗‴","⁗⁗"};
const char *Primes[] = {"p", "P", "Pp", "PP", "PPp", "PPP", "PPPp", "PPPP" };

#define MAX_FLAGS 5
#define MAX_PRIMES 9 /* character count for normalized ' chars */

int div_level;
int header_id;

Lninfo lninfo;
static int m_object_index = 0;

unsigned char idbuf[MAX_IDBUF_LEN+1];

extern Hash *last_tlit_h_hash;
extern struct node **last_tlit_h;
static int lth_alloced = 0;
#if 0
extern int line_trace;
#endif
extern int lth_used;
extern int last_tlit_h_decay;

#define MAX_ROMAN 40
const char * const roman[] = {
  "", 
  "i", "ii", "iii", "iv", "v", "vi", "vii", "viii", "ix", "x", 
  "xi", "xii", "xiii", "xiv", "xv", "xvi", "xvii", "xviii", "xix", "xx", 
  "xxi", "xxii", "xxiii", "xxiv", "xxv", "xxvi", "xxvii", "xxviii", "xxix", "xxx",
  "xxxi", "xxxii", "xxxiii", "xxxiv", "xxxv", "xxxvi", "xxxvii", "xxxviii", "xxxix", 
  "xl"
};

void
atf_block_xid(void)
{
  xid = 0;
}

/* Do generic setup for @-block token and then pass control to
   block-level/type specific handlers */
void
atf_bld_block(Mloc l, Blocktok *btp, char *rest)
{
  atf_group_wrapup();
#if 0
  if (line_trace)
    atf_lex_line_trace(&l);
#endif
  Block *bp = memo_new(atfmp->mblocks);
  bp->utype = N_U_BLOCK;
  bp->bt = btp;
  bp->literal = (ccp)pool_copy((uccp)rest, atfmp->pool);

  if ('=' == *rest)
    ++rest;

  if (bp->bt->type == B_FRAGMENT)
    {
      Node *np = ancestor_or_self_level_as(abt->curr, B_COLUMN, 0);
      if (!np)
	atfp->frag_type = F_SURFACE;
      else
	atfp->frag_type = F_SUBSURF;
    }
  
  /* Take care not to create a div np in this routine because
     block_div handles that and does div/end div checking */
  if (bp->bt->type != B_DIVISION)
    {
      set_block_curr(&l,bp->bt->type);

      if (bp->bt->type == B_MILESTONE || bp->bt->type == B_DISCOURSE
	  /* no longer return Y_FRAGMENT, see atf.l:atf_block */
	  /*|| bp->bt->bison == Y_FRAGMENT*/)
	bp->np = atf_add("m", &l);
      else if (atfp->edoc == EDOC_TRANSLITERATION)
	bp->np = atf_push(bp->bt->name, &l);
      else
	bp->np = atf_add(bp->bt->name, &l);
      bp->np->user = bp;
      curr_block = bp;
    }

  atf_input(l, LT_BLOCK, bp);

  switch (bp->bt->type)
    {
    case B_OBJECT:
    case B_OBJFRAG:
      xid_block();
      reset_lninfo();
      block_lev(l, bp, rest);
      break;
    case B_SURFACE:
    case B_SRFFRAG:
      reset_lninfo();
      block_lev(l, bp, rest);
      break;
    case B_FRAGMENT:
    case B_COLFRAG:
      reset_lninfo();
      block_lev(l, bp, rest);
      break;
    case B_COLUMN:
      ++lninfo.colno;
      lninfo.lineno = lninfo.lineprimes = 0;
      block_lev(l, bp, rest);
      break;
    case B_DIVISION:
      reset_lninfo();
      block_div(l, bp, rest);
      break;
    case B_H1:
    case B_H2:
    case B_H3:
      block_hdr(l, bp, rest);
      break;
    case B_DISCOURSE:
    case B_MILESTONE:
      atf_milestone(bp, rest);
      break;
    default:
      break;
    }
}

/* bp is Block and rest is the remainder of the @-line.

   (replacement for otf block.c:ntoken())
 */
static void
block_lev(Mloc l, Block *bp, char *rest)
{
  char *s = rest;
  char flags[MAX_FLAGS+1] = { '\0' };

  while (isspace(*s))
    ++s;

  /* handle @obverse? etc */
  if (block_flags[(unsigned char)*s])
    s = scan_flags(l, s, flags);

  switch (bp->bt->type)
    {
    case B_OBJECT:
      if (*flags && !strcmp(bp->bt->name, "object"))
	mesg_verr(&l, "flags not allowed after @object; should follow object type arg");
      s = obj_args(l, bp, s, flags);
      break;
    case B_SURFACE:
      if (*flags && !strcmp(bp->bt->name, "surface"))
	mesg_verr(&l, "flags not allowed after @surface; should follow surface type arg");
      s = srf_args(l, bp, s, flags);
      break;
    case B_FRAGMENT:
      atf_xprop(bp->np, "type", "locator");
      atf_xprop(bp->np, "subtype", "fragment");
      s = frg_args(l, bp, s, flags);
      if (bp->subt)
	{
	  bp->np->text = (ccp)pool_copy((uccp)bp->subt, atfmp->pool);
	  label_frag(bp->np, (uccp)bp->np->text);
	}
      break;
    case B_OBJFRAG:
    case B_SRFFRAG:
    case B_COLFRAG:
      bp->np->name = "fragment";
      s = frg_args(l, bp, s, flags);
      if (bp->subt)
	{
	  bp->subt = (ccp)pool_copy((uccp)bp->subt, atfmp->pool);
	  atf_xprop(bp->np, "n", bp->subt);
	  label_frag(bp->np, (uccp)bp->subt);
	}
      break;
    case B_COLUMN:
      if (*flags)
	mesg_verr(&l, "flags not allowed after @column; should follow column number");
      if (*s)
	s = col_args(l, bp, s, flags);
      else
	mesg_verr(&l, "@column requires a column number");
      break;
    default:
      fprintf(stderr, "block_lev: internal error: unhandled block type\n");
      break;
    }

  if (bp->flag)
    {
      const char *f = bp->flag;
      while (*f)
	switch (*f++)
	  {
	  case '?':
	    atf_xprop(bp->np, "g:queried", "1");
	    break;
	  case '!':
	    atf_xprop(bp->np, "g:remarked", "1");
	    break;
	  case '*':
	    atf_xprop(bp->np, "g:collated", "1");
	    break;
	  default:
	    mesg_vwarning(l.file, l.line, "bad flag in block line at: %s",f[-1]);
	    break;
	  }
    }

  /* Each case above needs to move 's' beyond the last permissible token for its type */
  while (isspace(*s))
    ++s;
  if (*s)
    mesg_vwarning(l.file, l.line, "bad character in block line at: %s",s);
}

static void
new_variant(Mloc *mp)
{
  /* always initiate a new @variant */
  Block *vp = memo_new(atfmp->mblocks);
  vp->utype = N_U_BLOCK;
  vp->bt = blocktok("variant", strlen("variant"));
  vp->np = atf_push("variant", mp);
  vp->np->user = vp;
}

static void
block_div(Mloc l, Block *bp, char *rest)
{
  char **toks = NULL;
  char *tokx[] = { NULL , NULL , NULL };
  size_t vsiz = 0;
  if (rest && strlen(rest))
    {
      /*fprintf(stderr, "block_div: rest=%s\n", rest);*/
      toks = vec_from_str(strdup(rest), NULL, &vsiz);
      if (vsiz <= 0)
	fprintf(stderr, "vec_from_str: no tokens in %s\n", rest);
    }
  else
    toks = tokx;

  unsigned const char *divtok = (toks[0] ? pool_copy((uccp)toks[0], atfmp->pool) : NULL);
  unsigned const char *ntok = (toks[1] ? pool_copy((uccp)toks[1], atfmp->pool) : NULL);
  char *xtok = (toks[1] && toks[2] ? vec_to_str(&toks[2], vsiz-2, " ") : NULL);

  if (toks != tokx)
    vec_free(&toks);

#if 1
  if (atfmp->llines)
    atf_group_wrapup();
#else
  if (!strcmp(abt->curr->name, "lg"))
    {
      atf_tlit_wrapup();
      tree_pop(abt);
    }
#endif

  if (!strcmp(bp->bt->name, "variant") && !strcmp(abt->curr->name, "variant"))
    {
      if (abt->curr->kids)
	tree_pop(abt);
    }
  else
    {
      while (abt->curr->rent
	     && (!abt->curr->user
		 || (((Node*)abt->curr->user)->utype != N_U_BLOCK
		     || (((Block*)abt->curr->user)->bt->type != B_DIVISION
			 && ((Block*)abt->curr->user)->bt->type != B_TEXT))))
	abt->curr = abt->curr->rent;
    }
  
  if (!strcmp(bp->bt->name,"end") || !strcmp(bp->bt->name,"endvariants"))
    {
      /*if (((Block*)abt->curr->user)->bt->type == B_TEXT)*/
      if (!div_stck)
	mesg_verr(&l, "block_div: @end before @div\n");
      else
	{
	  Node *bnode = (Node*)stck_pop(div_stck);
	  if ((intptr_t)bnode > 0)
	    {
	      const char *type = NULL;
	      if (bnode->props)
		type = prop_find_kv(bnode->props, "type", NULL)->u.k->v;
	      if (stck_peek(div_stck) < 0)
		{
		  stck_term(div_stck);
		  div_stck = NULL;
		}
	      if (!bp->bt->name[3]) /* "end" */
		{
		  if (divtok)
		    {
		      if (!type)
			mesg_verr(&l, "mismatched @end %s versus untyped @div\n", divtok);
		      else if (type && strcmp(type, (ccp)divtok))
			mesg_verr(&l, "mismatched @end %s versus @div %s\n", divtok, type);
		      else
			{
			  if (!strcmp((ccp)divtok, "kirugu"))
			    kirflag = 0;
			  else if (!strcmp((ccp)divtok, "segment"))
			    segflag = 0;
			  else if (!strcmp((ccp)divtok, "tablet"))
			    tabflag = 0;
			  else if (!strcmp((ccp)divtok, "version"))
			    verflag = 0;
			  (void)tree_pop(abt);
			}
		    }
		  else
		    {
		      if (type)
			mesg_verr(&l, "mismatched @end versus @div %s\n", divtok, type);
		      else
			(void)tree_pop(abt);
		    }
		}
	      else
		{
		  if (strcmp(bnode->name, "variants"))
		    mesg_verr(&l, "mismatched @endvariants versus @div %s\n", type);
		  else
		    {
		      /* We are in <variant> */
		      (void)tree_pop(abt);
		      /* We are in <variants> */
		      (void)tree_pop(abt);
		    }
		}
	    }
	  else
	    mesg_verr(&l, "superfluous @end");
	}
    }
  else
    {
      Node *np = atf_push(bp->bt->name, &l);
      np->user = bp;
      if (!div_stck)
	div_stck = stck_init(8);
      if (strcmp(bp->bt->name, "variant"))
	stck_push(div_stck, (intptr_t)np);
      if (divtok)
	atf_xprop(np, "type", (ccp)divtok);
      if (ntok)
	atf_xprop(np, "n", (ccp)ntok);
      if (xtok)
	atf_xprop(np, "subt", (ccp)xtok);

      if (divtok)
	{
	  ++div_level;
#if 1
	  if (!xstrcmp(divtok,"segment"))
	    label_segtab("Seg.",ntok);
	  else if (!xstrcmp(divtok,"kirugu"))
	    label_segtab("Kir.",ntok);
	  else if (!xstrcmp(divtok,"tablet"))
	    label_segtab("Tab.",ntok);
	  else if (!xstrcmp(divtok,"version"))
	    label_segtab("Ver.",ntok);
	  /* else?? */
	  non_label_div = 0;
#else
	  if (!xstrcmp(divtok,"segment"))
	    segflag = 1;
	  else if (!xstrcmp(divtok,"kirugu"))
	    kirflag = 1;
	  else if (!xstrcmp(divtok,"tablet"))
	    tabflag = 1;
	  else if (!xstrcmp(divtok,"version"))
	    verflag = 1;
	  else if (/*!xstrcmp(divtok,"kirugu")
		     ||*/ !xstrcmp(divtok,"trailer")
		   || !xstrcmp(divtok,"jicgijal"))
	    non_label_div = 1;
      
	  if (verflag && xstrcmp(ntok,"0"))
	    label_segtab("Ver.",ntok);
      
	  if (!non_label_div)
	    {
	      if (segflag && xstrcmp(ntok,"0"))
		label_segtab("Seg.",ntok);
	      else if (kirflag && xstrcmp(ntok,"0"))
		label_segtab("Kir.",ntok);
	      else if (tabflag && xstrcmp(ntok,"0"))
		label_segtab("Tab.",ntok);
	      else if (divtok)
		label_segtab(cc(divtok),ntok);
	      non_label_div = 0;
	    }
#endif
	}
      else if (!xstrcmp(bp->bt->name,"variants")) 
	{
#if 0
	  if (!strcmp(((Block*)abt->curr->rent->user)->bt->name, "variants"))
	    mesg_verr(&l, "nested @variants not allowed");
	  else
#endif
	    new_variant(&l);
	} 
      else if (!xstrcmp(bp->bt->name,"variant"))
	{
#if 0
	  /* 2026-11-24: this should be redundant because earlier in
	     this function we auto-create @variant when we see
	     @variants and then reset curr to @variants before
	     naturally adding a node for @variant */
	  Node *vars = node_ancestor_or_self(abt->curr, "variants");
	  if (!vars)
	    mesg_verr(&l, "orphan @variant");
	  else
	    {
	      tree_curr(vars);
	      new_variant(&l);
	    }
#endif
	}
      else
	mesg_verr(&l, "@div must give division type");
    }
}

static void
block_hdr(Mloc l, Block *bp, char *rest)
{
  Node *np = atf_add("h", &l);

  if ((lth_used+1) >= lth_alloced)
    {
      lth_alloced += 8;
      last_tlit_h = realloc(last_tlit_h, lth_alloced * sizeof(struct node *));
    }
  last_tlit_h[lth_used++] = abt->curr;
  last_tlit_h_decay = 1;

  atf_xprop(np, "level", (bp->bt->name[1]=='1'?"1":(bp->bt->name[1]=='2'?"2":"3")));
  sprintf((char *)idbuf,"%s.h%d",textid,header_id++);
  atf_xprop(np, "xml_id", (ccp)pool_copy(idbuf, atfmp->pool));
  while (isspace(*rest))
    ++rest;
#if 1
  np->text = rest;
#else
  htext = rest;
  /* this really needs to be a parsed para */
  (void)trans_inline(current,htext,NULL,0);
#endif
}

void
block_mls(Mloc l, Block *bp, char *rest)
{
  bp->literal = (ccp)pool_copy((uccp)rest, atfmp->pool);
  m_types(rest, &bp->type, &bp->subt);
  if (bp->type)
    {
      atf_xprop(bp->np, "type", bp->type);
      if (bp->subt)
	atf_xprop(bp->np, "subtype", bp->subt);
    }
}

void
reset_lninfo(void)
{
  memset(&lninfo,'\0', sizeof(Lninfo));
  m_object_index = 0;
}

static char *
scan_flags(Mloc l, const char *s, char *f)
{
  int len = 0;
  while (len < MAX_FLAGS && block_flags[(unsigned)*s])
    f[len++] = *s++;
  if (block_flags[(unsigned)*s])
    mesg_verr(&l, "ignoring excess block flags");
  f[len] = '\0';
  return (char*)s;
}

static int
at_prime(unsigned char *s,  unsigned char **p)
{
  switch (*s)
    {
    case '\'':
      *p = ++s;
      return 1;
    case '"':
      *p = ++s;
      return 2;
    case 0xe2:
      switch (s[1])
	{
	case 0x80:
	  switch (s[2])
	    {
	    case 0xb2:
	      *p = s += 3;
	      return 1;
	    case 0xb3:
	      *p = s += 3;
	      return 2;
	    case 0xb4:
	      *p = s += 3;
	      return 3;
	    }
	case 0x81:
	  if (0x97 == s[3])
	    {
	      *p = s += 3;
	      return 4;
	    }
	}
    }
  return 0;
}

/* lib/atf initially supports up to 2 quad-primes--hard to believe
   anyone could ever need more; primes are normalized to Unicode
   characters here */
int
scan_primes(const char *s, const char **endp)
{
  int len = 0;
  while (1)
    {
      int nprimes = at_prime((ucp)s, (unsigned char **)&s);
      if (nprimes)
	{
	  len += nprimes;
	  if (len >= MAX_PRIMES)
	    {
	      warning("ignoring excess primes");
	      len = 8;
	      break;
	    }
	}
      else
	break;
    }
  *endp = s;
  return len;
}

static void
atf_implicit(const char *n)
{
  Block *bp = memo_new(atfmp->mblocks);
  bp->utype = N_U_BLOCK;
  bp->implicit = 1;
  bp->bt = blocktok(n, strlen(n));
  Node *np = atf_push(n, abt->curr->mloc);
  np->user = bp;

  if (!strcmp(n, "object"))
    atf_xprop(np, "type", "tablet");
  else if (!strcmp(n, "surface"))
    atf_xprop(np, "type", "obverse");
  else if (!strcmp(n, "column"))
    atf_xprop(np, "n", "0");
  atf_xprop(np, "implicit", "1");
}

static void
m_types(const char *s, const char **typep, const char **subtp)
{
  char *p = (char*)pool_copy((uccp)s, atfmp->pool);
  *typep = p;
  while (*p && !isspace(*p))
    ++p;
  if (*p)
    *p++ = '\0';
  *subtp = p;
  while (*p && !isspace(*p))
    ++p;
  if (*p)
    *p = '\0';      
}

/* Find the ancestor-or-self which is a block token at the level of arg2;
 * if not found, set tree_curr to the first ancestor-or-self that wasn't a block.
 */
static Node *
ancestor_or_self_level_as(Node *np, Block_level b, int auto_set)
{
  Node *non_block = NULL;
  while (1)
    {
      if (!np->user || N_U_BLOCK != ((Node*)(np->user))->utype)
	{
	  if (!non_block)
	    non_block = np;
	  if (np->rent)
	    np = np->rent;
	  else
	    break;
	}
      else if (((Block*)np->user)->bt->type == b)
	return np;
      else if (np->rent)
	np = np->rent;
      else
	break;
    }
  if (auto_set)
    {
      if (non_block)
	tree_curr(non_block);
      else
	tree_curr(np);
    }
  return NULL;
}

Node *
ancestor_or_self_level(Node *np, Block_level b)
{
  return ancestor_or_self_level_as(np, b, 1);
}

/* Ensure that abt->curr is appropriate for attaching the new block */
void
set_block_curr(Mloc *l, Block_level b)
{

  if (EDOC_COMPOSITE == atfp->edoc || atfp->edoc == EDOC_SCORE)
    {
      Node *np = ancestor_or_self_level_as(abt->curr, B_DIVISION, 0);
      if (!np)
	np = ancestor_or_self_level(abt->curr, B_TEXT);
      if (np)
	tree_curr(np);
    }
  else
    {
      switch (b)
	{
	case B_OBJECT:
	  tree_curr(abt->root->kids); /* add '->last' here? */
	  break;
	case B_SURFACE:
	  {
	    Node *np = ancestor_or_self_level_as(abt->curr, B_OBJECT, 0);
	    if (!np)
	      {
		Node *fp = ancestor_or_self_level_as(abt->curr, B_OBJFRAG, 0);
		if (!fp)
		  atf_implicit("object");
		else
		  tree_curr(fp);
	      }
	    else
	      tree_curr(np);
	  }
	  break;
	case B_COLUMN:
	  {
	    Node *fp = ancestor_or_self_level_as(abt->curr, B_SRFFRAG, 0);
	    if (!fp)
	      {
		Node *np = ancestor_or_self_level_as(abt->curr, B_SURFACE, 0);
		if (!np)
		  {
		    Node *op = ancestor_or_self_level_as(abt->curr, B_OBJECT, 0);
		    if (!op)
		      {
			(void)ancestor_or_self_level_as(abt->curr, B_TEXT, 1);
			if (!op)
			  atf_implicit("object");
		      }
		    atf_implicit("surface");
		  }
		else
		  tree_curr(np);
	      }
	    else
	      tree_curr(fp);
	  }  
	  break;
	case B_SRFFRAG:
	  {
	    Node *np = ancestor_or_self_level_as(abt->curr, B_SURFACE, 0);
	    if (np)
	      tree_curr(np);
	    else
	      atf_implicit("object");
	  }
	  break;
	case B_OBJFRAG:
	  {
	    Node *np = ancestor_or_self_level_as(abt->curr, B_OBJECT, 0);
	    if (np)
	      tree_curr(np);
	  }
	  break;
	case B_COLFRAG:
	  {
	    Node *np = ancestor_or_self_level_as(abt->curr, B_COLUMN, 0);
	    if (np)
	      tree_curr(np);
	  }
	  break;
	case B_FRAGMENT:
	  /**@fragment is either a surface-level tag or a sub-column
	   * level one so fragments can be edited with all columns
	   * grouped together or with their text content split
	   * discontinuously over several columns. In other words, a
	   * text can have:
	  */
	  /**@tablet
	   * @fragment a
	   * @column 1
	   * @column 2
	   * @fragment b
	   * @column 1
	   * @column 2
	   */
	  /* or */
	  /**@column 1
	   * @fragment a
	   * @fragment b
	   * @column 2
	   * @fragment a
	   * @fragment b
	   */

	  if (atfp->frag_type == F_SURFACE)
	    {
	      Node *np = ancestor_or_self_level_as(abt->curr, B_OBJECT, 0);
	      if (!np)
		atf_implicit("object");
	      else
		tree_curr(np);
	      return; /* PREVENT FALL THROUGH */
	    }
	  /* FALLS THROUGH */
	case B_H1:
	case B_H2:
	case B_H3:
	case B_MILESTONE:
	case B_LINE:
	  {
	    Node *fp = ancestor_or_self_level_as(abt->curr, B_COLFRAG, 0);
	    if (!fp)
	      {
		Node *np = ancestor_or_self_level_as(abt->curr, B_COLUMN, 0);
		if (!np)
		  {
		    Node *sp = ancestor_or_self_level_as(abt->curr, B_SURFACE, 0);
		    if (!sp)
		      {
			Node *op = ancestor_or_self_level_as(abt->curr, B_OBJECT, 0);
			if (!op)
			  {
			    tree_curr(abt->root->kids);
			    atf_implicit("object");
			  }
			atf_implicit("surface");
		      }
		    atf_implicit("column");
		  }
		else
		  tree_curr(np);
	      }
	    else
	      tree_curr(fp);
	  }
	  break;
	case B_DISCOURSE:
#if 1
	  {
	    Node *dp = node_ancestor_or_self(abt->curr, "lg");
	    if (!dp)
	      {
		dp = node_ancestor_or_self(abt->curr, "l");
		if (!dp)
		  {
		    if (!curr_block)
		      mesg_verr(l, "set_block_curr: B_DISCOURSE found as top-level block. Strange.");
		    /* else leave abt-curr where it is? */
		  }
		else
		  tree_curr(dp->rent);
	      }
	    else
	      tree_curr(dp->rent);
	  }
#else
	  if (curr_block)
	    tree_curr(curr_block->np->rent);
	  else
	    mesg_verr(l, "set_block_curr: B_DISCOURSE found as top-level block. Strange.");
#endif
	  break;
	default:
	  /* other types may not need any reset of curr */
	  phase = "atfblock";
	  mesg_verr(l, "set_block_curr: reached default on value %d", b);
	  phase = NULL;
	  break;
	}	
    }
}

/* As reimplemented primes are not supported on object or surface
 * tags; are they needed for @face a′ ?
 *
 * Each of the xxx_args routines must set bp->label to the independent
 * label segment for the block; update_label computes the combined
 * label for the block in context and sets it as a property on bp->np.
 */

static char *
obj_args(Mloc l, Block *bp, char *s, char flags[])
{
  const char *stype = NULL;
  if (strcmp(bp->bt->name, "object"))
    {
      bp->np->name = "object";
      const char *stype = scan_name(NULL, s, &s);
      const char *stype2 = (s&&*s)?scan_name(NULL, s, &s):NULL;
      atf_xprop(bp->np, "type", stype);
      if (stype2)
	{
	  bp->subt = stype2;
	  atf_xprop(bp->np, "n", bp->subt);
	  bp->label = bp->subt;
	}
    }
  else
    {
      stype = scan_name(NULL, s, &s);
      while (isspace(*s))
	++s;
      if (isalpha(*s))
	{
	  const char *stype2 = scan_name(NULL, s, &s);
	  if (!strcmp(stype, "fragment"))
	    {
	      if (stype2)
		bp->subt = stype2;
	      bp->np->name = "fragment";
	      atf_xprop(bp->np, "n", bp->subt);
	      bp->label = bp->subt;
	    }
	  else
	    {
	      atf_xprop(bp->np, "type", stype);
	      if (stype2)
		{
		  bp->subt = stype2;
		  atf_xprop(bp->np, "n", bp->subt);
		  bp->label = bp->subt;
		}
	    }
	}
      atf_xprop(bp->np, "type", stype);
      s = scan_flags(l, s, flags);
    }
  if (*flags)
    bp->flag = (ccp)pool_copy((uccp)flags, atfmp->pool);

  if (!bp->label)
    {
      if (bp->bt->nano)
	bp->label = (ccp)bp->bt->nano;
      else if (bp->bt->abbr)
	bp->label = (ccp)bp->bt->abbr;
      else
	bp->label = xid_block();
    }
  
  update_label(bp->np, etu_none);

  return s;
}

static char *
srf_args(Mloc l, Block *bp, char *s, char flags[])
{
  const char *stype = NULL;
  if (strcmp(bp->bt->name, "surface"))
    {
      bp->np->name = "surface";
      atf_xprop(bp->np, "type", stype = bp->bt->name);
    }
  else
    {
      atf_xprop(bp->np, "type", stype = scan_name(NULL, s, &s));
      s = scan_flags(l, s, flags);
    }
  if (stype && !strcmp(stype, "face"))
    {
      while (isspace(*s))
	++s;
      const char *face = scan_name(NULL, s, &s);
      if (strlen(face) != 1 || !islower(*face))
	{
	  mesg_verr(&l, "face must be a single lower case letter\n");
	  face = NULL;
	}
      else
	s = scan_flags(l, s, flags);

      const char *fprimes = "";
      int nprimes = scan_primes(s, (const char **)&s);
      if (nprimes)
	fprimes = primes[nprimes-1];

      if (face)
	{
	  char flabel[strlen(face)+strlen(fprimes)+2];
	  strcpy(flabel, face);
	  if (*fprimes)
	    strcat(flabel, fprimes);
	  bp->subt = bp->label = (ccp)pool_copy((uccp)flabel, atfmp->pool);
	  atf_xprop(bp->np, "n", bp->label);
	}
      else
	{
	  atf_xprop(bp->np, "n", stype);
	  bp->label = stype;
	}
    }
  else
    {
      char *n = scan_name(NULL, s, &s);
      if (n && *n)
	{
	  atf_xprop(bp->np, "n", n);
	  int len = strlen(bp->bt->name)+strlen(n)+2;
	  bp->label = (ccp)pool_alloc(len, atfmp->pool);
	  sprintf((char*)bp->label, "%s %s", bp->bt->name, n);
	}
    }

  if (*flags)
    bp->flag = (ccp)pool_copy((uccp)flags, atfmp->pool);

  if (!bp->label)
    {
      if (bp->bt->nano)
	bp->label = (ccp)bp->bt->nano;
      else if (bp->bt->abbr)
	bp->label = (ccp)bp->bt->abbr;
      else
	bp->label = xid_block();
    }

  update_label(bp->np, etu_none);
  return s;  
}

static char *
frg_args(Mloc l, Block *bp, char *s, char flags[])
{
  const char *face = s/*scan_name(NULL, s, &s)*/;
  if (face)
    bp->subt = face;

#if 0
  if (bp->bt->nano)
    bp->label = (ccp)bp->bt->nano;
  else
    bp->label = xid_block();
#endif

  update_label(bp->np, etu_none);
  
  return s+strlen(s);  
}

static char *
col_args(Mloc l, Block *bp, char *s, char flags[])
{
  char colnum[5];
  int len = 0;
  *colnum = '\0';
  while (len < 5 && isdigit(*s))
    colnum[len++] = *s++;
  if (len == 5)
    {
      mesg_verr(&l, "column number too long (max 4 digits), ignoring excess\n");
      --len;
    }
  colnum[len] = '\0';
  if (strlen(colnum))
    {
      atf_xprop(bp->np, "n", (ccp)pool_copy((uccp)colnum, atfmp->pool));
      int rnum = atoi(colnum);
      const char *rstr = "";
      if (rnum < sizeof(roman))
	rstr = roman[rnum];
      else
	mesg_vwarning(l.file, l.line, "column number %s too big to romanize", colnum);
      const char *cprimes = "";
      int nprimes = scan_primes(s, (const char **)&s);
      if (nprimes)
	cprimes = primes[nprimes-1];
      char clabel[strlen(rstr)+strlen(cprimes)+2];
      strcpy(clabel, rstr);
      if (*cprimes)
	strcat(clabel, cprimes);
      bp->label = (ccp)pool_copy((uccp)clabel, atfmp->pool);
      update_label(bp->np, etu_none);
    }
  s = scan_flags(l, s, flags);
  if (*flags)
    bp->flag = (ccp)pool_copy((uccp)flags, atfmp->pool);
  return s;
}

static const char *
xid_block(void)
{
  char idbuf[5];
  sprintf((char*)idbuf,"x%d",xid++);
  return (ccp)pool_copy((uccp)idbuf, atfmp->pool);
}

