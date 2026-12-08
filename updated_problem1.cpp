#include <iostream>
#include <string>
#include <algorithm>
#include <limits>
using namespace std;

// Change High to Low or Low to High
char flip(char level) {
    if (level == 'H')
        return 'L';
    return 'H';
}

// Draw the stepped signal diagram
void drawWave(string name, string bits, string levels) {
    string active = "HZL";  // Always display all three levels

    int width = 4 * levels.length() + 1;
    int height = 2 * active.length() - 1;
    string rows[5];

    for (int r = 0; r < height; r++)
        rows[r] = string(width, ' ');

    for (int i = 0; i < levels.length(); i++) {
        int current = 2 * active.find(levels[i]);
        int position = 4 * i;

        // Horizontal signal for this half-bit
        for (int x = position + 1; x <= position + 3; x++)
            rows[current][x] = '-';

        if (i == 0) {
            rows[current][0] = '-';
        } else {
            int previous = 2 * active.find(levels[i - 1]);

            if (previous == current) {
                rows[current][position] = '-';
            } else {
                // Join the old and new levels
                int start = min(previous, current);
                int end = max(previous, current);

                rows[previous][position] = '+';
                rows[current][position] = '+';

                for (int r = start + 1; r < end; r++)
                    rows[r][position] = '|';
            }
        }
    }

    int last = 2 * active.find(levels.back());
    rows[last][width - 1] = '-';

    cout << "\n" << name << "\n";

    // Bit intervals
    cout << "Bit  ";
    for (char bit : bits)
        cout << "|   " << bit << "   ";
    cout << "|\n";

    // Signal diagram: H, Z, and L are always shown
    for (int r = 0; r < height; r++) {
        if (r % 2 == 0)
            cout << active[r / 2] << "    ";
        else
            cout << "     ";

        cout << rows[r] << "\n";
    }
}

int main() {
    string bits;

    cout << "Enter binary bits: ";
    cin >> bits;

    if (bits.empty() || bits.find_first_not_of("01") != string::npos) {
        cout << "Please enter only 0s and 1s.\n";
        return 0;
    }

    string unipolar = "";
    string polar = "";
    string nrzi = "";
    string bipolar = "";
    string manchester = "";
    string differential = "";

    char nrziLevel = 'L';  // Initial NRZ-I level
    char nextOne = 'H';    // First AMI pulse is high
    char diffLevel = 'L';  // Initial Differential Manchester level

    for (char bit : bits) {
        // 1. Unipolar NRZ: 1 = H, 0 = Z
        char uni = (bit == '1') ? 'H' : 'Z';
        unipolar += uni;
        unipolar += uni;

        // 2. Polar NRZ: 1 = H, 0 = L
        char pol = (bit == '1') ? 'H' : 'L';
        polar += pol;
        polar += pol;

        // 3. NRZ Inverted: 1 changes the level at the start
        if (bit == '1')
            nrziLevel = flip(nrziLevel);

        nrzi += nrziLevel;
        nrzi += nrziLevel;

        // 4. Bipolar AMI: 0 = Z; 1 alternates H, L, H...
        if (bit == '0') {
            bipolar += "ZZ";
        } else {
            bipolar += nextOne;
            bipolar += nextOne;
            nextOne = flip(nextOne);
        }

        // 5. Manchester: 1 = HL, 0 = LH
        if (bit == '1')
            manchester += "HL";
        else
            manchester += "LH";

        // 6. Differential Manchester:
        // 0 changes at the start; every bit changes in the middle
        if (bit == '0')
            diffLevel = flip(diffLevel);

        differential += diffLevel;  // First half

        diffLevel = flip(diffLevel);
        differential += diffLevel;  // Second half
    }

    drawWave("1. Unipolar NRZ", bits, unipolar);
    drawWave("2. Polar NRZ", bits, polar);
    drawWave("3. NRZ Inverted", bits, nrzi);
    drawWave("4. Bipolar AMI", bits, bipolar);
    drawWave("5. Manchester", bits, manchester);
    drawWave("6. Differential Manchester", bits, differential);

    cout << "\nH = High, Z = Zero, L = Low";
    cout << "\n+ and | show a signal transition.\n";

    cout << "\nPress Enter to close...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();

    return 0;
}