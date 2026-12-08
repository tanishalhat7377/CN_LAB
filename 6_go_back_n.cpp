#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;
const int WINDOW = 3;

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

                size_t separator = packet.find('|');
                if (separator == string::npos) continue;

                int number = stoi(packet.substr(0, separator));
                char letter = packet[separator + 1];

                if (number == expected) {
                    message += letter;
                    expected++;
                    cout << "Accepted frame " << number << ": "
                         << letter << "\n";
                } else {
                    cout << "Discarded out-of-order frame "
                         << number << "\n";
                }

                // ACK the last frame accepted in order
                string ack = "A" + to_string(expected - 1);
                sendPacket(sock, ack, sender);
                cout << "Sent cumulative ACK " << ack << "\n";
            }

            cout << "Complete message: " << message << "\n";
        }
    }
    else if (choice == 2) {
        string message, ip;
        cout << "Enter message without spaces (at least 4 letters): ";
        cin >> message;
        cout << "Receiver IP (127.0.0.1 for same PC): ";
        cin >> ip;

        if (message.size() < 4) {
            cout << "Enter at least 4 letters.\n";
        } else {
            sockaddr_in receiver = {};
            receiver.sin_family = AF_INET;
            receiver.sin_port = htons(PORT);
            receiver.sin_addr.s_addr = inet_addr(ip.c_str());

            int timeout = 2000;
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                       (char*)&timeout, sizeof(timeout));

            int base = 0;       // First unacknowledged frame
            int next = 0;       // Next new frame to send
            int retries = 0;

            while (base < (int)message.size()) {
                // Send new frames until the window is full
                while (next < (int)message.size() &&
                       next < base + WINDOW) {
                    string frame = to_string(next) + "|" + message[next];

                    if (next == 2) {
                        cout << "Simulated loss of frame 2\n";
                        // Skip sending it the first time
                    } else {
                        sendPacket(sock, frame, receiver);
                        cout << "Sent " << frame << "\n";
                    }
                    next++;
                }

                char buffer[100];
                sockaddr_in from = {};
                int fromSize = sizeof(from);

                int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 (sockaddr*)&from, &fromSize);

                if (n == SOCKET_ERROR) {
                    retries++;
                    if (retries > 5) {
                        cout << "Too many timeouts. Stopping.\n";
                        break;
                    }

                    cout << "TIMEOUT: retransmitting frames "
                         << base << " to " << next - 1 << "\n";

                    // Go-Back-N: resend every unacknowledged frame
                    for (int i = base; i < next; i++) {
                        string frame = to_string(i) + "|" + message[i];
                        sendPacket(sock, frame, receiver);
                        cout << "Resent " << frame << "\n";
                    }
                } else {
                    string ack(buffer, n);
                    if (ack[0] == 'A') {
                        int acknowledged = stoi(ack.substr(1));
                        cout << "Received " << ack << "\n";

                        if (acknowledged >= base &&
                            acknowledged < next) {
                            base = acknowledged + 1;
                            retries = 0;
                        }
                    }
                }
            }

            if (base == (int)message.size()) {
                sendPacket(sock, "END", receiver);
                cout << "All frames acknowledged.\n";
            }
        }
    }

    closesocket(sock);
    WSACleanup();
}