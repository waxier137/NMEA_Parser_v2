#ifndef NMEA_PARSER_H
#define NMEA_PARSER_H

#include "NMEADefinitions.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

class NMEAParser {
private:
    using Handler = std::function<std::unique_ptr<NMEAMessage>(const std::vector<std::string>&)>;
    std::map<std::string, Handler> dispatcher;

    std::unique_ptr<NMEAMessage> parseDTM(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGBS(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGGA(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGLL(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGNS(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGRS(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGSA(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGST(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseGSV(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseRMC(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseTXT(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseVLW(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseVTG(const std::vector<std::string>& fields);
    std::unique_ptr<NMEAMessage> parseZDA(const std::vector<std::string>& fields);

public:
    NMEAParser() {
        dispatcher["DTM"] = [this](const auto& f) { return parseDTM(f); };
        dispatcher["GBS"] = [this](const auto& f) { return parseGBS(f); };
        dispatcher["GGA"] = [this](const auto& f) { return parseGGA(f); };
        dispatcher["GLL"] = [this](const auto& f) { return parseGLL(f); };
        dispatcher["GNS"] = [this](const auto& f) { return parseGNS(f); };
        dispatcher["GRS"] = [this](const auto& f) { return parseGRS(f); };
        dispatcher["GSA"] = [this](const auto& f) { return parseGSA(f); };
        dispatcher["GST"] = [this](const auto& f) { return parseGST(f); };
        dispatcher["GSV"] = [this](const auto& f) { return parseGSV(f); };
        dispatcher["RMC"] = [this](const auto& f) { return parseRMC(f); };
        dispatcher["TXT"] = [this](const auto& f) { return parseTXT(f); };
        dispatcher["VLW"] = [this](const auto& f) { return parseVLW(f); };
        dispatcher["VTG"] = [this](const auto& f) { return parseVTG(f); };
        dispatcher["ZDA"] = [this](const auto& f) { return parseZDA(f); };
    }

    std::unique_ptr<NMEAMessage> processSentence(const std::string& msgId,
                                                 const std::vector<std::string>& fields);
};

std::string parseLonData(const std::string& lon);
std::string parseLatData(const std::string& lat);
std::string parseDateData(const std::string& date);
std::string parseTimeData(const std::string& time);

#endif