# DSSS (Direct Sequence Spread Spectrum) Client--Server Program in C

This README explains the two uploaded programs:

-   `dsss_client.c` --- accepts a binary string, spreads each bit using
    an 11-bit PN code, assigns a frequency band, and sends each packet
    to the server using UDP.
-   `dsss_server.c` --- receives the packets, applies the PN code again
    to despread each chunk, and reconstructs the original binary string.

Both programs use UDP port `9999` and the PN code `11010010111`.

------------------------------------------------------------------------

## 1. Understand the program quickly

The main idea is to make each original data bit longer using a PN
(Pseudo-Noise) code.

1.  The client reads a binary string, such as `101`.
2.  It takes one bit at a time.
3.  It repeats that bit across 11 positions and XORs those positions
    with the PN code.
4.  It converts the resulting 11-bit chunk to a decimal number and uses
    that number to choose one of eight frequency bands.
5.  It sends the sequence number, frequency, and spread chunk to the
    server.
6.  The server receives the chunks and XORs each chunk with the same PN
    code again.
7.  The first recovered bit from each chunk is appended to reconstruct
    the original data.

**Remember:** Client = repeat bit + XOR with PN + send. Server =
receive + XOR again + rebuild.

## 2. Overall communication flow

``` text
                  DSSS CLIENT                         DSSS SERVER
             ---------------------                ---------------------
             Read binary input
             For each input bit:
               Repeat bit 11 times
               XOR with PN code
               Convert chunk to value
               Select frequency band
               Send packet          -------------------->
                                                    Receive packet
                                                    Store by sequence no.
                                                    When END arrives:
                                                      XOR each chunk with PN
                                                      Take recovered bit
                                                      Rebuild original string
             Send END marker        -------------------->
                                                    Print recovered data
                                                    Close socket
             Close socket
```

## 3. Important concepts

  -----------------------------------------------------------------------
  Term                                Simple meaning
  ----------------------------------- -----------------------------------
  DSSS                                Direct Sequence Spread Spectrum;
                                      data is spread using a faster code
                                      sequence.

  PN code                             Pseudo-Noise code; a bit sequence
                                      used to spread and recover the
                                      data.

  XOR                                 A bitwise operation that gives 1
                                      when its two input bits differ, and
                                      0 when they are the same.

  Spreading                           Combining each data bit with the PN
                                      sequence to produce a longer bit
                                      chunk.

  Despreading                         Applying the same PN sequence again
                                      to recover the original bit.

  UDP                                 Connectionless protocol used to
                                      send packets between client and
                                      server.

  Sequence number                     Identifies the position of a packet
                                      in the original data.

  Frequency band                      One of the frequency values
                                      selected by the client for a
                                      packet.

  END marker                          Special packet value used to tell
                                      the server that no more data
                                      packets are coming.
  -----------------------------------------------------------------------

### XOR rule to remember

  A   B   A XOR B
  --- --- ---------
  0   0   0
  0   1   1
  1   0   1
  1   1   0

**Important property:** XORing a value with the same PN bit twice
restores the original value:

\[ (b `\oplus `{=tex}p) `\oplus `{=tex}p = b \]

That is why the server can recover the original bit by XORing the
received chunk with the same PN code again.

------------------------------------------------------------------------

# Part A --- DSSS Client (`dsss_client.c`)

## 4. Aim

To read a binary string, spread each bit using an 11-bit PN code, assign
a frequency band to each spread chunk, and send the packets to the UDP
server.

## 5. Client algorithm

1.  Start the program.
2.  Read a binary string from the user.
3.  Find the number of bits using `strlen()`.
4.  Create a UDP socket.
5.  Set the server's IPv4 address to `127.0.0.1` and port to `9999`.
6.  Display the PN code.
7.  For every bit in the input string:
    -   Create a packet and store the bit's sequence number.
    -   Repeat the bit through the 11 PN positions and XOR it with the
        PN code using `spreadBit()`.
    -   Convert the 11-bit spread chunk to a decimal value using
        `chunkToValue()`.
    -   Select a frequency using `freqBands[value % 8]`.
    -   Send the packet to the server using `sendto()`.
    -   Display the packet details and pause for half a second.
