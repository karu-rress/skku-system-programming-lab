#!/usr/bin/env bash
# bash script for week3 assignment

# Step 1. compile and produce w3 executable
make

# Step 2. calculate and save the results
A=$1
B=$2

SUM=$((A + B))
DIFF=$((A - B))

echo $SUM > answer.txt
echo $DIFF >> answer.txt

# Step 3. run w3
./w3 $A $B > output.txt

# Step 4. check with diff command
diff answer.txt output.txt > result.txt

# Step 5. clean
make clean
