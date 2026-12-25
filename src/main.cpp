#include "../include/HelperFunctions.h"
#include "../include/NMEADefinitions.h"
#include "../include/NMEAExporter.h"
#include "../include/NMEAParser.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

static string resolveInputPath(int argc, char* argv[]) {
    if (argc > 1) {
        return argv[1];
    }
    if (filesystem::exists("data/nmea_logs.txt")) {
        return "data/nmea_logs.txt";
    }
    return "../data/nmea_logs.txt";
}

int main(int argc, char* argv[]) {
    vector<unique_ptr<NMEAMessage>> validMessages;
    vector<string> errorMessages;

    string nmeaLogsFileName = resolveInputPath(argc, argv);
    cout << "Reading logs from: " << nmeaLogsFileName << endl;
    vector<string> nmeaLogs = readNMEALogs(nmeaLogsFileName);

    if (nmeaLogs.empty()) {
        cerr << "No logs found or file could not be opened." << endl;
        return 1;
    }

    NMEAParser parser;

    for (const string& rawLog : nmeaLogs) {
        if (!validateChecksum(rawLog)) {
            errorMessages.push_back("Checksum Failed: " + rawLog);
            continue;
        }

        string payload = stripChecksum(rawLog);
        vector<string> fields = splitByDelimiter(payload, ',');
        string msgId = extractMessageID(payload);

        unique_ptr<NMEAMessage> parsedMessage = parser.processSentence(msgId, fields);
        if (parsedMessage) {
            validMessages.push_back(std::move(parsedMessage));
        } else {
            errorMessages.push_back("Unsupported or Malformed Message: " + rawLog);
        }
    }

    cout << "Successfully parsed " << validMessages.size() << " messages." << endl;
    cout << "Found " << errorMessages.size() << " error logs." << endl;

    exportParsedMessagesToCSV(validMessages, "parsed_messages.csv");
    exportErrorLogsToCSV(errorMessages, "error_logs.csv");
    exportParsedMessagesToKML(validMessages, "parsed_messages.kml");

    return 0;
}