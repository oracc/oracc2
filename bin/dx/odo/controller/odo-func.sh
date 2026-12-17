#!/bin/sh
set -a

odo_fail ()
{
    echo $*
    odo_quit
}

odo_file_lines ()
{
    if [ -s $2 ]; then
	n1=`wc -l $2`
	n2=`/bin/echo -n $n1 | cut -d' ' -f1`
	printf "\e[31m$n2 $1 errors in $2\e[0m\n"
    else
	printf "No $1 errors in $2\n"
    fi
}

odo_file_show ()
{
    [ -s $1 ] && cat $1
}

odo_log ()
{
    odo_time build completed.
    exec 1>&3
    exec 2>&4
    if [ $odo_cmd = "check" ]; then
	odo_file_show 01log/cx.log
	odo_file_show 01log/ax.log
	odo_file_show 01log/gx.log
    else
	odo_file_lines catalogue 01log/cx.log
	odo_file_lines ATF 01log/ax.log
	odo_file_lines glossary 01log/gx.log
	printf "To read the full log file type \e[31moracc log\e[0m\n"
    fi
    #    clear
    #    cat $odo_log    
}

odo_odo ()
{
    if [ "$odo_odo" != "odo" ]; then
	b=`basename $1 .sh`
	c=`/bin/echo -n $b | cut -d- -f2`
	echo $1: direct use not allowed: say "'"oracc $c"'". Stop.
	exit 1
    else
	odov $*
    fi
}

odo_quit ()
{
    echo $0: quitting because of previous error.
    odo_log
    odo_status error
    exit 1
}

odo_status ()
{
    if [ "$odo_tmpd" != "" ]; then
	if [ -d $odo_tmpd ]; then
	    odov $0 writing status $1 to $odo_tmpd/status
	    printf "$1" >$odo_tmpd/status;
	fi
    fi
}

odo_term ()
{
    odo_log
    odo_status done
    exit $?
}

odo_time() {

    if [ -r .odo_ts ]; then
	local message="$*"
	local current_ts=`$ORACC/bin/isogmt -s`
	local start_ts=`cat .odo_ts`
	
	# Calculate difference in seconds
	local elapsed=$((current_ts - start_ts))
	
	# Print human-readable date along with elapsed time
	printf "[%s] (+%ds) %s\n" "$(date '+%Y-%m-%d %H:%M:%S')" "$elapsed" "$message"
	>&4 printf "[%s] (+%ds) %s\n" "$(date '+%Y-%m-%d %H:%M:%S')" "$elapsed" "$message"
    fi
}

odo_verbose ()
{
    echo odo_verbose $*
    if [ "$odo_verb" = "" ]; then
	if [ "$2" = "-v" ]; then
       	    export odo_verb=-v
	fi
	odov $1 verbose set to $odo_verb
    fi
}

odov ()
{
    if [ "$odo_verb" = "-v" ]; then
	echo $*
    fi
}

odovv ()
{
    if [ "$odo_verb" = "-vv" ]; then
	echo $*
    fi
}
