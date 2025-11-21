# Testing

1. Build:
   make

2. Start server:
   ./chat_server

3. Open 1+ terminals and run clients:
   ./chat_client alice
   ./chat_client bob

4. Commands:
   - On client:
     /users
     /msg <user> <message>
     /quit
   - On server admin console (server terminal):
     /list
     /kick <user>
     /broadcast <message>
     /shutdown
     /stats

5. Check logs:
   /tmp/chat_server.log
