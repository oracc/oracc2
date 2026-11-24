#ifndef MEMO_H_
#define MEMO_H_ 1

#include <stdlib.h>
#include <mesg.h>

struct memo
{
  struct memo_block *mem_rover;
  struct memo_block *mem_base;
  int last_element_used;
  int elements_per_alloc;
  int element_size;
};

typedef struct memo Memo;

struct memo_block
{
  void *mem;
  size_t bytes_in_block;
  struct memo_block *next;
};

struct memo_str
{
  const unsigned char *s;
  void *user;
  Mloc m;
};
typedef struct memo_str Memo_str;

extern void lmemo_init(void);
extern void lmemo_term(void);
extern void *memo_reauto(void *vp, size_t osiz, size_t nsiz);
extern char *memo_dup(const char *s);
extern void memo_list(void *vp);
extern void memo_list_list(List *vp);
extern Memo * memo_init (int element_size, int elements_per_alloc);
extern void memo_term(Memo *any);
extern void *memo_merge(Memo *any, size_t *bytes);
extern void *memo_new (Memo *any);
extern void *memo_new_array (Memo *any, int count);
extern void memo_reset (Memo *any);
extern Memo_str* memo_str(Mloc *m, const unsigned char *s);

extern void memo_exec(Memo *m, void (*f)(void *));
extern size_t memo_len(Memo *m);
extern char **memo_keys(Memo *m, size_t *nkeys);

#undef LMEMO_DEBUG

extern void *memo_autod(size_t siz, const char *f, int l);
extern char *memo_dupd(const char *, const char *f, int l);
extern void *memo_autox(size_t siz);
extern char *memo_dupx(const char *);

#ifdef LMEMO_DEBUG
#define memo_auto(x) memo_autod(x,__FILE__,__LINE__)
#define memo_dup(x) memo_dupd(x,__FILE__,__LINE__)
#else
#define memo_auto memo_autox
#define memo_dup memo_dupx
#endif

#endif
