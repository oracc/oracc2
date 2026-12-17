#include <oraccsys.h>

#define _MAX_LINE 2048
static char *line, linebuf[_MAX_LINE];

const char *prefix;
int print_qids = 0;
int r_access = 0;
int verbose = 0;

int
main(int argc, char**argv)
{
  options(argc, argv, "p:qr");
  setvbuf(stdout, NULL, _IONBF, 0);
  if (argv[optind+1])
    {
      puts(expand(NULL,argv[optind+1],argv[optind]));
    }
  else if (!argv[optind])
    {
      fprintf(stderr,"pqxpand: give extension as first argument, optional QID as second\n");
      exit(1);
    }
  else
    {
      while ((line = fgets(linebuf,_MAX_LINE,stdin)))
	{
	  if (line[strlen(line)-1] == '\n' || feof(stdin))
	    {
	      if ('\n' == line[strlen(line)-1])
		line[strlen(line)-1] = '\0';
	      if (strchr(line, ':'))
		{
		  char *at = strchr(line, '@');
		  if (at)
		    *at = '\0';
		  const char *fn = expand(NULL,line,argv[optind]);
		  if (verbose)
		    fprintf(stderr, "pqxpand: %s\n", fn);
		  if (!r_access || !access(fn, R_OK))
		    {
		      if (prefix)
			printf("%s ", prefix);
		      if (print_qids)
			printf("%s\n", line);
		      else
			puts(fn);
		    }
		}
	      else
		fprintf(stderr,"pqxpand only works on qualified IDs, ignoring %s\n", line);
	    }
	  else
	    {
	      fprintf(stderr,"pqxpand: input line too long\n");
	      exit(1);
	    }
	}
    }
  return 0;
}

const char *prog = "pqxpand";
int major_version = 1, minor_version = 0;
const char *usage_string = "pqxpand EXTENSION";
void help (void) { }
int
opts(int arg,const char*str)
{
  switch (arg)
    {
    case 'p':
      prefix = strdup(str);
      break;
    case 'q':
      print_qids = 1;
      break;
    case 'r':
      r_access = 1;
      break;
    default:
      return 1;
    }
  return 0;
}
