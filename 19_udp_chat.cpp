#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <string>
using namespace std;

DWORD WINAPI receiveMsg(LPVOID arg) {
    SOCKET s = *(SOCKET*)arg;
    char buffer[1024];
    int n;

    while ((n = recvfrom(s, buffer, 1023, 0, NULL, NULL)) > 0) {
        buffer[n] = '\0';
        cout << "\nPeer: " << buffer << endl;
    }

    return 0;
}

int main() {
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    int choice;
    cout << "1. Peer 1\n2. Peer 2\nEnter choice: ";
    cin >> choice;
    cin.ignore();

    sockaddr_in local = {}, peer = {};

    local.sin_family = AF_INET;
    local.sin_addr.s_addr = inet_addr("127.0.0.1");
    local.sin_port = htons(choice == 1 ? 9000 : 9001);

    peer.sin_family = AF_INET;
    peer.sin_addr.s_addr = inet_addr("127.0.0.1");
    peer.sin_port = htons(choice == 1 ? 9001 : 9000);

    bind(s, (sockaddr*)&local, sizeof(local));

    HANDLE t = CreateThread(NULL, 0, receiveMsg, &s, 0, NULL);

    cout << "Start chatting:\n";
    string msg;

    while (true) {
        getline(cin, msg);

        if (msg == "exit")
            break;

        if (!msg.empty())
            sendto(s, msg.c_str(), msg.size(), 0,
                   (sockaddr*)&peer, sizeof(peer));
    }

    closesocket(s);
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);

    WSACleanup();
    return 0;
}