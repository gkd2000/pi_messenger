# Setup
- On startup, the Pi should automatically open a terminal that you can type into.
- To connect the Pi to the internet, type `nmtui` in the terminal and press enter. This opens a basic GUI program; you select options with the arrow keys and enter (we didn't write this program).
- To run the messenger program, type `messenger` in the terminal and press enter (we wrote this program).

# Background Information
- This is a small computer, a Raspberry Pi 3B+, with an LCD screen attached.
- The Pi is not very powerful, but it is powerful enough to comfortably run its minimal operating system (Rasperry Pi OS Lite).
- The specs are as follows:
  - 1GB of DDR2 RAM
  - 32GB of storage space on a micro SD card
  - a 1.4GHz quad core CPU
  - Bluetooth/Wifi support
- The Pi has very low power draw: about 2W at idle and up to 5W under heavy load.
  - If you idle the Pi for a year, you will use about 17.52 kWh of energy. If you pay $0.13/kWh for electricity, this will cost about $2.20.
  - The screen uses more power, probably around 2-3W while on. It probably costs another $2-3 per year, then.
- In principle, you can install all sorts of linux packages and run them from the terminal, but due to the size of the screen and lack of mouse, most won't be very usable. It does have all of the capabilities of a normal computer, though.
- The Pi powers the screen through a USB port, so only the Pi needs to be plugged in. The Pi has no power button, so the only way to restart it after it has been shutdown (or unexpected power loss) is to unplug it and plug it back in.

# Startup Details
- When the Pi turns on, it automatically logs into the user account (chloe-pi or luke-pi, depending on which one it is) and loads a display server (Wayland). Wayland then opens a terminal (called foot: this is why the top of the screen says "foot").
- The terminal puts you in the home directory for the chloe-pi/luke-pi user. The source code for the messenger program is in the `pi_messenger` folder in the home directory.
- After the mouse has been inactive for 100ms, the cursor is permanently hidden.
  - You can change this behavior by editing `~/.config/sway/config`, for instance if you wanted to add a mouse, or by asking Grace or Vincent.

# Programs
- You can open a basic GUI program to connect to the internet by typing `nmtui` in the terminal and pressing enter.
- You can run the messenger program we wrote by typing `messenger` in the terminal and pressing enter.
  - messenger is an "alias"; the terminal automatically replaces it with `~/pi_messenger/build/main -i tailscale0 -h <other-pi-hostname>.tail0903cc.ts.net` when you run it.
- Any other UNIX command supported by Debian can be run, e.g. `cd <newdir>` to change the directory you're in, `ls` to list the contents of the current directory, etc.
- New packages can be installed with `sudo apt install <package>`, you will have to enter the password, which is different depending on the pi.

## Messenger Program
- There is a 1024 character limit for messages. This is a few paragraphs, and the program will probably run into issues displaying the messages before they reach 1024 characters.
- If you send a message and the other Pi is not connected to the internet, the program will try to establish a connection with the other Pi for 1-3 minutes, and will appear to be frozen while this happens.
- If you wish to force quit the program for any reason, you can do Ctrl+C. If this doesn't work, either keyboard input is not getting to the OS (is the keyboard on?), or the operating system itself is frozen for some reason.
- There is a log file in the `pi_messenger` folder that you can read by typing `messengerlogs` in the terminal. It will show the start of the file, so you should type "G" (captial g) to go to the bottom to read the most recent logs. You can move with the arrow keys. To quit, type ":q" and press enter.

## How the Messenger Program Works
- These Pis have been added to a Tailscale network owned by Grace (but configurable by Vincent).
- Tailscale allows for the devices to find each other no matter where they are, so long as they are connected to the internet somehow
- It also allows Grace and Vincent to log into and modify/fix the Pis from anywhere in the world (again, so long as the Pis are connected to the internet).
- The `messenger` program has two main threads: the listening thread and the sending thread.
  - The listening thread opens a TCP network socket and tries to receive incoming connections, so long as those incoming connections are pointed to the Pi's tailscale IP.
  - The sending thread is the one that runs all of the graphics, so you can see what it does for the most part.
- When you send a message, the sending thread opens a TCP socket and tries to connect to the other Pi's listening socket. If it is able to find the other Pi, the connection is forged and the message is sent through the socket.
- When a Pi receives a message, it writes it to the screen. The previous messages are not stored anywhere, and are lost forever.
