#include <iostream>
#include <winsock2.h>
#include <windows.h>
#include <string>
using namespace std;

DWORD WINAPI receiveMsg(LPVOID arg) {
    SOCKET s = *(SOCKET*)arg;
    char buffer[1024];
    int n;

    while ((n = recv(s, buffer, 1023, 0)) > 0) {
        buffer[n] = '\0';
        cout << "\nPeer: " << buffer << endl;
    }

    return 0;
}

int main() {
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    int choice;
    cout << "1. Server\n2. Client\nEnter choice: ";
    cin >> choice;
    cin.ignore();

    SOCKET chat;

    if (choice == 1) {
        bind(s, (sockaddr*)&addr, sizeof(addr));
        listen(s, 1);
        cout << "Waiting for client...\n";
        chat = accept(s, NULL, NULL);
    } else {
        connect(s, (sockaddr*)&addr, sizeof(addr));
        chat = s;
    }

    cout << "Connected! Start chatting.\n";

    HANDLE t = CreateThread(NULL, 0, receiveMsg, &chat, 0, NULL);

    string msg;

    while (true) {
        getline(cin, msg);

        if (msg == "exit")
            break;

        send(chat, msg.c_str(), msg.size(), 0);
    }

    shutdown(chat, SD_BOTH);
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);

    closesocket(chat);

    if (choice == 1)
        closesocket(s);

    WSACleanup();
    return 0;
}