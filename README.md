# Mini Honeypot System

A low-interaction honeypot that simulates SSH and FTP servers to capture
attacker behaviour, credentials, and commands. Built in C (core servers)
and Python (log analysis).

## What it does

- Listens on fake SSH (port 2222) and FTP (port 2121) servers
- Presents realistic banners to deceive attackers
- Captures IP addresses, timestamps, usernames, passwords, and commands
- Logs everything as structured JSON for analysis
- Generates threat intelligence reports via Python analyzer

## Tech stack

| Layer | Technology |
|---|---|
| Core servers | C — POSIX sockets, pthreads |
| Concurrency | pthread per connection + mutex-protected logger |
| Protocol simulation | SSH banner, FTP state machine |
| Log analysis | Python 3 — JSON parsing, Counter, timeline |

## Concepts applied

- **Network Programming (IE2102)** — TCP sockets, bind/listen/accept, protocol simulation
- **Operating Systems (IT2130)** — multithreading, mutex locks, signal handling, system calls
- **Cybersecurity (IE2092)** — attacker deception, credential harvesting, threat intelligence

## Project structure

honeypot/
├── src/
│   ├── main.c          # launches both servers as threads
│   ├── ssh_honey.c     # fake SSH server logic
│   ├── ftp_honey.c     # fake FTP server with credential trap
│   └── logger.c        # thread-safe JSON event writer
├── include/            # shared headers
├── logs/               # JSON event log (auto-created)
├── analyzer/
│   └── analyze.py      # threat intelligence report generator
└── Makefile

## Build and run

git clone https://github.com/yourusername/honeypot.git
cd honeypot
make
./honeypot

## Test it

# In a second terminal
nc localhost 2222        # probe fake SSH
ftp localhost 2121       # probe fake FTP

# View captured data
python3 analyzer/analyze.py

## Sample report output

==================================================
  HONEYPOT REPORT — 12 events
==================================================

[ Top Attacker IPs ]
  127.0.0.1          ████ 4

[ Top Credentials Tried ]
  admin:admin123         x2
  root:root              x1
  admin:password         x1

[ Event Breakdown ]
  SSH: CONNECT 2, CLIENT_VER 2, DISCONNECT 2
  FTP: CONNECT 2, CREDENTIAL 4, DISCONNECT 2

## Legal notice

This tool is for educational use only. Only deploy on systems
you own or have explicit written permission to test.

## Author

Venura Kithpura— Undergraduate, Cybersecurity
SLIIT Faculty of Computing