8.  After all bits are sent, send a special packet with sequence number
    `END` (`-1`).
9.  Close the socket.
10. End the program.

### Client algorithm memory trick

**R -- C -- A -- S -- F -- P -- E -- C**

-   **R**ead input
-   **C**reate socket
-   **A**ddress setup
-   **S**pread each bit
-   **F**ind frequency band
-   **P**acket send
-   **E**ND marker
-   **C**lose

Remember: **Read, Create, Address, Spread, Frequency, Packet, END,
Close.**

## 6. Client code explained

### 6.1 Header files and constants

``` c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9999
#define END -1
#define PN_LEN 11

const char *PN_CODE = "11010010111";

int freqBands[8] = {200, 300, 400, 500, 600, 700, 800, 900};
```

-   `stdio.h` --- provides `printf()` and `scanf()`.
-   `stdlib.h` --- general utility functions.
-   `string.h` --- provides `strlen()`.
-   `unistd.h` --- provides `close()` and `usleep()`.
-   `arpa/inet.h` --- provides IPv4 address conversion functions such as
    `inet_pton()`.
-   `sys/socket.h` --- provides socket functions such as `socket()` and
    `sendto()`.
-   `PORT` --- server port number, `9999`.
-   `END` --- special sequence number `-1` used to mark the end of
    transmission.
-   `PN_LEN` --- PN code length, 11 bits.
-   `PN_CODE` --- the fixed spreading code `11010010111`.
-   `freqBands` --- the eight available frequency values.

### 6.2 Packet structure

``` c
typedef struct {
    int seqNo;
    int frequency;
    char data[PN_LEN + 1];
} Packet;
```

This structure groups all information sent for one input bit:

-   `seqNo` --- position of the original bit, starting from 0.
-   `frequency` --- selected frequency value.
-   `data` --- 11-bit spread chunk plus one character for the string
    terminator `\0`.

**Memory tip:** Every packet carries three things: **sequence number,
frequency, data**.

### 6.3 `spreadBit()` function

``` c
void spreadBit(char bit, char *out) {
    for (int i = 0; i < PN_LEN; i++) {
        int b = bit - '0';
        int n = PN_CODE[i] - '0';
        out[i] = (b ^ n) + '0';
    }
    out[PN_LEN] = '\0';
}
```

**Purpose:** Convert one original bit into an 11-bit spread chunk.

-   `bit` --- original input character, either `'0'` or `'1'`.
-   `out` --- array where the spread result is stored.
-   The loop runs 11 times, once for each PN code position.
-   `bit - '0'` converts the character `'0'` or `'1'` into integer 0 or
    1.
-   `PN_CODE[i] - '0'` converts the current PN character into integer 0
    or 1.
-   `b ^ n` performs XOR.
-   `+ '0'` converts the result back into character `'0'` or `'1'`.
-   `out[PN_LEN] = '\0'` ends the result as a C string.

**Example for input bit `1`:**

PN code:

``` text
11010010111
```

Repeat input bit `1` eleven times:

``` text
11111111111
```

XOR:

``` text
  11111111111
^ 11010010111
  -----------
  00101101000
```

So the spread chunk for bit `1` is:

``` text
00101101000
```

For input bit `0`, repeating the bit gives `00000000000`; XOR with the
PN code gives the PN code itself.

### 6.4 `chunkToValue()` function

``` c
int chunkToValue(const char *chunk) {
    int value = 0;
    for (int i = 0; i < PN_LEN; i++)
        value = value * 2 + (chunk[i] - '0');
    return value;
}
```

**Purpose:** Convert the 11-bit binary string into its decimal value.

The formula used for each bit is:

