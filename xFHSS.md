# FHSS (Frequency Hopping Spread Spectrum) Client--Server Program in C

This README explains the two uploaded programs:

-   `fhss_client.c` --- reads a binary string, converts each bit into a
    3-bit spreading pattern, assigns a frequency band to each 3-bit
    chunk, and sends the packets to the server using UDP.
-   `fhss_server.c` --- receives the packets, reassembles the 3-bit
    chunks in sequence order, and recovers the original binary string.

Both programs use UDP port `9999` and the frequency list
`200, 300, 400, 500, 600, 700, 800, 900`.

------------------------------------------------------------------------

## 1. Understand the program quickly

The main idea is to represent every original bit using a 3-bit pattern.

1.  The client reads a binary string, for example `1011`.
2.  For every input `1`, it adds one of three patterns in rotation:
    `100`, `010`, `001`.
3.  For every input `0`, it adds `000`.
4.  The resulting spread string is divided into 3-bit chunks.
5.  Each chunk is converted to a number from 0 to 7. That number selects
    one of the eight frequency values.
6.  The client sends each chunk, its sequence number, and its selected
    frequency to the server.
7.  The server receives and reassembles the chunks in sequence order.
8.  For each 3-bit chunk, if at least one bit is `1`, the server
    recovers original bit `1`; otherwise it recovers `0`.

**Remember:** Client = encode each bit into 3 bits + assign frequency +
send. Server = reassemble + check each chunk + recover bits.

## 2. Overall communication flow

``` text
                   FHSS CLIENT                         FHSS SERVER
              ---------------------                ---------------------
              Read binary input
              For each input bit:
                If bit is 1:
                  Add 100, 010, 001 in rotation
                If bit is 0:
                  Add 000
              Divide spread data into 3-bit chunks
              Convert chunk to decimal
              Select frequency band
              Send packet             ------------------->
                                                     Receive packets
                                                     Store by sequence no.
                                                     On END marker:
                                                       Reassemble chunks
                                                       Examine each 3-bit chunk
                                                       Recover original bits
              Send END marker         ------------------->
                                                     Print recovered data
                                                     Close socket
              Close socket
```

## 3. Important concepts

  -----------------------------------------------------------------------
  Term                                Simple meaning
  ----------------------------------- -----------------------------------
  FHSS                                Frequency Hopping Spread Spectrum;
                                      communication changes among
                                      different frequency channels
                                      according to a hopping pattern.

  Spreading pattern                   A 3-bit code used here to represent
                                      each original data bit.

  Frequency band                      One of the eight frequency values
                                      selected for each 3-bit chunk.

  UDP                                 Connectionless protocol used to
                                      send packets between client and
                                      server.

  Packet                              A structure containing sequence
                                      number, frequency, and data chunk.

  Sequence number                     Identifies the position of a packet
                                      in the spread data.

  END marker                          Special packet with sequence number
                                      `-1` indicating that data
                                      transmission is finished.
  -----------------------------------------------------------------------

**Important distinction about this exact code:** It calculates and
attaches a frequency value to each packet, but it does not control a
radio or physically hop a transmitter across frequencies. It is a
software simulation of the data encoding and frequency assignment.

------------------------------------------------------------------------

# Part A --- FHSS Client (`fhss_client.c`)

## 4. Aim

To read a binary string, convert every bit into a 3-bit spreading
pattern, assign a frequency value to each 3-bit chunk, and send the
packets to a UDP server.

## 5. Client algorithm

1.  Start the program.
2.  Declare the port, number of frequency bands, END marker, frequency
    array, and packet structure.
3.  Read a binary string from the user.
4.  Initialize an empty spread string and set `onesCount` to 0.
5.  For each input bit:
    -   If the bit is `1`, append one pattern from `100`, `010`, and
        `001` using `onesCount % 3`, then increase `onesCount`.
    -   If the bit is `0`, append `000`.
