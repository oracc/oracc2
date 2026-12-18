#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "runexpat.h"

#define Q_MAX 15

extern int options(int, char**,const char*);
extern int optind;
int verbose = 0;
int bad_POS[26];

typedef struct q_man
{
  FILE *fp;
  const char *fn;
  int ent;
  char *letter;
  int letter_used;
} Q_man;

Q_man qms[Q_MAX], *q_mans[26], *currqman;

/* This printText implements the same escaping as used by oracc2's
   xmlify library routine */
void
printText(const char *s, FILE *frag_fp)
{
  while (*s)
    {
      if (*s == '<')
	fputs("&lt;",frag_fp);
      else if (*s == '>')
	fputs("&gt;",frag_fp);
      else if (*s == '&')
	fputs("&amp;",frag_fp);
#if 0
      else if (*s == '\'')
	fputs("&apos;",frag_fp);
#endif
      else if (*s == '"')
	fputs("&quot;",frag_fp);
      else
	fputc(*s,frag_fp);
      ++s;
    }
}

void
printStart(FILE *fp, const char *name, const char **atts)
{
  const char **ap = atts;
  printText((const char*)charData_retrieve(), fp);
  fprintf(fp, "<%s", name);
  if (atts)
    {
      for (ap = atts; ap[0]; )
	{
	  fprintf(fp, " %s=\"",*ap++);
	  printText(*ap++, fp);
	  fputc('"', fp);
	}
    }
  fputc('>', fp);
}

void
printEnd(FILE *fp, const char *name)
{
  printText((const char *)charData_retrieve(), fp);
  fprintf(fp, "</%s>", name);
}

void
ei_sH(void *userData, const char *name, const char **atts)
{
  if (!strcmp(name, "entry"))
    {
      const char *n = findAttr(atts, "n");
      const char *p = strchr(n, ']');
      if (p[2] && p[1] >= 'A' && p[1] <= 'Z')
	{
	  int pi = p[1]-'A';
	  if (q_mans[pi])
	    {
	      currqman = q_mans[pi];
	      if (!currqman->letter_used)
		{
		  fprintf(currqman->fp,
			  "<letter xmlns:dc=\"http://dublincore.org/documents/2003/06/02/dces/\" "
			  "dc:title=\"%s\">", currqman->letter);
		  currqman->letter_used = 1;
		}
	      ++currqman->ent;
	      printStart(currqman->fp, name, atts);
	    }
	  else
	    {
	      if (!bad_POS[pi])
		{
		  fprintf(stderr, "qpnsplitx: no file output for POS %s\n", p+1);
		  bad_POS[pi] = 1;
		}
	      currqman = NULL;
	    }
	}
      else
	{
	  fprintf(stderr, "qpnsplitx: unexpected POS %s in qpn glossary\n", p);	  
	  currqman = NULL;
	}
    }
  else if (!strcmp(name, "letter"))
    {
      char *l = strdup(findAttr(atts, "dc:title"));
      int i;
      for (i = 0; qms[i].fp; ++i)
	qms[i].letter = l;
    }
  else if (!strcmp(name, "entries"))
    {
      int i;
      for (i = 0; qms[i].fp; ++i)
	printStart(qms[i].fp, name, atts);
    }
  else
    {
      if (currqman)
	printStart(currqman->fp, name, atts);
    }
}

void
ei_eH(void *userData, const char *name)
{
  if (!strcmp(name, "letter"))
    {
      int i;
      for (i = 0; qms[i].fp; ++i)
	{
	  if (qms[i].letter_used)
	    {
	      fputs("</letter>", qms[i].fp);
	      qms[i].letter_used = 0;
	    }
	}
      free(qms[0].letter);
    }
  else if (!strcmp(name, "entries"))
    {
      int i;
      for (i = 0; qms[i].fp; ++i)
	printEnd(qms[i].fp, name);
    }
  else
    {
      if (currqman)
	printEnd(currqman->fp, name);
    }
}

void
expat_identity(const char *fname, const char *xml_id, FILE *outfp)
{
  char const *fnlist[2];
  fnlist[0] = fname;
  fnlist[1] = NULL;
  runexpatNSuD(i_list, fnlist, ei_sH, ei_eH, NULL, outfp);
  int i;
  for (i = 0; qms[i].fp; ++i)
    {
      fclose(qms[i].fp);
      if (!qms[i].ent)
	unlink(qms[i].fn);
    }
}

void
qpnfp_setup(const char *n, const char *N)
{
  static int qpnindex = 0;
  if (qpnindex == Q_MAX)
    {
      fprintf(stderr, "qpnsplitx: too many QPN split files\n");
      exit(1);
    }
  char buf[strlen(n)+strlen("01bld//articles-with-periods.xml0")];
  sprintf(buf, "01bld/%s/%s", n, "articles-with-periods.xml");
  FILE *fp = fopen(buf, "w");
  if (fp)
    {
      Q_man *qp = &qms[qpnindex++];
      qp->fp = fp;
      qp->fn = strdup(buf);
      qp->ent = 0;
      int i = 0;
      while (N[i])
	q_mans[N[i++]-'A'] = qp;
    }
  else
    {
      fprintf(stderr, "qpnsplitx: can't write %s. Stop\n", buf);
      exit(1);
    }
}

int
main(int argc, char **argv)
{
  options(argc, argv, "");
  qpnfp_setup("qpn-x-celest", "C");
  qpnfp_setup("qpn-x-divine", "D");
  qpnfp_setup("qpn-x-ethnic", "E");
  qpnfp_setup("qpn-x-lineag", "L");
  qpnfp_setup("qpn-x-months", "M");
  qpnfp_setup("qpn-x-object", "O");
  qpnfp_setup("qpn-x-people", "PR");
  qpnfp_setup("qpn-x-places", "AFGS");
  qpnfp_setup("qpn-x-temple", "T");
  qpnfp_setup("qpn-x-waters", "W");
  qpnfp_setup("qpn-x-ynames", "Y");
  qpnfp_setup("qpn-x-znames", "Z");
  runexpat_omit_rp_wrap();
  expat_identity(argv[optind], NULL, stdout);
}

int
opts(int argc, char *arg)
{
  switch (argc)
    {
    default: return 1;
    }
  return 0;
}
void help(void) {}