\[ value = value `\times 2`{=tex} + currentBit \]

For example, for `00101101000`:

\[ 00101101000_2 = 360\_{10} \]

The function returns the decimal value. The client uses it only to
select a frequency band.

### 6.5 Read input

``` c
char bits[100];
printf("Enter binary string: ");
scanf("%s", bits);

int numBits = strlen(bits);
```

-   `bits` stores the binary string entered by the user.
-   `scanf("%s", bits)` reads the input string.
-   `strlen(bits)` calculates the number of characters, stored in
    `numBits`.

The program expects the user to enter a binary string containing `0` and
`1`.

### 6.6 Create and configure the UDP socket

``` c
int sock = socket(AF_INET, SOCK_DGRAM, 0);

struct sockaddr_in server = {0};
server.sin_family = AF_INET;
server.sin_port = htons(PORT);
inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
```

-   `socket(AF_INET, SOCK_DGRAM, 0)` creates an IPv4 UDP socket.
-   `struct sockaddr_in server = {0}` creates and zero-initializes the
    server address structure.
-   `sin_family = AF_INET` selects IPv4.
-   `htons(PORT)` converts port 9999 to network byte order.
-   `inet_pton()` converts `127.0.0.1` into binary IPv4 form.
-   `127.0.0.1` is the loopback address, meaning the same computer.

### 6.7 Display the PN code

``` c
printf("Using PN code: %s\n\n", PN_CODE);
```

Displays the PN code used to spread each input bit.

### 6.8 Spread each bit, choose a frequency, and send

``` c
for (int i = 0; i < numBits; i++) {
    Packet p;
    p.seqNo = i;

    spreadBit(bits[i], p.data);

    int value = chunkToValue(p.data);
    p.frequency = freqBands[value % 8];

    sendto(sock, &p, sizeof(p), 0,
           (struct sockaddr*)&server, sizeof(server));

    printf("Packet %d | Bit: %c | Spread: %s | Freq: %d Hz\n",
           i+1, bits[i], p.data, p.frequency);
    usleep(500000);
}
```

This is the main part of the client.

-   The loop processes every input bit separately.
-   `Packet p` creates a packet for the current bit.
-   `p.seqNo = i` stores the bit's zero-based position.
-   `spreadBit(bits[i], p.data)` creates the 11-bit spread data.
-   `chunkToValue(p.data)` converts the spread chunk to a decimal value.
-   `value % 8` produces an index from 0 to 7.
-   `freqBands[value % 8]` selects one of the eight frequency values.
-   `sendto()` sends the entire `Packet` structure to the server.
-   `printf()` displays the packet information.
-   `usleep(500000)` pauses for 500,000 microseconds, which is half a
    second.

**Important:** In this program, the frequency is calculated and included
as packet metadata. The code does not actually tune a radio or transmit
at that physical frequency.

### 6.9 Send the END marker

``` c
Packet end = {END, 0, ""};
sendto(sock, &end, sizeof(end), 0,
       (struct sockaddr*)&server, sizeof(server));
```

After all data packets have been sent:

-   `end` creates a special packet.
-   Its `seqNo` is set to `-1`.
-   The server checks for this value to know that transmission is
    finished.
-   The packet is sent to the server.

### 6.10 Close the client socket

``` c
close(sock);
return 0;
```

Closes the UDP socket and ends the program.

------------------------------------------------------------------------

# Part B --- DSSS Server (`dsss_server.c`)

## 7. Aim

To receive the spread data packets from the UDP client, despread each
11-bit chunk using the same PN code, and reconstruct the original binary
string.

## 8. Server algorithm

1.  Start the program.
2.  Create a UDP socket.
3.  Set the server address to IPv4, any local interface, and port
    `9999`.
4.  Bind the socket to the server address.
5.  Display that the server is listening and show the PN code.
6.  Create an array to store received spread chunks and initialize the
    packet count.
