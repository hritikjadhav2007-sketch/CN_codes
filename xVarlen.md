# VLSM Subnetting – Client and Server

## 1. Aim

This program performs Variable Length Subnet Masking (VLSM). The client enters a base IP address, the number of subnets, and the required address count for each subnet. The server sorts the requirements from largest to smallest, allocates a different power-of-two block size where needed, displays each subnet's network ID, broadcast ID, and mask, and then searches for a supplied IP address.

## 2. Files

- `var_subnet_client.c` – gathers the base IP, subnet count, per-subnet requirements, and search IP.
- `var_subnet_server.c` – validates input, sorts requirements, generates variable-size subnet blocks, and searches the generated table.

## 3. Main concepts

- **VLSM:** Different subnets can use different subnet masks and address-block sizes.
- **Largest-first allocation:** Large address requirements are allocated before smaller ones to reduce fragmentation.
- **Power-of-two block:** The source chooses the smallest power of two that is at least the requested count.
- **Prefix:** `32 - hostBitsForSubnet`.
- **Broadcast ID:** Last address in a block, calculated as `network + subnetSize - 1`.
- **Subnet membership:** A search address belongs to a subnet when `searchIP & subnetMask` equals that subnet's stored network ID.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket and connect to `127.0.0.1:8080`.
2. Read the base IP address and number of subnets.
3. Check that the subnet count is between 1 and 20.
4. Read the required number of IP addresses for each subnet; each must be positive.
5. Send the IP buffer, subnet count, and requirements array.
6. Receive and display the VLSM table.
7. Send `READY` to the server.
8. Read and send the IP address to search.
9. Receive and display the search result.
10. Close the socket.

### Server algorithm

1. Create, bind, listen, and accept a TCP connection on port 8080.
2. Receive the base IP, subnet count, and requirements.
3. Validate the subnet count, parse the IP, and check each octet is between 0 and 255.
4. Determine whether the address is Class A, B, or C and initialize the host portion from the supplied IP.
5. Sort the requested subnet sizes in descending order.
6. For each requirement:
   - Start `subnetSize` at 1.
   - Double it until it is at least the required count.
   - Construct the current network address.
   - Calculate the broadcast address.
   - Count the host bits in the block and calculate the prefix.
   - Build the subnet mask.
   - Store the network ID, broadcast ID, and mask in arrays.
   - Append a row to the result.
   - Advance the current host portion by the allocated block size.
7. Send the VLSM table and wait for `READY`.
8. Receive and validate the search IP.
9. Convert it to a 32-bit number.
10. For each stored subnet, calculate `searchValue & subnetMask[i]`. If it equals `subnetID[i]`, report that subnet; otherwise report that no generated subnet matched.

## 5. Code explanation

### Client – `var_subnet_client.c`

- Creates a TCP socket and connects to the local server.
- Reads the base IP and subnet count.
- Uses an array `required[20]` to hold the address requirement for each subnet.
- The loop reads one requirement per subnet and rejects non-positive values.
- Sends the base IP buffer, count, and requirements array.
- Receives the table, sends the `READY` acknowledgement, then sends the search IP.
- Receives and prints the server's subnet-search response.

### Server – `var_subnet_server.c`

- `ipToNumber()` combines four octets into a 32-bit integer. `numberToIP()` converts that integer back to dotted-decimal form.
- The class-selection logic supports only A, B, and C and sets the starting host portion according to the class.
- A nested-loop sort places the largest requested subnet first.
- For each requirement, the `while (subnetSize < required[i])` loop doubles the block size until it can contain the requested number.
- `hostBitsForSubnet` is found by repeatedly dividing the block size by two.
- The prefix is calculated as `32 - hostBitsForSubnet`; the mask is created by shifting `0xFFFFFFFF`.
- `subnetID[]`, `broadcastID[]`, and `subnetMask[]` preserve the generated subnet information for the later search.
- The search phase uses the stored mask for each subnet and compares the AND result with its stored network ID.

## 6. Communication flow

```text
Client                                  Server
  |------ connect ----------------------->|
  |------ base IP, count, requirements -->|
  |                                        | Validate and classify
  |                                        | Sort largest to smallest
  |                                        | Allocate variable blocks
  |<----- VLSM table ---------------------|
  |------ READY -------------------------->|
  |------ search IP ---------------------->|
  |                                        | Search each subnet using mask
  |<----- subnet found / not found -------|
  |------ close --------------------------|
```

## 7. Dry run

Example:

```text
Base IP: 192.168.1.0
Number of subnets: 3
Requirements: 100, 50, 20
Search IP: 192.168.1.130
```

The server sorts the requirements. They are already in descending order.

| Requirement | Block size selected by source | Host bits | Prefix |
|---:|---:|---:|---:|
| 100 | 128 | 7 | /25 |
| 50 | 64 | 6 | /26 |
| 20 | 32 | 5 | /27 |

Using the source's sequential allocation from the supplied starting address, the illustrative blocks are:
- First block: `192.168.1.0` through `192.168.1.127`
- Second block: `192.168.1.128` through `192.168.1.191`
- Third block: `192.168.1.192` through `192.168.1.223`

For `192.168.1.130`, applying the second block's `/26` mask gives `192.168.1.128`, so the program reports the second generated subnet.

## 8. Expected output

The VLSM table shows the subnet number, required IP count, subnet ID, broadcast ID, and subnet mask for every allocation. The later search response displays the searched IP, matching subnet number, requirement, subnet ID, broadcast ID, mask, and IP-AND-mask result. If no generated block matches, it prints `SUBNET NOT FOUND`.

## 9. Compile and run

```bash
gcc var_subnet_server.c -o server
gcc var_subnet_client.c -o client
```

Run `./server` first, then `./client` in a second terminal. Both use TCP port `8080`.

## 10. Important implementation notes

- The client allows 1–20 subnets and positive requirements. The server supports only Class A, B, and C.
- The code chooses the smallest power of two **at least equal to** the requested count. If the entered requirement means usable host addresses, the conventional network and broadcast reservations would normally need to be included in the sizing requirement; this source does not add two before choosing the block size.
- The algorithm sorts the `required[]` values in place. Therefore, the displayed subnet order is largest requirement first, not necessarily the original order entered by the user.
- The server starts from the host portion supplied in the base IP and increments by block size. It does not explicitly round each allocation up to the next correctly aligned boundary, nor does it check that all allocations remain within the original classful network. Choose a properly aligned network base and requirements that fit the available address space when testing.
- The server validates the search IP's octets, but input validation and arithmetic overflow/capacity checks are not comprehensive.
- Each TCP field is transferred with a single `send()` or `recv()` call. TCP may return partial data; robust code should loop and check return values. The program also sends native integer arrays, which assumes compatible client/server representations.
- The `READY` message separates the result-table phase from the search-IP phase; it is not a TCP-level acknowledgement.

## 11. Memory trick

**Read requirements → Sort biggest first → Round each to power of 2 → Allocate blocks → Search with IP AND mask.**
