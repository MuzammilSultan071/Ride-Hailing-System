#!/usr/bin/env bash
set -eu
echo "policy,workers,mix,trial,tasks,tasks_per_s,mean_us,p95_us,app_lock_us,peak_kib,duplicate_drivers,invariant_errors"
for trial in 1 2 3; do
 for mix in reads trips; do
  for workers in 1 2 4 8 16; do
   for policy in global rw fine; do
    timeout 60 ./build/bench "$policy" "$workers" "$mix" "$trial"
   done
  done
 done
done
