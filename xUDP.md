# UDP File Transfer (Script, Text, Audio and Video)

## Aim
To transfer one script file, one text file, one audio file, and one video file from a client to a server using UDP sockets.

## Files
- `udp_file_server.c` – receives the four files.
- `udp_file_client.c` – sends the four files.

## Concepts
- UDP is connectionless and sends independent datagrams.
- UDP does not guarantee delivery or ordering, so this program adds a simple stop-and-wait acknowledgement mechanism.
- Each data packet contains a packet type, sequence number, and file data.
- Files are opened in binary mode (`rb`/`wb`) to preserve all file types.

## Algorithm

### Server
1. Create a UDP socket and bind it to port 5001.
2. Receive the filename packet for each file and acknowledge it.
3. Create the destination file.
4. Receive data packets in sequence-number order.
5. Write each new packet to the file and acknowledge it; acknowledge duplicate packets again.
6. Receive the end packet, acknowledge it, and continue until four files are received.

### Client
1. Create a UDP socket and enter the server IP address.
2. For each of the four input files, send its filename and wait for acknowledgement.
3. Read the file in 1024-byte blocks.
4. Send each block with a sequence number and wait for its acknowledgement; retry on timeout.
5. Send an end packet and wait for its acknowledgement.

## Compile and Run
On the receiving machine:
```bash
gcc udp_file_server.c -o udp_file_server
./udp_file_server
```
On the sending machine:
```bash
gcc udp_file_client.c -o udp_file_client
./udp_file_client <server-ip> <script-file> <text-file> <audio-file> <video-file>
```
Example:
```bash
./udp_file_client 192.168.1.10 program.py notes.txt song.mp3 clip.mp4
```
Both machines must have IP connectivity. Allow UDP port 5001 through the server firewall.

## Expected Output
Server:
```text
UDP file server listening on port 5001...
Received: udp_received_1_program.py
Received: udp_received_2_notes.txt
Received: udp_received_3_song.mp3
Received: udp_received_4_clip.mp4
All four files received.
```

## Implementation Notes
- This program transfers exactly one file of each type per client run.
- Argument order is script, text, audio, video.
- The stop-and-wait ACK/retry logic improves reliability but does not make UDP inherently reliable. A lost ACK can cause a retransmission; duplicate sequence numbers are not written twice.
- For a real network protocol, add transfer IDs, peer validation, file-size limits, timeouts for receiver waits, checksums, and stronger error handling. The lab program is intended for a controlled network.
- The UDP implementation uses a simple educational packet format, not a standardized file-transfer protocol.

## Memory Trick
**UDP = Datagram + Sequence number + ACK + Retry.**
