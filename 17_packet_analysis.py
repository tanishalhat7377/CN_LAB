
from scapy.all import *

packets = rdpcap("capture.pcap")

for p in packets:
    if Ether in p:
        print("\n--- Ethernet Header ---")
        print("Source MAC:", p[Ether].src)
        print("Destination MAC:", p[Ether].dst)
        print("Type:", hex(p[Ether].type))

    if IP in p:
        print("\n--- IP Header ---")
        print("Source IP:", p[IP].src)
        print("Destination IP:", p[IP].dst)
        print("TTL:", p[IP].ttl)
        print("Protocol:", p[IP].proto)
        print("Length:", p[IP].len)

    if TCP in p:
        print("\n--- TCP Header ---")
        print("Source Port:", p[TCP].sport)
        print("Destination Port:", p[TCP].dport)
        print("Sequence Number:", p[TCP].seq)
        print("Acknowledgment:", p[TCP].ack)
        print("Flags:", p[TCP].flags)

    if UDP in p:
        print("\n--- UDP Header ---")
        print("Source Port:", p[UDP].sport)
        print("Destination Port:", p[UDP].dport)
        print("Length:", p[UDP].len)
        print("Checksum:", p[UDP].chksum)

