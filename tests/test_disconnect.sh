#!/bin/bash
# Start a client and kill it forcibly
./chat_client tempuser &
PID=$!
sleep 2
kill -9 $PID
echo "Killed client $PID"
sleep 2
tail -n 50 /tmp/chat_server.log
