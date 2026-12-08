#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;

bool parityPosition(int i) {
    return i == 1 || i == 2 || i == 4 || i == 8;
}

string encode(string data) {
    int n = data.size() + 4;
    string code(n + 1, '0');  // Position 0 is unused

    int j = 0;
    for (int i = 1; i <= n; i++)
        if (!parityPosition(i))
            code[i] = data[j++];

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;
        for (int i = 1; i <= n; i++)
            if (i & p) parity ^= code[i] - '0';
        code[p] = char('0' + parity);
    }

    return code.substr(1);
}

void decode(string code) {
    int n = code.size();
    int error = 0;

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;
        for (int i = 1; i <= n; i++)
            if (i & p) parity ^= code[i - 1] - '0';
        if (parity) error += p;
    }

    cout << "Received code: " << code << "\n";
    cout << "Syndrome: " << error << "\n";

    if (error > n) {
        cout << "Cannot correct this code.\n";
        return;
    }

    if (error != 0) {
        cout << "Error at bit position " << error << "\n";
        code[error - 1] = (code[error - 1] == '0') ? '1' : '0';
    } else {
        cout << "No error detected.\n";
    }

    string data;
    for (int i = 1; i <= n; i++)
        if (!parityPosition(i))
            data += code[i - 1];

    cout << "Corrected code: " << code << "\n";
    cout << "ASCII data bits: " << data << "\n";
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    int choice;
    cout << "1. Receiver\n2. Sender\nChoose: ";
    cin >> choice;

    if (choice == 1) {
        sockaddr_in address = {};
        address.sin_family = AF_INET;
        address.sin_port = htons(PORT);
        address.sin_addr.s_addr = INADDR_ANY;

        if (bind(sock, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
            cout << "Port 5000 is already in use.\n";
        } else {
            cout << "Waiting on UDP port 5000...\n";

            char buffer[100];
            sockaddr_in sender = {};
            int senderSize = sizeof(sender);

            int count = recvfrom(sock, buffer, 99, 0,
                                 (sockaddr*)&sender, &senderSize);

            if (count > 0) {
                string code(buffer, count);
                if ((code.size() == 11 || code.size() == 12) &&
                    code.find_first_not_of("01") == string::npos)
                    decode(code);
                else
                    cout << "Invalid code received.\n";
            }
        }
    }
    else if (choice == 2) {
        string data, ip;
        int flip;

        cout << "Enter 7 or 8 ASCII bits: ";
        cin >> data;

        if ((data.size() != 7 && data.size() != 8) ||
            data.find_first_not_of("01") != string::npos) {
            cout << "Enter exactly 7 or 8 bits (0 and 1 only).\n";
        } else {
            string code = encode(data);
            cout << "Hamming code: " << code << "\n";

            cout << "Bit position to flip (0 for no error): ";
            cin >> flip;

            if (flip < 0 || flip > (int)code.size()) {
                cout << "Invalid bit position.\n";
            } else {
                if (flip != 0)
                    code[flip - 1] = (code[flip - 1] == '0') ? '1' : '0';

                cout << "Code sent: " << code << "\n";
                cout << "Receiver IP (127.0.0.1 for same PC): ";
                cin >> ip;

                sockaddr_in receiver = {};
                receiver.sin_family = AF_INET;
                receiver.sin_port = htons(PORT);
                receiver.sin_addr.s_addr = inet_addr(ip.c_str());

                sendto(sock, code.c_str(), code.size(), 0,
                       (sockaddr*)&receiver, sizeof(receiver));
                cout << "Sent.\n";
            }
        }
    }

    closesocket(sock);
    WSACleanup();
}