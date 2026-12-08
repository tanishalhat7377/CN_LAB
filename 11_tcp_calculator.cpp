
#include <iostream>
#include <winsock2.h>
#include <cmath>
#include <cstdio>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);

    int choice, type;
    double a, b, result = 0;
    char op, buffer[1024] = {};

    cout << "1. Server\n2. Client\n";
    cout << "Enter choice: ";
    cin >> choice;

    // SERVER
    if (choice == 1)
    {
        addr.sin_addr.s_addr = INADDR_ANY;
        bind(s, (sockaddr*)&addr, sizeof(addr));
        listen(s, 1);

        cout << "Waiting for client...\n";
        SOCKET peer = accept(s, NULL, NULL);
        cout << "Client connected!\n";

        // Receive complete request
        int n, total = 0;
        while ((n = recv(peer, buffer + total,
                         1023 - total, 0)) > 0)
            total += n;

        buffer[total] = '\0';
        cout << "Request: " << buffer << endl;

        sscanf(buffer, "%d %c %lf %lf", &type, &op, &a, &b);

        bool valid = true;

        // Arithmetic calculator
        if (type == 1)
        {
            switch (op)
            {
                case '+': result = a + b; break;
                case '-': result = a - b; break;
                case '*': result = a * b; break;
                case '/':
                    if (b != 0) result = a / b;
                    else valid = false;
                    break;
                default: valid = false;
            }
        }

        // Trigonometry calculator
        else if (type == 2)
        {
            double rad = a * acos(-1.0) / 180.0;

            switch (op)
            {
                case 's': result = sin(rad); break;
                case 'c': result = cos(rad); break;
                case 't':
                    if (fabs(cos(rad)) < 1e-10)
                        valid = false;
                    else result = tan(rad);
                    break;
                default: valid = false;
            }
        }
        else valid = false;

        if (valid)
            sprintf(buffer, "Result: %.4f", result);
        else
            sprintf(buffer, "Invalid operation!");

        send(peer, buffer, strlen(buffer), 0);
        cout << buffer << endl;

        closesocket(peer);
    }

    // CLIENT
    else if (choice == 2)
    {
        char ip[50];

        cout << "Enter server IP: ";
        cin >> ip;
        addr.sin_addr.s_addr = inet_addr(ip);

        connect(s, (sockaddr*)&addr, sizeof(addr));

        cout << "1. Arithmetic\n2. Trigonometry\n";
        cout << "Enter type: ";
        cin >> type;

        if (type == 1)
        {
            cout << "Enter operation (+,-,*,/): ";
            cin >> op;
            cout << "Enter two numbers: ";
            cin >> a >> b;
        }
        else
        {
            cout << "s = sin, c = cos, t = tan\n";
            cout << "Enter operation: ";
            cin >> op;
            cout << "Enter angle in degrees: ";
            cin >> a;
            b = 0;
        }

        sprintf(buffer, "%d %c %lf %lf", type, op, a, b);

        send(s, buffer, strlen(buffer), 0);
        shutdown(s, SD_SEND);

        int n;
        while ((n = recv(s, buffer, 1023, 0)) > 0)
        {
            buffer[n] = '\0';
            cout << buffer;
        }
        cout << endl;
    }

    closesocket(s);
    WSACleanup();

    return 0;
}
