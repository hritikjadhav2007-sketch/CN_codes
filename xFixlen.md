# Fixed-Length Subnetting – Client and Server

## 1. Aim

This program divides a classful Class A, B, or C network into equal-sized subnets. The client supplies a base IP address and the number of subnets. The server calculates the number of borrowed bits, the new prefix, subnet mask, subnet size, each subnet ID, and each broadcast ID. It then accepts another IP address and identifies which generated subnet contains it.

## 2. Files

- `fix_subnet_client.c` – sends the base IP, subnet count, and later the IP to search.
- `fix_subnet_server.c` – performs fixed-length subnet calculations, builds the subnet table, and searches for the requested IP.

## 3. Main concepts

- **FLSM (Fixed Length Subnet Mask):** Every generated subnet has the same size and uses the same prefix length.
- **Borrowed bits:** Bits taken from the host portion to create subnet IDs.
- **Subnet count:** Borrowing `b` bits produces `2^b` possible subnets.
- **Prefix:** Number of 1-bits in the subnet mask.
- **Subnet size:** Number of addresses in each subnet, including network and broadcast addresses.
- **Network/subnet ID:** First address in the subnet.
- **Broadcast ID:** Last address in the subnet.
- **Bitwise AND:** `IP & mask` obtains the network address for a given mask.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket and connect to `127.0.0.1:8080`.
2. Read the base IP address and desired number of subnets.
3. Reject a subnet count less than or equal to zero.
4. Send the IP buffer and subnet count.
5. Receive and display the generated subnet table.
6. Send the text `READY` to indicate that the table has been received.
7. Ask for an IP address to search and send it.
8. Receive and display the search result.
9. Close the socket.

### Server algorithm

1. Create a TCP socket, enable `SO_REUSEADDR`, bind to port 8080, listen, and accept one client.
2. Receive the base IP and subnet count.
3. Validate that the subnet count is positive.
4. Parse the IP into four octets and validate that each is in 0–255.
5. Determine the class and its default network/host bit counts:
   - A: 8 network bits, 24 host bits
   - B: 16 network bits, 16 host bits
   - C: 24 network bits, 8 host bits
6. Find the smallest `borrowedBits` for which `2^borrowedBits` is at least the requested subnet count.
7. Reject the request if the borrowed-bit count is greater than or equal to the class host-bit count.
8. Calculate:
   - `newPrefix = networkBits + borrowedBits`
   - `remainingHostBits = hostBits - borrowedBits`
   - `subnetSize = 2^remainingHostBits`
   - subnet mask from the new prefix
9. Generate `totalSubnets = 2^borrowedBits` subnet IDs. The source advances the host portion by one subnet size each time.
10. Calculate each broadcast ID as `network + subnetSize - 1`.
11. Send the table to the client and wait for `READY`.
12. Receive and validate the search IP.
13. For each generated subnet, calculate `searchIP & mask` and compare it with that subnet's ID.
14. Send either the matching subnet details or `SUBNET NOT FOUND`.

## 5. Code explanation

### Client – `fix_subnet_client.c`

- The client uses a TCP socket and connects to the local server.
- It reads the base IP and subnet count from the keyboard.
- It sends the 50-byte IP array and the integer subnet count.
- It clears `result`, receives the subnet table, and prints it.
- It sends `READY` before sending the search IP. This is a simple application-level acknowledgement so the server knows the client has moved to the next stage.
- It receives `searchResult`, prints it, and closes the connection.

### Server – `fix_subnet_server.c`

- `ipToNumber()` packs four octets into a 32-bit unsigned integer using shifts and bitwise OR.
- `numberToIP()` extracts the four octets using shifts, masks, and `sprintf()`.
- The class-selection block determines the default classful prefix.
- The `while (totalSubnets < subnets)` loop repeatedly doubles the possible subnet count and increments `borrowedBits`.
- `newPrefix` and `remainingHostBits` determine the mask and address count.
- The subnet-generation loop calculates the subnet ID and broadcast ID for each equal-sized block.
- In the search phase, the server reconstructs each subnet ID, computes `searchValue & mask`, and compares the result with the generated ID.

## 6. Communication flow

```text
Client                                  Server
  |------ connect ----------------------->|
  |------ base IP + subnet count -------->|
  |                                        | Validate and classify
  |                                        | Calculate prefix and mask
  |                                        | Generate equal-size subnets
  |<----- subnet table -------------------|
  |------ READY -------------------------->|
  |------ IP address to search ---------->|
  |                                        | Apply IP AND mask
  |                                        | Compare subnet IDs
  |<----- found / not found --------------|
  |------ close --------------------------|
```

## 7. Dry run

Example input:

```text
Base IP: 192.168.1.0
Number of subnets: 4
Search IP: 192.168.1.70
```

- `192` places the address in Class C.
- Class C has 24 network bits and 8 host bits in this program's classful model.
- Four subnets require 2 borrowed bits because `2^2 = 4`.
- New prefix: `/26`.
- Remaining host bits: `8 - 2 = 6`.
- Subnet size: `2^6 = 64` addresses.
- The generated ranges are `192.168.1.0–63`, `192.168.1.64–127`, `192.168.1.128–191`, and `192.168.1.192–255`.
- `192.168.1.70 & 255.255.255.192` gives `192.168.1.64`, so the search identifies subnet 2.

## 8. Expected output

The first response contains the class, requested subnet count, borrowed bits, new prefix, subnet mask, subnet size, and a table of subnet IDs and broadcast IDs. The second response reports the matching subnet number, subnet ID, broadcast ID, mask, and IP-AND-mask result, or says the IP was not found.

## 9. Compile and run

```bash
gcc fix_subnet_server.c -o server
gcc fix_subnet_client.c -o client
```

Run `./server` in one terminal, then `./client` in another. Both use TCP port `8080`.

## 10. Important implementation notes

- The implementation supports only Class A, B, and C based on the first octet. It does not accept Class D or E for subnet generation.
- The code rounds the requested subnet count up to a power of two. For example, asking for 5 subnets generates 8 subnet blocks and displays `totalSubnets`, not just the requested count.
- The server checks that the subnet count is positive and that the borrowed bits do not consume all host bits. It does not comprehensively validate that the user-entered count and resulting table fit every practical network-capacity limit.
- The algorithm treats the supplied IP's classful network portion as the base and creates blocks by stepping through the host portion. It is intended for classful subnetting exercises, not arbitrary CIDR input.
- The server's search uses the calculated mask and compares `searchIP & mask` with each generated subnet ID. This is the central membership test.
- TCP `send()` and `recv()` are called once per field. A robust implementation must handle partial transfers and check each return value. The integer and array formats are native machine representations, so this is a local educational protocol rather than a portable wire format.
- Input validation is limited; the client does not impose a maximum subnet count before sending it, and the server does not validate every malformed dotted-decimal string case.

## 11. Memory trick

**Borrow bits → New prefix → Equal block size → List network/broadcast → Search with IP AND mask.**
