# Chat System IPC
A multi-client chat system supporting UNIX Sockets and POSIX Message Queues.

## Compilation
Run `make` to build both versions.

## Usage
### Option 1: Sockets (Recommended)
1. Start Server: `./server_sock`
2. Start Client: `./client_sock Alice`

### Option 2: Message Queues
1. Start Server: `./server_mq`
2. Start Client: `./client_mq Bob`

## Commands
- `/msg <user> <text>` : Private message
- `/list` : List online users
- `/quit` : Exit