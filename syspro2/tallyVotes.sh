#!/bin/bash

#checks for starting the script
if [ ! -e inputFile ] 
then 
    echo "inputFile doesn't exist"
    exit -1
elif [ ! -r inputFile ]
then 
    echo "i have no permission to read inputFile"
    exit -2
elif [ ! $# -eq 1 ]
then 
    echo "wrong number of argumnets"
    echo "usage: ./tallyVotes.sh tallyResultsFile"
    exit -3
fi

touch my.txt ; rm my.txt ; touch my.txt
sort inputFile > my.txt
#sorting so that duplicate votes are one next to the other
exec < "my.txt"

prevN=""
prevS=""

touch $1 ; rm $1 ; touch $1

parties=()
partyVotes=()

while read line
do
    vote=( $(echo "$line") )
    if [[ "${vote[0]}" != "prevN" ]] && [[ "${vote[1]}" != "$prevS" ]]
    then
        prevN=${vote[0]}
        prevS=${vote[1]}
        index=-1
        #check if party exists
        for (( i=0 ; i<${#parties[@]} ; i++ ))
        do
            if [ "${parties[$i]}" == "${vote[2]}" ]
            then
                index=$i
                break
            fi
        done
        #if party not found
        if [ $index -eq -1 ]
        then
            parties+=("${vote[2]}")
            partyVotes+=(1)
        else #if party already has votes
            partyVotes[$index]=$((partyVotes[$index] + 1))
        fi 
    fi
done

for (( i=0 ; i<${#parties[@]} ; i++ ))
do
    echo "${parties[$i]} ${partyVotes[$i]}" >> $1
done

rm my.txt