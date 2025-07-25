# Polling project for greek elections

This projects conducts the polling of votes for elections. There is a polling Server funcitonality and a vote submitter functionality, communicating with each other via web sockets and registering votes for each party.

E.g. run

- run `make` to compile c files
- run `./poller 8080 5 20 log.txt status.txt` to start server on port 8080 with 5 worker threads and buffersize 20 . log.txt is the file that will log the votes on process, and status.txt is the file that will document the final votes count **AFTER** voting completes (when server receives interupt signal)
- run `./pollSwayer localhost 8080 inputFile.txt` in another terminal (inputFile.txt is an example input, u can generate other inputs with the .sh files, or by hand)
- stop the server and observe the results on the log.txt and status.txt files
- run `make clean` to cleanup (optional)

## Project Report & README

### Bash Scripts

| Script             | Functionality Description                                                                                          | Completed |
|-------------------|----------------------------------------------------------------------------------------------------------------------|-----------|
| `create_input.sh` | Argument check, random names, random lengths, random party selection                                                 | YES       |
| `tallyVotes.sh`   | File existence check, vote counting, support for duplicates                                                          | YES       |
| `processLogFile.sh` | File existence check, support for duplicates, correct counting                                                     | YES       |

---

### Network Server

#### Master Process

| Task                                                                                               | Completed |
|----------------------------------------------------------------------------------------------------|-----------|
| Log connections to buffer (5)                                                                      | YES       |
| Create multiple worker threads (5)                                                                 | YES       |
| Update `poll-stats` file; on `SIGINT`, update before exit (5)                                      | YES       |

#### Worker Thread

| Task                                                                                                        | Completed |
|-------------------------------------------------------------------------------------------------------------|-----------|
| Read request from buffer (5)                                                                                | YES       |
| Worker-client communication (5)                                                                             | YES       |
| Support `ALREADY VOTED` (5)                                                                                 | YES       |
| Log vote in `poll-log` file (5)                                                                             | YES       |
| Update server data structure for vote to allow later statistics reporting (5)                               | YES       |
| Synchronize vote updates by workers; otherwise penalty (-10)                                                | YES       |

#### Synchronization

| Task                                                                                              | Completed |
|---------------------------------------------------------------------------------------------------|-----------|
| Master blocks if buffer is full (5)                                                               | YES       |
| Worker waits if buffer is empty (5)                                                               | YES       |
| Synchronize vote updates; otherwise penalty (-10)                                                 | YES       |
| Conditional support for synchronization (-10)                                                     | YES       |

---

### Client

#### Client Functionality

| Task                                                                                          | Completed |
|-----------------------------------------------------------------------------------------------|-----------|
| Basic multithreaded client implementation (single-threaded -10) (10)                          | YES       |
| Client-server communication (10)                                                              | YES       |
| Client - worker thread communication (10)                                                     | YES       |

---

## Server Program Components

The server consists of:

- Source files: `poller.c`, `hash.c`, `votes.c`, `buffer.c`
- Client file: `pollSwayer.c`

Compilation:  
All files compile with the command `make`.  
Alternatively, use `make poller` or `make pollSwayer`.

---

### File Descriptions

#### `buffer.c`

Implements a circular buffer to store sockets waiting for service.

Functions:

- `bfInit` → Initializes buffer  
- `bfAdd` → Adds an `int` to buffer  
- `bfGet` → Retrieves first `int` in order from buffer  
- `bfDestroy` → Frees memory used by buffer  
- `bfFull` / `bfEmpty` → Check if buffer is full/empty  

#### `hash.c`

Implements a hash table storing names of people who voted.

Functions:

- `hashInit` → Initializes hash table  
- `hashAddIfNew` → Adds name if not present; otherwise notifies server of duplicate  
- `hashDestroy` → Frees memory used by hash table  

#### `votes.c`

Implements vote-counting hash table.

Functions:

- `voteInit` → Initializes table  
- `voteAddOrCount` → Increments vote count or adds party with 1 vote  
- `votePrintAndDestroy` → Prints and frees memory (used for `poll-stats`)  

#### `poller.c`

Implements the main server logic.

- Initializes mutexes, condition variables, and `stop` flag for SIGINT  
- Signal handler (main thread only): sets stop flag, signals waiting threads  
- Main function:
  - Initializes variables and structures
  - Validates arguments
  - Opens listening socket
  - Creates `numOfThreads` worker threads
  - Opens `log-file` and `stats-file`
  - Main loop:
    - Waits for connections
    - Adds new sockets to buffer
    - Signals threads if buffer was previously empty
  - On `Ctrl+C` (SIGINT):
    - Exits loop
    - Joins worker threads
    - Writes results
    - Frees memory and closes descriptors

#### `thread_child`

Function executed by worker threads:

- Blocks SIGINT  
- In loop:
  - Waits and retrieves socket from buffer  
  - Notifies main thread if buffer was full  
  - Calls `child_server` to handle vote  
  - Exits loop on `SIGINT` and uses `pthread_exit` (or `return (void*) 0` to avoid Valgrind memory issues)

#### `child_server`

Handles message exchange:

- Sends “Send name”  
- Receives voter's name and surname  
- Validates and checks name in hash:
  - If exists: sends `ALREADY VOTED` and closes connection  
  - If not: saves, reads vote, updates vote hash  
- Sends confirmation, logs vote, and closes socket

#### `pollSwayer.c`

Implements multithreaded client:

- Validates arguments and opens `inputFile`  
- Initializes communication structs, thread list, and input lines  
- For each line in file:
  - Creates thread to send vote  
- Main thread joins all threads and frees memory  

#### `thread_client`

- Takes input line (vote)  
- Connects to server  
- Exchanges messages, verifies responses  
- If receives `ALREADY VOTED`, stops  
- Closes socket and exits thread

---

### Scripts

Scripts implement the functionality described in the spec.

- `create_input.sh` creates `inputFile` (without `.txt`)  
- `processLogFile.sh` generates `pollerResultsFile` (without `.txt`)  
- `compare.sh`: extra script that compares two files after sorting to check if `stats.txt` (from `poller`) matches `tallyResults` or `pollerResults` (from scripts)
