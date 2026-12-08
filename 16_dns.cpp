#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;
    string input;
    hostent *host;

    cout << "1. URL to IP\n";
    cout << "2. IP to URL\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1) {
        cout << "Enter URL: ";
        cin >> input;

        if (input.find("://") != string::npos)
            input = input.substr(input.find("://") + 3);

        input = input.substr(0, input.find_first_of("/:?#"));

        host = gethostbyname(input.c_str());

        if (host)
            cout << "IP Address: "
                 << inet_ntoa(*(in_addr*)host->h_addr);
        else
            cout << "Lookup failed";
    }
    else if (choice == 2) {
        cout << "Enter IP Address: ";
        cin >> input;

        unsigned long ip = inet_addr(input.c_str());
        host = gethostbyaddr((char*)&ip, sizeof(ip), AF_INET);

        if (host)
            cout << "Hostname: " << host->h_name;
        else
            cout << "Lookup failed";
    }

    WSACleanup();
    return 0;
}