7.  Repeatedly receive a packet using `recvfrom()`.
8.  If the packet sequence number is `END` (`-1`), stop receiving.
9.  Otherwise:
    -   Display the packet's sequence number, frequency, and spread
        chunk.
    -   Store the chunk at the array position given by its sequence
        number.
    -   Update the count to the highest sequence number received plus
        one.
10. After receiving the END marker, process the stored chunks in
    sequence order.
11. Despread each chunk using `despreadBit()`.
12. Append each recovered bit to the original data string.
13. Display the recovered binary string.
14. Close the socket and end the program.

### Server algorithm memory trick

**C -- A -- B -- R -- S -- D -- J -- C**

-   **C**reate socket
-   **A**ddress setup
-   **B**ind
-   **R**eceive packets
-   **S**tore chunks
-   **D**espread
-   **J**oin recovered bits
-   **C**lose

Remember: **Create, Address, Bind, Receive, Store, Despread, Join,
Close.**

## 9. Server code explained

### 9.1 Header files and constants

``` c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9999
#define END -1
#define PN_LEN 11

const char *PN_CODE = "11010010111";

int freqBands[8] = {200, 300, 400, 500, 600, 700, 800, 900};
```

The header files provide input/output, string handling, socket
operations, and system functions.

The constants have the same meaning as in the client:

-   `PORT` --- port 9999.
-   `END` --- special sequence number -1.
-   `PN_LEN` --- PN code length of 11.
-   `PN_CODE` --- same PN code used by the client.
-   `freqBands` --- frequency values listed in the server source. The
    server prints the received frequency; it does not use this array to
    recover the data.

### 9.2 Packet structure

``` c
typedef struct {
    int seqNo;
    int frequency;
    char data[PN_LEN + 1];
} Packet;
```

The server uses the same packet layout as the client so it can interpret
the received packet fields:

-   `seqNo` --- original bit's position.
-   `frequency` --- frequency value selected by the client.
-   `data` --- received 11-bit spread chunk as a string.

### 9.3 `despreadBit()` function

``` c
char despreadBit(const char *chunk) {
    char result[PN_LEN + 1];
    for (int i = 0; i < PN_LEN; i++) {
        int c = chunk[i] - '0';
        int n = PN_CODE[i] - '0';
        result[i] = (c ^ n) + '0';
    }
    result[PN_LEN] = '\0';
    return result[0];
}
```

**Purpose:** Recover the original data bit from an 11-bit spread chunk.

-   `chunk` --- received 11-bit spread data.
-   `result` --- temporary array for the XOR result.
-   The loop runs over all 11 positions.
-   `chunk[i] - '0'` converts the received character to integer 0 or 1.
-   `PN_CODE[i] - '0'` converts the matching PN character to integer 0
    or 1.
-   `c ^ n` XORs the received bit with the PN bit.
-   `+ '0'` converts the result back into a character.
-   `result[PN_LEN] = '\0'` terminates the string.
-   `return result[0]` returns the first recovered character.

Why is returning only the first character enough? The client created the
spread chunk by repeating the same original bit in all 11 positions
before XOR. XORing with the PN code again restores that same bit in
every position. Therefore, the first position represents the recovered
bit.

### 9.4 Create and configure the UDP server socket

``` c
int sock = socket(AF_INET, SOCK_DGRAM, 0);

struct sockaddr_in addr = {0};
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = INADDR_ANY;
addr.sin_port = htons(PORT);
bind(sock, (struct sockaddr*)&addr, sizeof(addr));
```

-   `socket()` creates an IPv4 UDP socket.
-   `addr = {0}` initializes the address structure.
-   `AF_INET` selects IPv4.
-   `INADDR_ANY` allows the socket to receive on any local IPv4
    interface.
-   `htons(PORT)` converts port 9999 into network byte order.
-   `bind()` assigns the local address and port to the socket.

### 9.5 Display server status

``` c
printf("Server listening on port %d...\n", PORT);
printf("Using PN code: %s\n\n", PN_CODE);
```

