
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

// Send or receive complete data
bool transfer(SOCKET s, char* b, int size, bool sending)
{
    while (size > 0)
    {
        int n = sending ? send(s, b, size, 0)
                        : recv(s, b, size, 0);
        if (n <= 0) return false;
        b += n;
        size -= n;
    }
    return true;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    int choice, n;
    char buffer[1024] = {}, hello[] = "Hello";

    cout << "1. Server (Peer 1)\n2. Client (Peer 2)\n";
    cout << "Enter choice: ";
    cin >> choice;

    // SERVER
    if (choice == 1)
    {
        addr.sin_addr.s_addr = INADDR_ANY;
        bind(s, (sockaddr*)&addr, sizeof(addr));
        listen(s, 1);

        cout << "Waiting for peer...\n";
        SOCKET peer = accept(s, NULL, NULL);
        cout << "Peer connected!\n";

        // Hello communication
        transfer(peer, buffer, 5, false);
        cout << "Received: " << buffer << endl;
        transfer(peer, hello, 5, true);
        cout << "Hello sent\n";

        // File receiving
        ofstream file("received.txt", ios::binary);

        while ((n = recv(peer, buffer, 1024, 0)) > 0)
            file.write(buffer, n);

        file.close();

        if (n == 0 && file)
            cout << "File received successfully!\n";

        closesocket(peer);
    }

    // CLIENT
    else if (choice == 2)
    {
        char ip[50];
        cout << "Enter server IP: ";
        cin >> ip;

        addr.sin_addr.s_addr = inet_addr(ip);

        ifstream file("send.txt", ios::binary);

        if (file && connect(s, (sockaddr*)&addr, sizeof(addr)) == 0)
        {
            cout << "Connected to peer!\n";

            // Hello communication
            transfer(s, hello, 5, true);
            cout << "Hello sent\n";
            transfer(s, buffer, 5, false);
            cout << "Received: " << buffer << endl;

            // File sending
            bool ok = true;
            while (file.read(buffer, 1024) || file.gcount() > 0)
                if (!transfer(s, buffer, file.gcount(), true))
                {
                    ok = false;
                    break;
                }

            file.close();
            shutdown(s, SD_SEND);

            if (ok)
                cout << "File data sent successfully!\n";
        }
        else
            cout << "File or connection error!\n";
    }

    closesocket(s);
    WSACleanup();
    return 0;
}
