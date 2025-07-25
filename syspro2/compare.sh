#!/bin/bash

#script to compare ressults from poller and script

if [ ! $# -eq 2 ]
then
	echo "please give 2 files to compare"
	exit
fi

touch my1.txt; rm my1.txt; touch my1.txt
touch my2.txt; rm my2.txt; touch my2.txt

sort $1 > my1.txt
sort $2 > my2.txt
diff my1.txt my2.txt

rm my?.txt