Displays the port on which the server is listening and the PN code used
for despreading.

### 9.6 Create storage for chunks

``` c
char chunks[100][PN_LEN + 1];
int count = 0;
```

-   `chunks` can store up to 100 spread chunks.
-   Each chunk has space for 11 bits and the terminating null character.
-   `count` tracks the number of positions covered by the received
    sequence numbers.

The sequence number is important because it tells the server where each
chunk belongs in the original data.

### 9.7 Receive packets in a loop

``` c
Packet p;
while (1) {
    recvfrom(sock, &p, sizeof(p), 0, NULL, NULL);
    if (p.seqNo == END) break;

    printf("Received | Seq: %d | Freq: %d Hz | Chunk: %s\n",
           p.seqNo, p.frequency, p.data);

    strcpy(chunks[p.seqNo], p.data);
    if (p.seqNo + 1 > count) count = p.seqNo + 1;
}
```

-   `Packet p` creates a variable for the incoming packet.
-   `while (1)` repeats continuously.
-   `recvfrom()` receives a packet into `p`.
-   `NULL, NULL` means the server does not request the sender's address.
-   `if (p.seqNo == END)` checks whether the special end packet has
    arrived. If yes, the loop stops.
-   `printf()` displays the received packet details.
-   `strcpy(chunks[p.seqNo], p.data)` stores the spread chunk at its
    sequence number's position.
-   `if (p.seqNo + 1 > count)` updates the count when a higher sequence
    number is received.

**Why store by sequence number?** It lets the server reconstruct the
bits in their original indexed order rather than simply relying on the
order in which packets were received.

### 9.8 Despread and rebuild the original data

``` c
char original[100] = "";
for (int i = 0; i < count; i++) {
    char bit = despreadBit(chunks[i]);
    strncat(original, &bit, 1);
}
```

-   `original` starts as an empty string.
-   The loop visits stored chunks from index 0 up to `count - 1`.
-   `despreadBit(chunks[i])` recovers one original bit.
-   `strncat(original, &bit, 1)` appends that one character to the
    reconstructed string.

### 9.9 Display recovered data

``` c
printf("\nRecovered data: %s\n", original);
```

Displays the reconstructed binary string.

### 9.10 Close the server socket

``` c
close(sock);
return 0;
```

Closes the socket and ends the server program.

------------------------------------------------------------------------

# Part C --- Dry Run

## 10. Example with input `101`

The PN code is:

``` text
11010010111
```

The client processes each input bit separately.

### Bit 1: input `1`

Repeat the bit 11 times:

``` text
11111111111
```

XOR with PN code:

``` text
  11111111111
^ 11010010111
  -----------
  00101101000
```

Spread chunk:

``` text
00101101000
```

Decimal value:

\[ 00101101000_2 = 360 \]

Frequency index:

\[ 360 `\bmod 8`{=tex} = 0 \]

Frequency:

``` text
freqBands[0] = 200 Hz
```

### Bit 2: input `0`

Repeat the bit 11 times:

``` text
00000000000
```

XOR with PN code:

``` text
  00000000000
^ 11010010111
  -----------
  11010010111
```

Spread chunk:

``` text
11010010111
```

Decimal value:

\[ 11010010111_2 = 1687 \]

Frequency index:

\[ 1687 `\bmod 8`{=tex} = 7 \]

Frequency:

``` text
freqBands[7] = 900 Hz
```

### Bit 3: input `1`

It produces the same spread chunk and frequency as Bit 1:

``` text
Spread: 00101101000
Frequency: 200 Hz
```

### What the server does

For each received chunk, it XORs the chunk with the PN code again.

For the first chunk:

``` text
  00101101000
^ 11010010111
  -----------
  11111111111
```

The recovered bit is `1`.

For the second chunk:

``` text
  11010010111
^ 11010010111
  -----------
  00000000000
```

The recovered bit is `0`.

For the third chunk, the recovered bit is `1`.

