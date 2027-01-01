#include <oraccsys.h>

const char *logfile;
Hash *files = NULL;

int
main(int argc, char * const *argv)
{
  options(argc, argv, "l:");
  if (!logfile)
    {
      fprintf(stderr, "gxforms: must give log file with -l arg\n");
      exit(1);
    }
  FILE *lfp = fopen(logfile, "r");
  if (!lfp)
    {
      fprintf(stderr, "gxforms: failed to open log file %s\n", logfile);
      exit(1);
    }

  files = hash_create(1);
  unsigned char *lp;
  while ((lp = loadoneline(lfp, NULL)))
    {
      unsigned char *colon = (ucp)strchr((ccp)lp, ':');
      if (colon)
	{
	  unsigned char *file = lp;
	  *colon++ = '\0';
	  if (isdigit(*colon))
	    {
	      unsigned char *line = colon++;
	      while (*colon && isdigit(*colon))
		++colon;
	      if (':' == *colon)
		{
		  *colon = '\0';
		  fprintf(stdout, "gxforms: file=%s; line=%s\n", file, line);
		}
	    }
	  file = lp;
	  
	}
    }
}

int opts(int och, const char *oarg)
{
  switch (och)
    {
    case 'l':
      logfile = oarg;
      break;
    default:
      return 1;
    }
  return 0;
}

void help(void){}
