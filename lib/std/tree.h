#ifndef TREE_H_
#define TREE_H_

#include <memo.h>
#include <mesg.h>
#include <pool.h>
#include <prop.h>

enum nscode { NS_NONE=0 , NS_CBD , NS_GDL , NS_SL , NS_XTF , NS_XCL , NS_XMD , NS_XTR ,
	      NS_CFY, NS_HTM, NS_INL, NS_BIB, NS_ATF , NS_XML , NS_XFF , NS_XLINK , NS_XINCLUDE , NS_NOTE ,
	      NS_LAST };
typedef enum nscode nscode;
typedef nscode nsrefs[NS_LAST];

typedef struct treemem
{
  Memo *node_mem;
  Memo *prop_mem;
  Memo *keva_mem;
  Memo *mloc_mem;
  Pool *pool;
  Pool *pooh;
} Treemem;

typedef struct tree {
  struct treemem *tm;
  struct node *root;
  struct node *curr;
  nsrefs ns_used;
  int rootless; /* non-zero means don't print root node */
  int memless; /* don't free tm because it was passed in on init from another tree */
  void *user;
} Tree;

#define tm_keva(t_p) t_p->tm->keva_mem
#define tm_pooh(t_p) t_p->tm->pooh
#define tm_pool(t_p) t_p->tm->pool

struct prop;

typedef enum usertype { N_U_NODE=0 ,
			N_U_ATF ,
			N_U_BIB ,
			N_U_BLOCK ,
			N_U_CFYDIV ,
			N_U_GROUP ,
			N_U_GVL ,
			N_U_ILEM ,
			N_U_KEY ,
			N_U_NOTE ,
			N_U_SCANSEG ,
			N_U_XCL ,
			N_U_XLEM , /* The ilem wrapper used in ATF , xcl_ilem */
			N_U_LANG ,
			N_U_STR ,
			N_U_TOP } Usertype;

typedef struct node {
  Usertype utype;
  enum nscode ns;   	/* node namespace */
  const char *name;    	/* node name */
  const char *text; 	/* unparsed text-data when node comes from cat-style input */
  const char *id;      	/* node ID unique to current run; used for
			   hashing/listing data when processing
			   tree */
  int depth;		/* nesting depth of node; may be -1 if not
			   used by caller */
  struct node *rent; 	/* parent */
  struct node *kids; 	/* children */
  struct node *last; 	/* last sibling, i.e., where we are adding sibs */
  struct node *next; 	/* next sibling */
  struct node *prev; 	/* previous sibling */
  Tree *tree;
  struct prop *props;
  Mloc *mloc;
  void *user;		/* data dependent on node prefix/prefix:name
			   combination */
} Node;

typedef void (*nodehandler)(Node *np, void *user);
typedef nodehandler nodehandlers[NS_LAST];
extern void nodeh_register(nodehandlers nh, nscode c, nodehandler fnc);

extern Tree *tree_init(void);
extern Tree *tree_init_mini(void);
extern Tree *tree_init_mem(Treemem *tmp);
extern Tree *tree_clone(Tree *tp);
extern void tree_reset(Tree *tp);
extern void tree_term(Tree *tp);
extern Node *tree_pop(Tree *tp);
extern Node *tree_push(Tree *tp);
extern Node *tree_add(Tree *tp, nscode ns, const char *name, int depth, Mloc *loc);
extern Mloc *tree_mloc(Tree *tp, const char *file, int line);
extern Node *tree_node(Tree *tp, nscode ns, const char *name, int depth, Mloc *loc);
extern Node *tree_root(Tree *tp, nscode ns, const char *name, int depth, Mloc *loc);
extern void tree_iterator(Tree *tp, void *user,
			  void (*nodefnc)(Node *np, void *user),
			  void (*postfnc)(Node *np, void *user));
extern void node_iterator(Node *tp, void *user,
			  void (*nodefnc)(Node *np, void *user),
			  void (*postfnc)(Node *np, void *user));

extern void tree_iterator_nh(Tree *tp, void *user, nodehandlers nh_node, nodehandlers nh_post);

extern void kids_add_node(Tree *tp, Node *np);
extern Node *kids_rem_last(Tree *tp);

extern void tree_curr(Node *np);
extern void tree_graft(Node *np, Tree *tp);
extern void tree_graft_root(Node *np, Tree *tp);
extern void tree_root_append(Tree *tp, Node *np);

extern void tree_ns_default(Tree *tp, nscode ns);
extern void tree_ns_merge(Tree *tp, nsrefs used);
extern void tree_ns_declare(Tree *tp, nscode c);

extern Node *node_ancestor(Node *np, const char *name);
extern Node *node_ancestor_or_self(Node *np, const char *name);
extern Node *node_before(Node *curr, Node *newn);
extern Node *node_insert(Node *rent, Node *nkid);
extern Node *node_last(Node *np);
extern void node_replace(Node *from, Node *to);
extern Node *node_group(Node *rep, Node *first, Node *last);

extern Treemem *tmem_init(void);
extern Treemem *tmem_init_mini(void);
extern void tmem_term(Treemem *tmem);

#endif/*TREE_H_*/
