#!/bin/bash
# Spawn 30 background clients that auto-quit after sending a message
for i in $(seq 1 30); do
  ( printf "user%02d\nhello from user%02d\n/quit\n" "$i" "$i" | ./chat_client ) &
  sleep 0.05
done
wait
echo "Stress test finished."
