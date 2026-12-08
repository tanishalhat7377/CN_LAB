#include <iostream>
#include <string>
using namespace std;

int main() {
    string bits;
    cout << "Enter binary bits: ";
    cin >> bits;

    cout << "\nUnipolar NRZ waveform\n";
    cout << "Bits: ";
    for (char bit : bits)
        cout << "   " << bit << "    ";
    cout << "\n";

    cout << "High: ";
    for (char bit : bits) {
        if (bit == '1')
            cout << "--------";
        else
            cout << "        ";
    }
    cout << "\n";

    cout << "Zero: ";
    for (char bit : bits) {
        if (bit == '0')
            cout << "--------";
        else
            cout << "        ";
    }
    cout << "\n";

    return 0;
}