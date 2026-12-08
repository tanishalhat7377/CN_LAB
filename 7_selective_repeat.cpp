#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;
const int WINDOW = 5;

void sendPacket(SOCKET sock, string text, sockaddr_in& address) {
    sendto(sock, text.c_str(), text.size(), 0,
           (sockaddr*)&address, sizeof(address));
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    int choice;
    cout << "1. Receiver\n2. Sender\nChoose: ";
    cin >> choice;

    if (choice == 1) {
        sockaddr_in local = {};
        local.sin_family = AF_INET;
        local.sin_port = htons(PORT);
        local.sin_addr.s_addr = INADDR_ANY;

        if (bind(sock, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
            cout << "Port 5000 is already in use.\n";
        } else {
            int expected = 0;
            map<int, char> stored;
            string message;
            cout << "Waiting on UDP port 5000...\n";

            while (true) {
                char buffer[100];
                sockaddr_in sender = {};
                int senderSize = sizeof(sender);

                int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 (sockaddr*)&sender, &senderSize);
                if (n == SOCKET_ERROR) break;

                string packet(buffer, n);
                if (packet == "END") break;

                size_t bar = packet.find('|');
                if (bar == string::npos || bar + 2 != packet.size())
                    continue;

                int number = stoi(packet.substr(0, bar));
                char letter = packet[bar + 1];

                if (number >= expected &&
                    number < expected + WINDOW) {
                    stored[number] = letter;
                    cout << "Stored frame " << number
                         << ": " << letter << "\n";

                    // Deliver consecutive frames in order
                    while (stored.count(expected)) {
                        message += stored[expected];
                        stored.erase(expected);
                        expected++;
                    }
                } else {
                    cout << "Duplicate/outside window: "
                         << number << "\n";
                }

                // ACK this particular frame
                string ack = "A" + to_string(number);
                sendPacket(sock, ack, sender);
                cout << "Sent " << ack << "\n";
            }

            cout << "Complete message: " << message << "\n";
        }
    }
    else if (choice == 2) {
        string message, ip;
        cout << "Enter message without spaces (at least 5 letters): ";
        cin >> message;
        cout << "Receiver IP (127.0.0.1 for same PC): ";
        cin >> ip;

        if (message.size() < 5) {
            cout << "Enter at least 5 letters.\n";
        } else {
            sockaddr_in receiver = {};
            receiver.sin_family = AF_INET;
            receiver.sin_port = htons(PORT);
            receiver.sin_addr.s_addr = inet_addr(ip.c_str());

            int timeout = 200;  // Wake up to check frame timers
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                       (char*)&timeout, sizeof(timeout));

            int total = message.size();
            int base = 0, next = 0;
            vector<bool> acked(total, false);
            vector<chrono::steady_clock::time_point> sentAt(total);
            vector<int> retries(total, 0);

            while (base < total) {
                // Fill the sender window
                while (next < total && next < base + WINDOW) {
                    string frame = to_string(next) + "|" + message[next];

                    if (next == 2)
                        cout << "Simulated loss of frame 2\n";
                    else {
                        sendPacket(sock, frame, receiver);
                        cout << "Sent " << frame << "\n";
                    }

                    sentAt[next] = chrono::steady_clock::now();
                    next++;
                }

                char buffer[100];
                sockaddr_in from = {};
                int fromSize = sizeof(from);

                int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 (sockaddr*)&from, &fromSize);

                if (n != SOCKET_ERROR) {
                    string reply(buffer, n);
                    if (reply.size() > 1 && reply[0] == 'A') {
                        int number = stoi(reply.substr(1));
                        if (number >= base && number < next) {
                            acked[number] = true;
                            cout << "ACK for frame " << number << "\n";

                            while (base < total && acked[base])
                                base++;
                        }
                    }
                }

                // Check each unacknowledged frame separately
                for (int i = base; i < next; i++) {
                    if (acked[i]) continue;

                    long long elapsed =
                        chrono::duration_cast<chrono::milliseconds>(
                            chrono::steady_clock::now() - sentAt[i]
                        ).count();

                    if (elapsed >= 2000) {
                        if (++retries[i] > 5) {
                            cout << "Frame " << i << " failed.\n";
                            closesocket(sock);
                            WSACleanup();
                            return 1;
                        }

                        string frame = to_string(i) + "|" + message[i];
                        sendPacket(sock, frame, receiver);
                        sentAt[i] = chrono::steady_clock::now();
                        cout << "Timeout: resent ONLY frame "
                             << i << "\n";
                    }
                }
            }

            sendPacket(sock, "END", receiver);
            cout << "All frames acknowledged.\n";
        }
    }

    closesocket(sock);
    WSACleanup();
}