6.  Display the spread data.
7.  Create a UDP socket.
8.  Set the server address to IPv4, `127.0.0.1`, and port `9999`.
9.  Divide the spread data into 3-bit chunks.
10. For each chunk:
    -   Create a packet.
    -   Store its sequence number.
    -   Copy the 3-bit chunk into the packet.
    -   Convert the chunk to a decimal index using `chunkToFreqIndex()`.
    -   Select the frequency from `freqBands`.
    -   Send the packet using `sendto()`.
    -   Display packet details and wait for half a second.
11. Send a special END packet with sequence number `-1`.
12. Close the socket.
13. End the program.

### Client algorithm memory trick

**R -- E -- S -- A -- P -- E -- C**

-   **R**ead binary input
-   **E**ncode each bit into 3 bits
-   **S**plit into 3-bit chunks
-   **A**ssign frequency
-   **P**acket send
-   **E**ND marker
-   **C**lose

Remember: **Read, Encode, Split, Assign, Packet, END, Close.**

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
#define N 8
#define END -1

int freqBands[8] = {200, 300, 400, 500, 600, 700, 800, 900};
```

-   `stdio.h` --- provides `printf()` and `scanf()`.
-   `stdlib.h` --- general utility functions.
-   `string.h` --- provides `strlen()`, `strcat()`, and `strncpy()`.
-   `unistd.h` --- provides `close()` and `usleep()`.
-   `arpa/inet.h` --- provides `inet_pton()` for IPv4 address
    conversion.
-   `sys/socket.h` --- provides socket functions such as `socket()` and
    `sendto()`.
-   `PORT` --- server port number, `9999`.
-   `N` --- set to 8, representing the number of frequency bands. In
    this uploaded client code, `N` is defined but not used.
-   `END` --- special sequence number `-1`, used to signal the end of
    transmission.
-   `freqBands` --- the eight available frequency values.

### 6.2 Packet structure

``` c
typedef struct {
    int seqNo;
    int frequency;
    char data[4];
} Packet;
```

This structure groups the information sent for one 3-bit chunk:

-   `seqNo` --- position of the packet, starting from 0.
-   `frequency` --- selected frequency value.
-   `data[4]` --- stores three data characters and the string terminator
    `\0`.

**Memory tip:** Each packet carries **sequence number + frequency +
3-bit data**.

### 6.3 `chunkToFreqIndex()` function

``` c
int chunkToFreqIndex(const char *chunk) {
    int value = 0;
    for (int i = 0; i < 3; i++)
        value = value * 2 + (chunk[i] - '0');
    return value;
}
```

**Purpose:** Convert a 3-bit binary chunk into a decimal number. The
result is used as an index into the frequency array.

The formula is:

\[ value = value `\times 2`{=tex} + currentBit \]

Examples:

  Chunk     Decimal value   Frequency selected
  ------- --------------- --------------------
  `000`                 0               200 Hz
  `001`                 1               300 Hz
  `010`                 2               400 Hz
  `011`                 3               500 Hz
  `100`                 4               600 Hz
  `101`                 5               700 Hz
  `110`                 6               800 Hz
  `111`                 7               900 Hz

The function returns a value from 0 to 7, so it can directly index
`freqBands`.

### 6.4 Read binary input

``` c
char bits[100], spread[300] = "";
printf("Enter binary string");
scanf("%s", bits);
```

-   `bits` stores the original binary input.
-   `spread` starts as an empty string and stores the expanded data.
-   `scanf("%s", bits)` reads the input string.

The program expects a string containing `0` and `1`.

### 6.5 Define the spreading patterns

``` c
const char *oneCode[3] = {"100", "010", "001"};
int onesCount = 0;
```

-   `oneCode` contains three patterns used when the original bit is `1`.
-   `onesCount` tracks how many `1` bits have already been encoded.

The patterns are selected in rotation:

-   First `1` → `100`
-   Second `1` → `010`
-   Third `1` → `001`
-   Fourth `1` → `100` again

The counter increases only when the input bit is `1`.

### 6.6 Spread the input string

``` c
for (int i = 0; bits[i]; i++) {
    if (bits[i] == '1') {
        strcat(spread, oneCode[onesCount % 3]);
        onesCount++;
    } else {
        strcat(spread, "000");
    }
}
```

This is the main encoding logic.

-   The loop visits every character in the input string.
-   `if (bits[i] == '1')` checks whether the current bit is `1`.
-   `onesCount % 3` produces an index of 0, 1, or 2.
-   `oneCode[onesCount % 3]` selects the next pattern.
-   `strcat()` appends the selected pattern to `spread`.
-   `onesCount++` advances the rotation after encoding a `1`.
-   If the input bit is `0`, the program appends `000`.

**Example for input `1011`:**

  -------------------------------------------------------------------------
  Input bit         `onesCount` before Pattern added      `onesCount` after
                              encoding                 
  --------------- -------------------- --------------- --------------------
  `1`                                0 `100`                              1

  `0`                                1 `000`                              1

  `1`                                1 `010`                              2

  `1`                                2 `001`                              3
  -------------------------------------------------------------------------

Final spread data:

``` text
100000010001
```

Each original bit has become exactly three bits.

### 6.7 Display spread data

``` c
printf("Spread data: %s\n", spread);
```

Displays the complete spread string before it is divided into packets.

### 6.8 Create and configure the UDP socket

``` c
int sock = socket(AF_INET, SOCK_DGRAM, 0);

