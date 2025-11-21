#!/bin/bash
# start three clients (interactive simulation using here-strings)
./chat_client alice &
sleep 0.2
./chat_client bob &
sleep 0.2
./chat_client charlie &
sleep 0.2
echo "Started 3 clients (alice,bob,charlie). Use terminal to interact."
