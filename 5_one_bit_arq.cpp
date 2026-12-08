#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;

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
            char expected = '0';
            bool skipFirstAck = true;
            string message;

            cout << "Waiting on UDP port 5000...\n";

            while (true) {
                char buffer[100];
                sockaddr_in sender = {};
                int senderSize = sizeof(sender);

                int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 (sockaddr*)&sender, &senderSize);
                if (n == SOCKET_ERROR) break;

                string frame(buffer, n);
                if (frame == "END") break;
                if (frame.size() != 2) continue;

                char sequence = frame[0];
                cout << "Received: " << frame << "\n";

                if (sequence == expected) {
                    message += frame[1];
                    expected = (expected == '0') ? '1' : '0';

                    if (skipFirstAck) {
                        skipFirstAck = false;
                        cout << "Simulating lost ACK.\n";
                        continue;
                    }
                } else {
                    cout << "Duplicate frame ignored.\n";
                }

                string ack = "A";
                ack += sequence;
                sendto(sock, ack.c_str(), ack.size(), 0,
                       (sockaddr*)&sender, senderSize);
                cout << "Sent: " << ack << "\n";
            }

            cout << "Complete message: " << message << "\n";
        }
    }
    else if (choice == 2) {
        string message, ip;
        cout << "Enter message without spaces: ";
        cin >> message;
        cout << "Receiver IP (127.0.0.1 for same PC): ";
        cin >> ip;

        sockaddr_in receiver = {};
        receiver.sin_family = AF_INET;
        receiver.sin_port = htons(PORT);
        receiver.sin_addr.s_addr = inet_addr(ip.c_str());

        int timeout = 2000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   (char*)&timeout, sizeof(timeout));

        char sequence = '0';

        for (char letter : message) {
            string frame;
            frame += sequence;
            frame += letter;
            bool acknowledged = false;

            for (int attempt = 1; attempt <= 5; attempt++) {
                cout << "Sending " << frame
                     << " (attempt " << attempt << ")\n";

                sendto(sock, frame.c_str(), frame.size(), 0,
                       (sockaddr*)&receiver, sizeof(receiver));

                char buffer[10];
                sockaddr_in from = {};
                int fromSize = sizeof(from);

                int n = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 (sockaddr*)&from, &fromSize);

                if (n != SOCKET_ERROR &&
                    string(buffer, n) == string("A") + sequence) {
                    cout << "ACK received.\n";
                    acknowledged = true;
                    break;
                }

                cout << "ACK timeout. Retransmitting.\n";
            }

            if (!acknowledged) {
                cout << "Transmission stopped.\n";
                closesocket(sock);
                WSACleanup();
                return 1;
            }

            sequence = (sequence == '0') ? '1' : '0';
        }

        sendto(sock, "END", 3, 0,
               (sockaddr*)&receiver, sizeof(receiver));
        cout << "Message sent successfully.\n";
    }

    closesocket(sock);
    WSACleanup();
}