struct sockaddr_in server = {0};
server.sin_family = AF_INET;
server.sin_port = htons(PORT);
inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
```

-   `socket(AF_INET, SOCK_DGRAM, 0)` creates an IPv4 UDP socket.
-   `server = {0}` initializes the server address structure to zero.
-   `AF_INET` selects IPv4.
-   `htons(PORT)` converts port 9999 to network byte order.
-   `inet_pton()` converts `127.0.0.1` into binary IPv4 form.
-   `127.0.0.1` is the loopback address, meaning the same computer.

### 6.9 Divide spread data into 3-bit packets

``` c
int numPackets = strlen(spread) / 3;

for (int i = 0; i < numPackets; i++) {
    Packet p;
    p.seqNo = i;
    strncpy(p.data, spread + i*3, 3);
    p.data[3] = '\0';
```

-   `strlen(spread) / 3` calculates how many 3-bit chunks are present.
-   The loop processes one chunk at a time.
-   `Packet p` creates a packet.
-   `p.seqNo = i` stores the packet's zero-based sequence number.
-   `spread + i*3` points to the beginning of the current 3-bit chunk.
-   `strncpy(p.data, ..., 3)` copies three characters.
-   `p.data[3] = '\0'` terminates the chunk as a C string.

### 6.10 Assign a frequency

``` c
int freqIndex = chunkToFreqIndex(p.data);
p.frequency = freqBands[freqIndex];
```

-   `chunkToFreqIndex(p.data)` converts the 3-bit chunk to a decimal
    value from 0 to 7.
-   `freqBands[freqIndex]` selects the corresponding frequency.

For example, if the chunk is `010`:

\[ 010_2 = 2 \]

So:

``` text
freqBands[2] = 400 Hz
```

### 6.11 Send each packet

``` c
sendto(sock, &p, sizeof(p), 0,
       (struct sockaddr*)&server, sizeof(server));

printf("Packet %d | Freq: %d Hz | Data: %s\n",
       i+1, p.frequency, p.data);

usleep(500000);
```

-   `sendto()` sends the complete packet structure to the server.
-   `sock` --- client's UDP socket.
-   `&p` --- address of the packet to send.
-   `sizeof(p)` --- number of bytes in the packet structure.
-   `0` --- no special flags.
-   `&server` --- destination server address.
-   `sizeof(server)` --- size of the server address.
-   `printf()` displays the packet number, frequency, and chunk.
-   `usleep(500000)` pauses for half a second.

### 6.12 Send the END marker

``` c
Packet end = {END, 0, ""};
sendto(sock, &end, sizeof(end), 0,
       (struct sockaddr*)&server, sizeof(server));
```

After sending all data packets:

-   A special packet is created.
-   Its sequence number is `-1`.
-   The server checks this value to know that all data packets have been
    sent.
-   The END packet is sent to the server.

### 6.13 Close the client socket

``` c
close(sock);
return 0;
```

Closes the UDP socket and ends the program.

------------------------------------------------------------------------

# Part B --- FHSS Server (`fhss_server.c`)

## 7. Aim

To receive the 3-bit spread packets from the client, reassemble the
spread data in sequence order, and recover the original binary string by
checking each 3-bit chunk.

## 8. Server algorithm

1.  Start the program.
2.  Create a UDP socket.
3.  Set the server address to IPv4, any local interface, and port
    `9999`.
4.  Bind the socket to the server address.
5.  Display that the server is listening.
6.  Create an array to store received chunks and initialize the packet
    count.
7.  Repeatedly receive a packet using `recvfrom()`.
8.  If the packet sequence number is `END` (`-1`), stop receiving.
9.  Otherwise:
    -   Display the packet sequence number, frequency, and data.
    -   Store the chunk at the array position given by its sequence
        number.
    -   Update the count to the highest sequence number received plus
        one.
10. After receiving the END marker, join the stored chunks in sequence
    order to rebuild the spread string.
11. Divide the reassembled spread string into 3-bit chunks.
12. For each chunk:
    -   If it contains at least one `1`, append `1` to the original
        data.
    -   Otherwise, append `0`.
13. Display the recovered binary string.
14. Close the socket and end the program.

### Server algorithm memory trick

**C -- A -- B -- R -- S -- J -- D -- C**

-   **C**reate socket
-   **A**ddress setup
-   **B**ind
-   **R**eceive packets
-   **S**tore chunks
-   **J**oin spread data
-   **D**ecode each chunk
-   **C**lose

Remember: **Create, Address, Bind, Receive, Store, Join, Decode,
Close.**

## 9. Server code explained

### 9.1 Header files, constants, and frequency list

``` c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9999
#define N 8
#define END -1

int freqBands[8] = {200, 300, 400, 500, 600, 700, 800, 900};
```

-   The header files provide input/output, string functions, socket
    operations, and system functions.
-   `PORT` --- port 9999.
-   `N` --- number 8, defined in the source but not used by the server
    code.
-   `END` --- special sequence number -1.
-   `freqBands` --- frequency values. The server prints the frequency
    received in each packet; it does not use this array for decoding.

### 9.2 Packet structure

``` c
typedef struct {
    int seqNo;
    int frequency;
    char data[4];
} Packet;
```

The server uses the same packet layout as the client:

-   `seqNo` --- packet's position.
-   `frequency` --- frequency value selected by the client.
-   `data[4]` --- three data bits plus the string terminator.

### 9.3 Create and configure the UDP socket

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
-   `INADDR_ANY` allows the server to receive on any local IPv4
    interface.
-   `htons(PORT)` converts port 9999 to network byte order.
-   `bind()` assigns the local address and port to the socket.

### 9.4 Display server status

``` c
printf("Server listening on port %d...\n", PORT);
```

Displays the port on which the server is waiting for packets.

### 9.5 Create storage for received chunks

``` c
char chunks[100][4];
int count = 0;
```

-   `chunks` can store up to 100 received 3-bit strings.
-   Each row has four characters: three bits and `\0`.
-   `count` tracks the highest received sequence number plus one.

### 9.6 Receive packets in a loop

``` c
Packet p;
while (1) {
    recvfrom(sock, &p, sizeof(p), 0, NULL, NULL);
    if (p.seqNo == END) break;

    printf("Received | Seq: %d | Freq: %d Hz | Data: %s\n",
           p.seqNo, p.frequency, p.data);

    strcpy(chunks[p.seqNo], p.data);
    if (p.seqNo + 1 > count) count = p.seqNo + 1;
}
```

-   `Packet p` creates a variable to hold an incoming packet.
-   `while (1)` repeats continuously.
-   `recvfrom()` receives a packet into `p`.
-   `NULL, NULL` means the server does not request the sender's address.
-   `if (p.seqNo == END)` checks whether the END marker has arrived. If
    yes, the loop stops.
-   `printf()` displays the packet information.
-   `strcpy(chunks[p.seqNo], p.data)` stores the chunk at its sequence
    number's position.
-   `if (p.seqNo + 1 > count)` updates the count when a higher sequence
    number is received.

**Why use the sequence number?** It allows the server to put chunks back
in their original order.

### 9.7 Reassemble the spread string

``` c
char spread[300] = "";
for (int i = 0; i < count; i++)
    strcat(spread, chunks[i]);

printf("\nSpread data: %s\n", spread);
```

-   `spread` starts as an empty string.
-   The loop visits chunk positions from 0 to `count - 1`.
-   `strcat()` appends each stored chunk to the spread string.
-   The result is the complete spread data in sequence order.
-   `printf()` displays the reassembled spread string.

### 9.8 Despread and recover the original bits

``` c
char original[100] = "";
for (int i = 0; i < strlen(spread); i += 3) {
    char chunk[4];
    strncpy(chunk, spread + i, 3);
    chunk[3] = '\0';
    strcat(original, strchr(chunk, '1') ? "1" : "0");
}
```

This is the main decoding logic.

-   `original` starts as an empty string.
-   The loop advances by 3 because each original bit was encoded into a
    3-bit chunk.
-   `chunk` temporarily stores the current 3-bit group.
-   `strncpy()` copies three characters from the spread string.
-   `chunk[3] = '\0'` terminates the chunk.
-   `strchr(chunk, '1')` searches the chunk for a character `1`.
-   If a `1` is found, the conditional expression chooses `"1"`.
-   If no `1` is found, it chooses `"0"`.
-   `strcat()` appends the recovered bit to `original`.

**Why does this work?**

The client uses these patterns:

  Original bit   Encoded chunk
  -------------- ------------------------
  `0`            `000`
  `1`            `100`, `010`, or `001`

Every pattern for original bit `1` contains exactly one `1`. The pattern
for original bit `0` contains no `1`.

Therefore:

-   Chunk contains a `1` → original bit was `1`.
-   Chunk contains no `1` → original bit was `0`.

### 9.9 Display recovered data

``` c
printf("Recovered data: %s\n", original);
```

Displays the reconstructed original binary string.

### 9.10 Close the server socket

``` c
close(sock);
return 0;
```

Closes the UDP socket and ends the server program.

------------------------------------------------------------------------

# Part C --- Dry Run

## 10. Example with input `1011`

The client reads:

``` text
1011
```

The spreading patterns are:

``` text
oneCode[0] = 100
oneCode[1] = 010
oneCode[2] = 001
```

The client rotates through these patterns only when it encounters a `1`.

    Input position Input bit   Pattern selected   Spread data so far
  ---------------- ----------- ------------------ --------------------
                 1 `1`         `100`              `100`
                 2 `0`         `000`              `100000`
                 3 `1`         `010`              `100000010`
                 4 `1`         `001`              `100000010001`

Final spread string:

``` text
100000010001
```

Now divide it into 3-bit chunks:

``` text
100 | 000 | 010 | 001
```

### Frequency selection

    Packet 3-bit chunk     Decimal index   Selected frequency
  -------- ------------- --------------- --------------------
         1 `100`                       4               600 Hz
         2 `000`                       0               200 Hz
         3 `010`                       2               400 Hz
         4 `001`                       1               300 Hz

The client sends these four packets with sequence numbers 0, 1, 2, and
3. It then sends the END packet.

### What the server does

The server reassembles the chunks:

``` text
100000010001
```

It checks each 3-bit group:

  Chunk   Contains `1`?   Recovered bit
  ------- --------------- ---------------
  `100`   Yes             `1`
  `000`   No              `0`
  `010`   Yes             `1`
  `001`   Yes             `1`

The recovered bits are joined:

``` text
1011
```

### Expected client output

``` text
Enter binary string1011
Spread data: 100000010001
Packet 1 | Freq: 600 Hz | Data: 100
Packet 2 | Freq: 200 Hz | Data: 000
Packet 3 | Freq: 400 Hz | Data: 010
Packet 4 | Freq: 300 Hz | Data: 001
```

### Expected server output

``` text
Server listening on port 9999...
Received | Seq: 0 | Freq: 600 Hz | Data: 100
Received | Seq: 1 | Freq: 200 Hz | Data: 000
Received | Seq: 2 | Freq: 400 Hz | Data: 010
Received | Seq: 3 | Freq: 300 Hz | Data: 001

Spread data: 100000010001
Recovered data: 1011
```

------------------------------------------------------------------------

# Part D --- How to Compile and Run

## 11. Compile

Open a terminal in the directory containing both files.

``` bash
gcc fhss_server.c -o fhss_server
gcc fhss_client.c -o fhss_client
```

## 12. Run

**Terminal 1 --- start the server first:**

``` bash
./fhss_server
```

The server should display that it is listening on port 9999.

**Terminal 2 --- start the client:**

``` bash
./fhss_client
```

Enter a binary string, for example:

``` text
1011
```

The client spreads the bits and sends the packets. The server
reassembles the chunks and prints the recovered data.

Both programs use `127.0.0.1`, so they are intended to run on the same
computer.

------------------------------------------------------------------------

# Part E --- Important Learning Notes

## 13. Important points about this exact code

1.  Each original input bit becomes exactly three bits.
2.  A `0` is always encoded as `000`.
3.  A `1` is encoded using `100`, `010`, and `001` in rotation. The
    rotation counter increases only for input `1` bits.
4.  The server does not need to know which of the three `1` patterns was
    used. It only checks whether the chunk contains a `1`.
5.  The 3-bit chunk represents a decimal value from 0 to 7, which
    selects one of the eight frequency values.
6.  The frequency is stored as packet information. This code does not
    physically tune a radio or perform actual radio-frequency hopping.
7.  UDP does not guarantee delivery or ordering. The sequence number
    helps arrange received packets, but the server does not detect
    missing chunks before decoding.
8.  The client input buffer has 100 bytes, but `scanf("%s", bits)` does
    not limit input length. A safer input method and length validation
    are needed.
9.  The server stores at most 100 chunks in `chunks[100][4]`. The code
    assumes every received sequence number is valid and within that
    range.
10. The code does not check the return values of socket creation,
    `bind()`, `sendto()`, or `recvfrom()`. A robust program should check
    these results.
11. Both programs send and receive a C structure directly. This simple
    example assumes compatible structure layout and integer
    representation on both sides. A portable network protocol would
    serialize the fields explicitly.
12. The server reconstructs chunks in sequence-number order, but it
    assumes all sequence positions from 0 to `count - 1` were received.

------------------------------------------------------------------------

## 14. Final understanding

Remember these two sequences:

**FHSS CLIENT:**
`Read bits → Encode 1s with rotating patterns → Encode 0s as 000 → Split into 3-bit chunks → Convert to decimal → Assign frequency → Send packets → Send END`

**FHSS SERVER:**
`Receive packets → Check END → Store by sequence number → Join chunks → Check each 3-bit group → Recover original bits → Print data`

The key idea:

-   The client converts each original bit into a 3-bit pattern.
-   The client rotates the patterns `100`, `010`, and `001` for each
    `1`.
-   The client uses `000` for every `0`.
-   Each 3-bit chunk is converted into a frequency index.
-   The server reassembles the chunks and checks whether each chunk
    contains a `1`.
-   The server joins the recovered bits to reconstruct the original
    binary string.
