
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    int choice, type, n;
    char buffer[1024], ip[50];

    cout << "1. Server\n2. Client\n";
    cout << "Enter choice: ";
    cin >> choice;

    cout << "1. Audio Transfer\n2. Video Transfer\n";
    cout << "Enter type: ";
    cin >> type;

    // SERVER
    if (choice == 1)
    {
        addr.sin_addr.s_addr = INADDR_ANY;

        bind(s, (sockaddr*)&addr, sizeof(addr));
        listen(s, 1);

        cout << "Waiting for client...\n";
        SOCKET peer = accept(s, NULL, NULL);

        cout << "Client connected!\n";

        ofstream file(type == 1 ? "received.mp3"
                               : "received.mp4", ios::binary);

        while ((n = recv(peer, buffer, 1024, 0)) > 0)
            file.write(buffer, n);

        file.close();

        if (n == 0 && file)
            cout << "File received successfully!\n";
        else
            cout << "Transfer failed!\n";

        closesocket(peer);
    }

    // CLIENT
    else if (choice == 2)
    {
        cout << "Enter server IP: ";
        cin >> ip;

        addr.sin_addr.s_addr = inet_addr(ip);

        ifstream file(type == 1 ? "audio.mp3"
                               : "video.mp4", ios::binary);

        if (file && connect(s, (sockaddr*)&addr,
                           sizeof(addr)) == 0)
        {
            cout << "Connected to server!\n";

            bool ok = true;

            while (file.read(buffer, 1024) || file.gcount() > 0)
            {
                int total = 0;
                int size = file.gcount();

                while (total < size)
                {
                    n = send(s, buffer + total, size - total, 0);

                    if (n <= 0)
                    {
                        ok = false;
                        break;
                    }

                    total += n;
                }

                if (!ok) break;
            }

            file.close();
            shutdown(s, SD_SEND);

            if (ok)
                cout << "File sent successfully!\n";
            else
                cout << "Transfer failed!\n";
        }
        else
            cout << "File or connection error!\n";
    }

    closesocket(s);
    WSACleanup();

    return 0;
}
