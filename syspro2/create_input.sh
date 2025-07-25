#!/bin/bash

if [ ! $# -eq 2 ]
then
    echo "wrong number of argumnets"
    echo "usage: ./create_input.sh politicalParties.txt numLines"
    exit -1
fi

#create parties table
parties=( $(cat "$1") )
numLines=$2

#use this characters to make names
alfa="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
touch inputFile; rm inputFile ; touch inputFile

for (( i=0 ; i<$numLines ; i++ ));
do
    k=`expr $RANDOM % ${#parties[@]}` #select party
    partySel=${parties[$k]}
    name="" #create name
    letters=`expr $RANDOM % 5 + 3` #length has to be 3-8
    for (( j=0 ; j<${letters} ; j++));
    do
        index=`expr $RANDOM % 52 - 1`
        name+=${alfa:$index:1}
    done
    surname="" #create surname
    letters=`expr $RANDOM % 5 + 3` #length has to be 3-8
    for (( j=0 ; j<${letters} ; j++));
    do
        index=`expr $RANDOM % 52 - 1`
        surname+=${alfa:$index:1}
    done    
    echo "$name $surname $partySel" >> inputFile
done
