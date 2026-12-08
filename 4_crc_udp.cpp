#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;

string remainder(string bits, string generator) {
    int g = generator.size();

    for (int i = 0; i <= (int)bits.size() - g; i++) {
        if (bits[i] == '1') {
            for (int j = 0; j < g; j++)
                bits[i + j] = (bits[i + j] == generator[j]) ? '0' : '1';
        }
    }
    return bits.substr(bits.size() - (g - 1));
}

bool binary(string s) {
    return !s.empty() && s.find_first_not_of("01") == string::npos;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    int choice;
    cout << "1. Receiver\n2. Sender\nChoose: ";
    cin >> choice;

    if (choice == 1) {
        string generator;
        cout << "Enter generator (example 1101): ";
        cin >> generator;

        sockaddr_in local = {};
        local.sin_family = AF_INET;
        local.sin_port = htons(PORT);
        local.sin_addr.s_addr = INADDR_ANY;

        if (!binary(generator) || generator.size() < 2 ||
            generator[0] != '1' || generator.back() != '1') {
            cout << "Invalid generator.\n";
        }
        else if (bind(sock, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
            cout << "Port 5000 is already in use.\n";
        }
        else {
            cout << "Waiting on UDP port 5000...\n";

            while (true) {
                char buffer[1000];
                sockaddr_in sender = {};
                int senderSize = sizeof(sender);

                int count = recvfrom(sock, buffer, sizeof(buffer), 0,
                                     (sockaddr*)&sender, &senderSize);
                if (count == SOCKET_ERROR) break;

                string code(buffer, count);
                cout << "\nReceived: " << code << "\n";

                if (!binary(code) || code.size() < generator.size() ||
                    remainder(code, generator).find('1') != string::npos) {
                    cout << "CRC error detected. Sending NACK.\n";
                    sendto(sock, "NACK", 4, 0,
                           (sockaddr*)&sender, senderSize);
                } else {
                    cout << "Remainder: " << remainder(code, generator) << "\n";
                    cout << "Recovered data: "
                         << code.substr(0, code.size() - generator.size() + 1)
                         << "\nSending ACK.\n";
                    sendto(sock, "ACK", 3, 0,
                           (sockaddr*)&sender, senderSize);
                    break;
                }
            }
        }
    }
    else if (choice == 2) {
        string data, generator, ip;
        int flip;

        cout << "Enter binary data: ";
        cin >> data;
        cout << "Enter generator (example 1101): ";
        cin >> generator;

        if (!binary(data) || !binary(generator) ||
            generator.size() < 2 || generator[0] != '1' ||
            generator.back() != '1') {
            cout << "Invalid data or generator.\n";
        }
        else {
            string code = data +
                remainder(data + string(generator.size() - 1, '0'),
                          generator);

            cout << "Correct codeword: " << code << "\n";
            cout << "Bit to flip on first send (0 for no error): ";
            cin >> flip;
            cout << "Receiver IP (127.0.0.1 for same PC): ";
            cin >> ip;

            if (flip < 0 || flip > (int)code.size()) {
                cout << "Invalid bit position.\n";
            }
            else {
                sockaddr_in receiver = {};
                receiver.sin_family = AF_INET;
                receiver.sin_port = htons(PORT);
                receiver.sin_addr.s_addr = inet_addr(ip.c_str());

                int timeout = 3000;
                setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                           (char*)&timeout, sizeof(timeout));

                for (int attempt = 1; attempt <= 2; attempt++) {
                    string sentCode = code;
                    if (attempt == 1 && flip != 0)
                        sentCode[flip - 1] =
                            (sentCode[flip - 1] == '0') ? '1' : '0';

                    cout << "Sending: " << sentCode << "\n";
                    sendto(sock, sentCode.c_str(), sentCode.size(), 0,
                           (sockaddr*)&receiver, sizeof(receiver));

                    char reply[10];
                    sockaddr_in from = {};
                    int fromSize = sizeof(from);
                    int count = recvfrom(sock, reply, sizeof(reply), 0,
                                         (sockaddr*)&from, &fromSize);

                    if (count == SOCKET_ERROR) {
                        cout << "No reply. Check that receiver is running.\n";
                        break;
                    }

                    string response(reply, count);
                    cout << "Reply: " << response << "\n";
                    if (response == "ACK") break;
                }
            }
        }
    }

    closesocket(sock);
    WSACleanup();
}