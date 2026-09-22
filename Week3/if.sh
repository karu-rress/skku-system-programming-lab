#!/bin/bash

read num
if (( $num < 5 )); then
	echo "Lower than 5"
elif (( $num > 8 )); then
	echo "Greater than 8"
else
	echo "5~8"
fi
