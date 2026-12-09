# TCP File Transfer (Wired Network)

## Aim
To transfer one text file, one audio file, one video file, and one script file from a client to a server using TCP sockets.

## Files
- `tcp_file_server.c` – receives and stores the files.
- `tcp_file_client.c` – sends the four files.

## Concepts
- TCP is connection-oriented and provides reliable, ordered byte-stream delivery.
- `socket()`, `bind()`, `listen()`, `accept()`, `connect()`, `send()`, and `recv()`.
- Files are opened in binary mode (`rb`/`wb`) so text and media bytes are preserved.
- The client sends each filename and file size before its contents.

## Algorithm

### Server
1. Create a TCP socket.
2. Bind it to port 5000 and listen for a client.
3. Accept the connection.
4. Repeat four times: receive filename length, filename, file size, and file bytes.
5. Save each file as `received_N_filename`.
6. Close the connection and server socket.

### Client
1. Read server IP and four file paths from command-line arguments.
2. Create a TCP socket and connect to port 5000.
3. For each file, send its filename length, filename, size, and contents.
4. Close the connection.

## Compile and Run
On the receiving machine:
```bash
gcc tcp_file_server.c -o tcp_file_server
./tcp_file_server
```
On the sending machine:
```bash
gcc tcp_file_client.c -o tcp_file_client
./tcp_file_client <server-ip> <text-file> <audio-file> <video-file> <script-file>
```
Example:
```bash
./tcp_file_client 192.168.1.10 notes.txt song.mp3 clip.mp4 task.py
```
Both machines must be on the same wired LAN (or have IP connectivity). Allow TCP port 5000 through the server firewall.

## Expected Output
Server:
```text
TCP file server listening on port 5000...
Received: received_1_notes.txt
Received: received_2_song.mp3
Received: received_3_clip.mp4
Received: received_4_task.py
All four files received successfully.
```
Client:
```text
Sent: notes.txt (...)
Sent: song.mp3 (...)
Sent: clip.mp4 (...)
Sent: task.py (...)
All four files sent successfully.
```

## Implementation Notes
- The order of arguments is text, audio, video, script.
- File contents are transferred as raw bytes; file extensions are not interpreted.
- The receiver prefixes saved filenames to avoid overwriting the original files.
- This is a basic lab implementation; use only trusted networks and avoid overwriting important files.
- The sample listens for one client session and then exits.

## Memory Trick
**TCP = Connect → Send metadata → Send bytes → Receive reliably.**
