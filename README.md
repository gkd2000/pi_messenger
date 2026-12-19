This is an application for sending and displaying messages on a raspberry pi.
```
lib - contains #defines and function signatures
|- logging.h
|- networking.h
|- graphics.h
src
|- main.c
|- logging.c
|- networking.c
  * establish connection
  * receive and send messages
  * recover from send failures / outages?
|- graphics.c
  * display messages
  * display input box for message to be sent (perhaps when space bar is pressed)
  * display past messages?
bin - on gitignore
obj - holds compilation artifacts
.gitignore
README.md
Makefile
messages.db (SQLite database)
  * Store messages sent and received
```
