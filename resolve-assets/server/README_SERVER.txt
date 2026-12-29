RESOLVE - dedicated server
==========================
(Portugues: LEIAME_SERVIDOR.txt)

What this is: a server that stays open all day, reopens by itself after a
crash, renews itself once a day while empty, keeps copies of accounts and
settings, and updates with one command.


1. ON A VPS (24 hours a day, recommended)
-----------------------------------------
You need: a VPS with Ubuntu 24.04 (or 22.04, or Debian 12), an x86_64
processor, 1 GB of memory and 5 GB free. Pick a city near the players: ping
matters a lot in a mod about timing.

a) Enter the VPS from your PC's terminal (the Windows cmd works):
     ssh root@VPS_IP
b) Paste this, changing the version if there is a newer one:
     apt-get update && apt-get install -y curl unzip
     curl -LO https://github.com/brunomaciel-arch/resolve/releases/download/v1.3.5/RESOLVE-1.3.5.zip
     unzip RESOLVE-1.3.5.zip
     cd RESOLVE-1.3.5/server
     sh install_server.sh
c) It asks for the four files of YOUR game (assets0 to assets3.pk3) and shows
   the command that sends them. Send them and run  sh install_server.sh  again.
d) At the end you get the address and the owner code (see part 3).

Some providers have a firewall on their website: open port 29070, UDP.


2. ON YOUR WINDOWS PC
---------------------
a) Into the GameData folder, with OpenJK (openjkded.x86_64.exe comes in its
   zip) and the resolve folder, copy everything from this "server" folder.
b) Open start_server.bat. The owner code shows up in the window.
c) People on the same network can already join. For the internet, forward port
   29070, UDP, to this PC on your router.
Closing the window closes the server. Part 4 applies here too: it all lives in
data\.

On your own Linux PC it is alike: sh start_server.sh.


3. YOUR OWNER ACCOUNT, AND EVERYONE ELSE'S
------------------------------------------
The first time, the server shows a code that works only once (also in
data/resolve/rs_owner_code.txt). In the game, open the console and type:

     /connect SERVER_IP:29070
     /rs_code CODE account password

That is it: you are the owner. The game remembers and logs in by itself from
then on. In the menu: Esc > Server. Invite others in the menu (Server >
Players or Accounts) or by command:

     /rs_admin invite player mod         someone on the server (mod, admin, owner)
     /rs_admin code admin                a code to send to someone who is not
     /rs_admin accounts                  every account
     /rs_admin level account mod         changes the level
     /rs_admin remove account            takes the access away
     /rs_admin                           the list of every command

  mod     warns, mutes, freezes, kicks, forbids duels
  admin   also bans, changes map and mode, adds bots, turns invincible or invisible
  owner   also edits the combat rules and looks after the accounts

The code expired, got lost or was already used? Type in the SERVER WINDOW (the
one start_server opened), with no slash:

     rs_admin code owner                 another owner code, right away
     rs_admin code admin                 or admin, or mod
     rs_admin reset account              for someone who forgot the password
     rs_admin accounts                   the accounts that exist

On a VPS the window is a file:  echo 'rs_admin code owner' > data/console  and
see the answer with  journalctl -u resolve-server -n 5
Invites last 7 days (rs_codeDays; 0 = until used). The first owner's code does
not expire and stays the same if the server reopens.


4. THE FILES (data folder)
--------------------------
  server.conf                     port, slots, first map, renewal hour
  resolve/server.cfg              name, password, match time
  resolve/rs_rotation.txt         map rotation, by number of people
  resolve/rs_accounts.txt         accounts (no passwords: only a one-way digest)
  resolve/rs_penalties.txt        banned, muted, no duels
  resolve/rs_reports.txt          player reports
  resolve/rs_admin.log            everything the staff did
  backup/                         one copy a day, the last 14

After changing server.conf or server.cfg, reopen the server. The rotation
counts at once. Resolve rules are better changed in the game: F7, with the
owner account.


5. DAY TO DAY ON THE VPS
------------------------
  journalctl -fu resolve-server              the server's window
  systemctl restart resolve-server           reopen (stop closes, start opens)
  cd /home/jka/server
  sh update_server.sh                        update Resolve
  sh update_server.sh openjk                 update OpenJK
  echo 'status' > data/console               a command in the window

Players need the SAME Resolve version as the server: tell them before you
update. Extra maps (.pk3) go in base/, and players need them too.
