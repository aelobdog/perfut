#!/bin/bash

usage() {
   echo "$0 [OPTIONS] -- <ARGS>"
   echo ""
   echo "OPTIONS:"
   echo "   -s, --stat          use perf stat"
   echo "   -r, --record        use perf record"
   echo ""
   echo "ARGS:"
   echo "   any perf options are valid args"
   echo "   the program that is being profiled has to be an arg"
   echo ""
   echo "NOTES:"
   echo "   In case of conflict between 'record' and 'stat',"
   echo "   'stat' is given preference."
   exit 1
}

STAT=0
RECORD=0
VALID=0

if [ $# -le 1 ]; then
    usage
fi

while [ "$#" -gt 0 ]; do
    case "$1" in
        -s|--stat)
            STAT=1
            shift
            ;;
        -r|--record)
            RECORD=1
            shift
            ;;
        --)
            shift
            VALID=1
            break
            ;;
        *)
            echo "Unknown parameter passed: $1"
            exit 1
            ;;
    esac
done

STAT=${STAT:-1}
RECORD=${RECORD:-0}

# prefer perf stat over perf record if both are enabled
if [ $STAT = 1 ]; then
    RECORD=0
    COMMAND=stat
elif [ $RECORD = 1 ]; then
    COMMAND=record
fi

if [ $VALID = 0 ]; then
    usage
fi

# name of the FIFOs
FIFO_PREFIX="perfut_fd"

# remove dangling files if any
rm -rf ${FIFO_PREFIX}.*

# create two fifos
mkfifo ${FIFO_PREFIX}.control
mkfifo ${FIFO_PREFIX}.acknowledge

# associate file descriptors
exec {perf_control_fd}<>${FIFO_PREFIX}.control
exec {perf_acknowledge_fd}<>${FIFO_PREFIX}.acknowledge

# set env vars for application
export PERF_CTL_FD=${perf_control_fd}
export PERF_ACK_FD=${perf_acknowledge_fd}

PERF=${PERF:-perf}

$PERF $COMMAND --control fd:${perf_control_fd},${perf_acknowledge_fd} $@

