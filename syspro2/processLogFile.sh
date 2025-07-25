#!/bin/bash

if [ ! $# -eq 1 ]
then
    echo "wrong arguments given. Please give poll-log file" 
    exit -1
fi

if [ ! -r $1 ]
then
    echo "cant read file $1"
    exit -1
fi

file=$1

touch pollerResultsFile; rm pollerResultsFile; touch pollerResultsFile

#count votes

awk '{print $3}' $file | sort | uniq -c | awk '{print $2 " " $1}' > pollerResultsFile