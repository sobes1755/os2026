#!/usr/bin/env bash

SIGRTMIN=34
SIGRTINT1=77
SIGRTINT2=88
SIGKILL=9

./signalfd $SIGRTMIN &
PID=$!
sleep 1
./killqueue $PID $SIGRTMIN $SIGRTINT1
sleep 1
./killqueue $PID $SIGRTMIN $SIGRTINT2
sleep 1
./killqueue $PID $SIGKILL
sleep 1