The server joins the bits:

``` text
101
```

### Expected client output

For input `101`, the client output is approximately:

``` text
Enter binary string: 101
Using PN code: 11010010111

Packet 1 | Bit: 1 | Spread: 00101101000 | Freq: 200 Hz
Packet 2 | Bit: 0 | Spread: 11010010111 | Freq: 900 Hz
Packet 3 | Bit: 1 | Spread: 00101101000 | Freq: 200 Hz
```

The client then sends the END packet and exits.

### Expected server output

``` text
Server listening on port 9999...
Using PN code: 11010010111

Received | Seq: 0 | Freq: 200 Hz | Chunk: 00101101000
Received | Seq: 1 | Freq: 900 Hz | Chunk: 11010010111
Received | Seq: 2 | Freq: 200 Hz | Chunk: 00101101000

Recovered data: 101
```

------------------------------------------------------------------------

# Part D --- How to Compile and Run

## 11. Compile

Open a terminal in the directory containing both files.

``` bash
gcc dsss_server.c -o dsss_server
gcc dsss_client.c -o dsss_client
```

## 12. Run

**Terminal 1 --- start the server first:**

``` bash
./dsss_server
```

The server should display that it is listening on port 9999.

**Terminal 2 --- start the client:**

``` bash
./dsss_client
```

When prompted, enter a binary string such as:

``` text
101
```

The client sends the spread packets. The server receives them, despreads
them, and prints the recovered data.

Both programs use `127.0.0.1`, so they are intended to run on the same
computer.

------------------------------------------------------------------------

# Part E --- Important Learning Notes

## 13. Important points about this exact code

1.  The PN code has 11 bits, so each original input bit becomes an
    11-bit spread chunk.
2.  The same PN code must be used by both client and server for the
    described XOR recovery to work.
3.  XORing with the same PN code twice restores the repeated original
    bit: `(b XOR PN) XOR PN = b`.
4.  The sequence number identifies where each recovered bit belongs in
    the original string.
5.  The frequency is calculated from the decimal value of the spread
    chunk using `value % 8`, then selected from the `freqBands` array.
6.  In this program, frequency is metadata in the packet. There is no
    physical radio-frequency transmission or channel selection in the
    code.
7.  UDP does not guarantee packet delivery or ordering. The code stores
    chunks by sequence number, but it does not handle missing packets
    before rebuilding the string.
8.  The server's arrays have a capacity of 100 chunks. The client input
    buffer also has a capacity of 100 bytes, but `scanf("%s", bits)`
    does not limit the input length. A safer input method and explicit
    length validation are needed.
9.  The code assumes packets arrive with valid sequence numbers and
    valid data. A robust implementation should validate packet contents
    and sequence-number bounds before indexing `chunks`.
10. The programs do not check all socket operation return values. A
    robust implementation should check socket creation, `bind()`,
    `sendto()`, and `recvfrom()` results.
11. The packet is sent as a C structure. This simple example assumes
    both programs use compatible structure layout and integer
    representation; a portable network protocol would serialize fields
    explicitly.
12. `despreadBit()` returns the first recovered bit. This works for the
    chunks produced by this client's spreading method, where all 11
    recovered positions should be identical.

------------------------------------------------------------------------

## 14. Final understanding

Remember these two sequences:

**DSSS CLIENT:**
`Read bits → Repeat each bit → XOR with PN → Convert to decimal → Select frequency → Send packet → Send END`

**DSSS SERVER:**
`Receive packet → Check END → Store by sequence number → XOR with PN → Take recovered bit → Join bits → Print original data`

The key idea:

-   The client spreads every input bit into 11 bits using XOR with the
    PN code.
-   The client assigns a frequency value based on the spread chunk and
    sends the packet.
-   The server receives and stores the spread chunks.
-   The server XORs each chunk with the same PN code to recover the
    original bit.
-   The server joins the recovered bits to reconstruct the original
    binary string.
