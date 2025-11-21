#!/bin/bash
# Start server in background
pkill chat_server 2>/dev/null || true
./chat_server &
echo "Server started with PID $!"
sleep 1
tail -n 20 /tmp/chat_server.log || true
