#include <iostream>
#include <string>
using namespace std;

// Change H to L or L to H
char flip(char level) {
    if (level == 'H')
        return 'L';
    return 'H';
}

// Draw a waveform from its half-bit levels
void drawWave(string name, string bits, string levels) {
    int width = 3 * levels.length() + 1;
    string rows[3] = {
        string(width, ' '),  // High row
        string(width, ' '),  // Zero row
        string(width, ' ')   // Low row
    };

    for (int i = 0; i < levels.length(); i++) {
        int current;

        if (levels[i] == 'H')
            current = 0;
        else if (levels[i] == 'Z')
            current = 1;
        else
            current = 2;

        int position = 3 * i;

        // Horizontal signal during this half-bit
        rows[current][position + 1] = '-';
        rows[current][position + 2] = '-';

        if (i == 0) {
            rows[current][0] = '-';
        } else {
            int previous;

            if (levels[i - 1] == 'H')
                previous = 0;
            else if (levels[i - 1] == 'Z')
                previous = 1;
            else
                previous = 2;

            // Draw the boundary between two half-bits
            if (previous == current) {
                rows[current][position] = '-';
            } else {
                int start = min(previous, current);
                int end = max(previous, current);

                for (int r = start; r <= end; r++)
                    rows[r][position] = '|';
            }
        }
    }

    // Finish the last horizontal line
    int last;
    if (levels.back() == 'H')
        last = 0;
    else if (levels.back() == 'Z')
        last = 1;
    else
        last = 2;

    rows[last][width - 1] = '-';

    cout << "\n" << name << "\n";
    cout << "Bit  ";
    for (char bit : bits)
        cout << "  " << bit << "   ";
    cout << "\n";

    cout << "H    " << rows[0] << "\n";
    cout << "Z    " << rows[1] << "\n";
    cout << "L    " << rows[2] << "\n";
}

int main() {
    string bits;
    cout << "Enter binary bits: ";
    cin >> bits;

    // Accept only 0 and 1
    if (bits.empty() || bits.find_first_not_of("01") != string::npos) {
        cout << "Please enter only 0s and 1s.\n";
        return 0;
    }

    string unipolar, polar, nrzi, bipolar, manchester, differential;

    char nrziLevel = 'L';  // Initial level for NRZ-I
    char nextOne = 'H';    // First 1 in Bipolar AMI is high
    char diffLevel = 'L';  // Initial level for Differential Manchester

    for (char bit : bits) {
        // 1. Unipolar NRZ
        char uni = (bit == '1') ? 'H' : 'Z';
        unipolar += uni;
        unipolar += uni;

        // 2. Polar NRZ
        char pol = (bit == '1') ? 'H' : 'L';
        polar += pol;
        polar += pol;

        // 3. NRZ Inverted: change level at start of a 1
        if (bit == '1')
            nrziLevel = flip(nrziLevel);
        nrzi += nrziLevel;
        nrzi += nrziLevel;

        // 4. Bipolar AMI: successive 1s alternate H and L
        if (bit == '0') {
            bipolar += "ZZ";
        } else {
            bipolar += nextOne;
            bipolar += nextOne;
            nextOne = flip(nextOne);
        }

        // 5. Manchester: transition in the middle
        if (bit == '1')
            manchester += "HL";
        else
            manchester += "LH";

        // 6. Differential Manchester:
        // 0 = transition at start; every bit = transition in middle
        if (bit == '0')
            diffLevel = flip(diffLevel);

        differential += diffLevel;       // First half
        diffLevel = flip(diffLevel);
        differential += diffLevel;       // Second half
    }

    drawWave("1. Unipolar NRZ", bits, unipolar);
    drawWave("2. Polar NRZ", bits, polar);
    drawWave("3. NRZ Inverted", bits, nrzi);
    drawWave("4. Bipolar AMI", bits, bipolar);
    drawWave("5. Manchester", bits, manchester);
    drawWave("6. Differential Manchester", bits, differential);

    return 0;
}