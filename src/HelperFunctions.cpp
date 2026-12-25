#include "../include/HelperFunctions.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

vector<string> readNMEALogs(const string& fileName) {
    vector<string> nmeaLogs;
    ifstream file(fileName);
    if (!file.is_open()) {
        cerr << "Error opening NMEA logs file: " << fileName << endl;
        return nmeaLogs;
    }

    string line;
    while (getline(file, line)) {
        trimWhitespace(line);
        if (line.empty()) continue;
        nmeaLogs.push_back(line);
    }
    return nmeaLogs;
}

string stripChecksum(const string& nmeaLog) {
    size_t asteriskPos = nmeaLog.find('*');
    if (asteriskPos != string::npos) {
        return nmeaLog.substr(0, asteriskPos);
    }
    return nmeaLog;
}

string extractMessageID(const string& nmeaLog) {
    size_t dollarPos = nmeaLog.find('$');
    size_t commaPos = nmeaLog.find(',');

    if (dollarPos == string::npos || commaPos == string::npos || commaPos <= dollarPos + 1) {
        return "UNKNOWN";
    }

    string address = nmeaLog.substr(dollarPos + 1, commaPos - dollarPos - 1);

    // Do not misroute proprietary sentences ($P...) as standard 3-letter sentence IDs
    if (address[0] == 'P') {
        return address;
    }

    // Standard NMEA 0183 address: 2-char talker ID + 3-char sentence formatter
    if (address.length() == 5) {
        return address.substr(2, 3);
    }
    return "UNKNOWN";
}

vector<string> splitByDelimiter(const string& str, char delimiter) {
    vector<string> tokens;
    stringstream ss(str);
    string token;

    while (getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    if (!str.empty() && str.back() == delimiter) {
        tokens.push_back("");
    }

    return tokens;
}

void trimWhitespace(string& str) {
    auto isSpace = [](unsigned char ch) { return std::isspace(ch) != 0; };
    str.erase(str.begin(), find_if_not(str.begin(), str.end(), isSpace));
    str.erase(find_if_not(str.rbegin(), str.rend(), isSpace).base(), str.end());
}

bool validateChecksum(const string& nmeaLog) {
    if (nmeaLog.size() < 4 || nmeaLog[0] != '$') {
        return false;
    }

    size_t asteriskPos = nmeaLog.find('*');
    if (asteriskPos == string::npos || asteriskPos < 2 || asteriskPos + 3 != nmeaLog.size()) {
        return false;
    }

    unsigned char hi = static_cast<unsigned char>(nmeaLog[asteriskPos + 1]);
    unsigned char lo = static_cast<unsigned char>(nmeaLog[asteriskPos + 2]);
    if (!std::isxdigit(hi) || !std::isxdigit(lo)) {
        return false;
    }

    unsigned int calculatedChecksum = 0;
    for (size_t i = 1; i < asteriskPos; ++i) {
        calculatedChecksum ^= static_cast<unsigned char>(nmeaLog[i]);
    }

    try {
        unsigned int providedChecksum = static_cast<unsigned int>(
            stoi(nmeaLog.substr(asteriskPos + 1, 2), nullptr, 16)
        );
        return calculatedChecksum == providedChecksum;
    } catch (...) {
        return false;
    }
}