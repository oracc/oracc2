#!/bin/sh
echo '<list>'
while read line ; do echo "<item>$line</item>" ; done
echo '</list>'
