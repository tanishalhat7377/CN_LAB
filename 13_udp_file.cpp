
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);

    int choice, n;
    char buffer[1024], ip[50];

    string files[] = {
        "script.py", "text.txt", "audio.mp3", "video.mp4"
    };

    cout << "1. Receiver\n2. Sender\n";
    cout << "Enter choice: ";
    cin >> choice;

    // RECEIVER
    if (choice == 1)
    {
        addr.sin_addr.s_addr = INADDR_ANY;
        bind(s, (sockaddr*)&addr, sizeof(addr));

        cout << "Waiting for files...\n";

        for (int i = 0; i < 4; i++)
        {
            ofstream file("received_" + files[i], ios::binary);

            while ((n = recvfrom(s, buffer, 1024, 0,
                                 NULL, NULL)) > 0)
            {
                file.write(buffer, n);
            }

            file.close();

            if (n == SOCKET_ERROR)
            {
                cout << "Transfer failed!\n";
                break;
            }

            cout << files[i] << " received!\n";
        }
    }

    // SENDER
    else if (choice == 2)
    {
        cout << "Enter receiver IP: ";
        cin >> ip;

        addr.sin_addr.s_addr = inet_addr(ip);

        for (int i = 0; i < 4; i++)
        {
            ifstream file(files[i], ios::binary);

            if (!file)
            {
                cout << files[i] << " not found!\n";
                break;
            }

            while (file.read(buffer, 1024) || file.gcount() > 0)
            {
                sendto(s, buffer, file.gcount(), 0,
                       (sockaddr*)&addr, sizeof(addr));

                Sleep(2);
            }

            // Empty packet indicates end of file
            sendto(s, buffer, 0, 0,
                   (sockaddr*)&addr, sizeof(addr));

            file.close();

            cout << files[i] << " sent!\n";
            Sleep(100);
        }
    }

    closesocket(s);
    WSACleanup();

    return 0;
}
