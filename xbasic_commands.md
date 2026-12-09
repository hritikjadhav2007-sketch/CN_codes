# Linux Network Commands

These notes cover common Linux commands for checking network configuration, connectivity, DNS, connections, packet traffic, host discovery, and firewall rules.

## 1. `hostname`

- Displays the name of the computer.
- Useful for identifying machines on a network.

**Command:**

```bash
hostname
```

## 2. `ifconfig`

- Displays the IP address, MAC address, network interface, and network status.

**Command:**

```bash
ifconfig
```

## 3. `ip`

- Modern replacement for `ifconfig`.
- Displays IP addresses, network interfaces, network status, and routing information.

**Commands:**

```bash
ip addr   # IP address
ip link   # Interface status
ip route  # Routing information
```

## 4. `iwconfig`

- Displays wireless network interfaces.
- Shows Wi-Fi details such as SSID, frequency, and signal quality.

**Command:**

```bash
iwconfig
```

## 5. `ifplugstatus`

- Checks whether a network cable is connected to an Ethernet interface.

**Command:**

```bash
ifplugstatus
```

**Output meaning (as noted):**

- `link beat detected` → Connected
- `unplugged` → Disconnected

## 6. `arp`

- Stands for Address Resolution Protocol.
- Converts an IPv4 address to a MAC address.

**Command:**

```bash
arp -a
```

## 7. `ping` (Packet Internet Groper)

- Sends ICMP requests to another device.
- Used to test connectivity and response time.

**Command:**

```bash
ping -c 4 google.com
```

## 8. `traceroute`

- Displays the path taken by packets to reach a destination.

**Command:**

```bash
traceroute google.com
```

## 9. `tracepath`

The notes list the command name only; no description or example command was provided.

## 10. `mtr` (My Traceroute)

- Combines features of `ping` and `traceroute`.
- Continuously monitors hops and packet loss.

**Command:**

```bash
mtr google.com
```

## 11. `nslookup` (Name Server Lookup)

- Used to find the IP address associated with a domain name.

**Command:**

```bash
nslookup google.com
```

## 12. `dig` (Domain Information Groper)

- Used to find DNS information, including A, AAAA, MX, and NX records.

Record types noted:

- `A` → IPv4
- `AAAA` → IPv6
- `MX` → Mail server
- `NX` → Name server (as written in the notes)

## 13. `host`

- Used to find the address associated with a domain name and perform reverse lookup.

**Commands:**

```bash
host google.com
host 8.8.8.8
```

## 14. `whois`

- Provides registrar details, registration date, name servers, and organization information.

**Command:**

```bash
whois google.com
```

## 15. `netstat`

- Provides details of network connections and listening ports.

**Command:**

```bash
netstat -tuln
```

## 16. `ss` (Socket Statistics)

- Modern replacement for `netstat`.

**Command:**

```bash
ss -tuln
```

## 17. `iftop`

- Provides bandwidth usage by individual connection.

**Command:**

```bash
sudo iftop
```

## 18. `ssh` (Secure Shell)

- Provides secure remote login and command execution.

**Command:**

```bash
ssh username@192.168.1.20
```

## 19. `tcpdump`

- Command-line packet analyzer.
- Used to capture and display network packets.

**Command:**

```bash
sudo tcpdump -i eth0
```

## 20. `nmap`

- Used to discover hosts and identify open ports.

**Command:**

```bash
nmap 192.168.1.10
```

## 21. `iptables`

- Used to configure firewall rules and manage network packet filtering.

**Command:**

```bash
sudo iptables -L
```

## 22. `nftables`

- Modern replacement for `iptables`.

**Command:**

```bash
sudo nft list ruleset
```
