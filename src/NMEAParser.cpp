#include "../include/NMEAParser.h"
#include "../include/HelperFunctions.h"
#include "../include/NMEADefinitions.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

CHAR getChar(const string& str) {
    return str.empty() ? '\0' : str[0];
}

FLOAT getFloat(const string& str) {
    if (str.empty()) return 0.0f;
    size_t pos = 0;
    float val = stof(str, &pos);
    if (pos != str.size()) {
        throw invalid_argument("Invalid float token: " + str);
    }
    return val;
}

INT getInt(const string& str, int base = 10) {
    if (str.empty()) return 0;
    size_t pos = 0;
    int val = stoi(str, &pos, base);
    if (pos != str.size()) {
        throw invalid_argument("Invalid integer token: " + str);
    }
    return val;
}

string formatDecimalDegrees(double value) {
    ostringstream oss;
    oss << fixed << setprecision(8) << value;
    return oss.str();
}

} // namespace

string parseLonData(const string& lon) {
    if (lon.size() < 5) {
        cerr << "Longitude value is invalid: " << lon << "\n";
        return "";
    }
    try {
        size_t p1 = 0, p2 = 0;
        double degrees = stod(lon.substr(0, 3), &p1);
        double minutes = stod(lon.substr(3), &p2);
        if (p1 != 3 || p2 != lon.size() - 3 || degrees < 0.0 || degrees > 180.0 ||
            minutes < 0.0 || minutes >= 60.0) {
            cerr << "Longitude value out of range: " << lon << "\n";
            return "";
        }
        return formatDecimalDegrees(degrees + (minutes / 60.0));
    } catch (...) {
        cerr << "Longitude value is invalid: " << lon << "\n";
        return "";
    }
}

string parseLatData(const string& lat) {
    if (lat.size() < 4) {
        cerr << "Latitude value is invalid: " << lat << "\n";
        return "";
    }
    try {
        size_t p1 = 0, p2 = 0;
        double degrees = stod(lat.substr(0, 2), &p1);
        double minutes = stod(lat.substr(2), &p2);
        if (p1 != 2 || p2 != lat.size() - 2 || degrees < 0.0 || degrees > 90.0 ||
            minutes < 0.0 || minutes >= 60.0) {
            cerr << "Latitude value out of range: " << lat << "\n";
            return "";
        }
        return formatDecimalDegrees(degrees + (minutes / 60.0));
    } catch (...) {
        cerr << "Latitude value is invalid: " << lat << "\n";
        return "";
    }
}

string parseDateData(const string& date) {
    if (date.length() != 6 ||
        !all_of(date.begin(), date.end(), [](unsigned char c) { return isdigit(c) != 0; })) {
        cerr << "Date value is invalid: " << date << "\n";
        return "";
    }
    string day = date.substr(0, 2);
    string month = date.substr(2, 2);
    string year = date.substr(4, 2);
    return "20" + year + "-" + month + "-" + day;
}

string parseTimeData(const string& time) {
    if (time.size() < 6) {
        cerr << "Time value is invalid: " << time << "\n";
        return "";
    }
    string hours = time.substr(0, 2);
    string minutes = time.substr(2, 2);
    string seconds = time.substr(4);
    return hours + ":" + minutes + ":" + seconds;
}

unique_ptr<NMEAMessage> NMEAParser::parseDTM(const vector<string>& fields) {
    auto dtm = make_unique<NmeaDTM>();
    try {
        if (fields.size() > 1) dtm->localDatum = fields[1];
        if (fields.size() > 2) dtm->subDatum = fields[2];
        if (fields.size() > 3) dtm->latOffset = getFloat(fields[3]);
        if (fields.size() > 4) dtm->nsIndicator = getChar(fields[4]);
        if (fields.size() > 5) dtm->lonOffset = getFloat(fields[5]);
        if (fields.size() > 6) dtm->ewIndicator = getChar(fields[6]);
        if (fields.size() > 7) dtm->altOffset = getFloat(fields[7]);
        if (fields.size() > 8) dtm->refDatum = fields[8];
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse DTM sentence: " << e.what() << "\n";
        return nullptr;
    }
    return dtm;
}

unique_ptr<NMEAMessage> NMEAParser::parseGBS(const vector<string>& fields) {
    auto gbs = make_unique<NmeaGBS>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) gbs->utcTime = parseTimeData(fields[1]);
        if (fields.size() > 2) gbs->errLat = getFloat(fields[2]);
        if (fields.size() > 3) gbs->errLon = getFloat(fields[3]);
        if (fields.size() > 4) gbs->errAlt = getFloat(fields[4]);
        if (fields.size() > 5) gbs->svid = getInt(fields[5]);
        if (fields.size() > 6) gbs->prob = getFloat(fields[6]);
        if (fields.size() > 7) gbs->bias = getFloat(fields[7]);
        if (fields.size() > 8) gbs->stddev = getFloat(fields[8]);
        if (fields.size() > 9) gbs->systemId = getInt(fields[9], 16);
        if (fields.size() > 10) gbs->signalId = getInt(fields[10], 16);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GBS sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gbs;
}

unique_ptr<NMEAMessage> NMEAParser::parseGGA(const vector<string>& fields) {
    auto gga = make_unique<NmeaGGA>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) gga->utcTime = parseTimeData(fields[1]);

        if (fields.size() > 3) gga->nsIndicator = getChar(fields[3]);
        if (fields.size() > 2 && !fields[2].empty()) {
            gga->latitude = parseLatData(fields[2]);
            if (!gga->latitude.empty() && (gga->nsIndicator == 'S' || gga->nsIndicator == 's')) {
                gga->latitude = '-' + gga->latitude;
            }
        }

        if (fields.size() > 5) gga->ewIndicator = getChar(fields[5]);
        if (fields.size() > 4 && !fields[4].empty()) {
            gga->longitude = parseLonData(fields[4]);
            if (!gga->longitude.empty() && (gga->ewIndicator == 'W' || gga->ewIndicator == 'w')) {
                gga->longitude = '-' + gga->longitude;
            }
        }

        if (fields.size() > 6) gga->qualityInd = getInt(fields[6]);
        if (fields.size() > 7) gga->numSV = getInt(fields[7]);
        if (fields.size() > 8) gga->hdop = getFloat(fields[8]);
        if (fields.size() > 9) gga->altitude = getFloat(fields[9]);
        if (fields.size() > 10) gga->altUnit = getChar(fields[10]);
        if (fields.size() > 11) gga->geoidSep = getFloat(fields[11]);
        if (fields.size() > 12) gga->sepUnit = getChar(fields[12]);
        if (fields.size() > 13) gga->diffAge = getFloat(fields[13]);
        if (fields.size() > 14) gga->diffStation = getInt(fields[14]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GGA sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gga;
}

unique_ptr<NMEAMessage> NMEAParser::parseGLL(const vector<string>& fields) {
    auto gll = make_unique<NmeaGLL>();
    try {
        if (fields.size() > 2) gll->nsIndicator = getChar(fields[2]);
        if (fields.size() > 1 && !fields[1].empty()) {
            gll->latitude = parseLatData(fields[1]);
            if (!gll->latitude.empty() && (gll->nsIndicator == 'S' || gll->nsIndicator == 's')) {
                gll->latitude = '-' + gll->latitude;
            }
        }

        if (fields.size() > 4) gll->ewIndicator = getChar(fields[4]);
        if (fields.size() > 3 && !fields[3].empty()) {
            gll->longitude = parseLonData(fields[3]);
            if (!gll->longitude.empty() && (gll->ewIndicator == 'W' || gll->ewIndicator == 'w')) {
                gll->longitude = '-' + gll->longitude;
            }
        }

        if (fields.size() > 5 && !fields[5].empty()) gll->utcTime = parseTimeData(fields[5]);
        if (fields.size() > 6) gll->status = getChar(fields[6]);
        if (fields.size() > 7) gll->posMode = getChar(fields[7]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GLL sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gll;
}

unique_ptr<NMEAMessage> NMEAParser::parseGNS(const vector<string>& fields) {
    auto gns = make_unique<NmeaGNS>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) gns->utcTime = parseTimeData(fields[1]);

        if (fields.size() > 3) gns->nsIndicator = getChar(fields[3]);
        if (fields.size() > 2 && !fields[2].empty()) {
            gns->latitude = parseLatData(fields[2]);
            if (!gns->latitude.empty() && (gns->nsIndicator == 'S' || gns->nsIndicator == 's')) {
                gns->latitude = '-' + gns->latitude;
            }
        }

        if (fields.size() > 5) gns->ewIndicator = getChar(fields[5]);
        if (fields.size() > 4 && !fields[4].empty()) {
            gns->longitude = parseLonData(fields[4]);
            if (!gns->longitude.empty() && (gns->ewIndicator == 'W' || gns->ewIndicator == 'w')) {
                gns->longitude = '-' + gns->longitude;
            }
        }

        if (fields.size() > 6) gns->posMode = fields[6];
        if (fields.size() > 7) gns->numSV = getInt(fields[7]);
        if (fields.size() > 8) gns->hdop = getFloat(fields[8]);
        if (fields.size() > 9) gns->altitude = getFloat(fields[9]);
        if (fields.size() > 10) gns->geoidSep = getFloat(fields[10]);
        if (fields.size() > 11) gns->diffAge = getFloat(fields[11]);
        if (fields.size() > 12) gns->diffStation = getInt(fields[12]);
        if (fields.size() > 13) gns->navStatus = getChar(fields[13]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GNS sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gns;
}

unique_ptr<NMEAMessage> NMEAParser::parseGRS(const vector<string>& fields) {
    auto grs = make_unique<NmeaGRS>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) grs->utcTime = parseTimeData(fields[1]);
        if (fields.size() > 2) grs->mode = getInt(fields[2]);
        for (size_t i = 3; i <= 14 && i < fields.size(); ++i) {
            if (!fields[i].empty()) {
                grs->residuals.push_back(getFloat(fields[i]));
            }
        }
        if (fields.size() > 15) grs->systemId = getInt(fields[15], 16);
        if (fields.size() > 16) grs->signalId = getInt(fields[16], 16);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GRS sentence: " << e.what() << "\n";
        return nullptr;
    }
    return grs;
}

unique_ptr<NMEAMessage> NMEAParser::parseGSA(const vector<string>& fields) {
    auto gsa = make_unique<NmeaGSA>();
    try {
        if (fields.size() > 1) gsa->opMode = getChar(fields[1]);
        if (fields.size() > 2) gsa->navMode = getInt(fields[2]);
        for (size_t i = 3; i <= 14 && i < fields.size(); ++i) {
            if (!fields[i].empty()) {
                gsa->svIds.push_back(getInt(fields[i]));
            }
        }
        if (fields.size() > 15) gsa->pdop = getFloat(fields[15]);
        if (fields.size() > 16) gsa->hdop = getFloat(fields[16]);
        if (fields.size() > 17) gsa->vdop = getFloat(fields[17]);
        if (fields.size() > 18) gsa->systemId = getInt(fields[18], 16);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GSA sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gsa;
}

unique_ptr<NMEAMessage> NMEAParser::parseGST(const vector<string>& fields) {
    auto gst = make_unique<NmeaGST>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) gst->utcTime = parseTimeData(fields[1]);
        if (fields.size() > 2) gst->rangeRms = getFloat(fields[2]);
        if (fields.size() > 3) gst->stdMajor = getFloat(fields[3]);
        if (fields.size() > 4) gst->stdMinor = getFloat(fields[4]);
        if (fields.size() > 5) gst->orient = getFloat(fields[5]);
        if (fields.size() > 6) gst->stdLat = getFloat(fields[6]);
        if (fields.size() > 7) gst->stdLong = getFloat(fields[7]);
        if (fields.size() > 8) gst->stdAlt = getFloat(fields[8]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GST sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gst;
}

unique_ptr<NMEAMessage> NMEAParser::parseGSV(const vector<string>& fields) {
    auto gsv = make_unique<NmeaGSV>();
    try {
        if (fields.size() > 1) gsv->numMsg = getInt(fields[1]);
        if (fields.size() > 2) gsv->msgNum = getInt(fields[2]);
        if (fields.size() > 3) gsv->numSV = getInt(fields[3]);

        if (fields.size() > 4) {
            size_t payloadFields = fields.size() - 4;
            bool hasSignalId = (payloadFields % 4 == 1);
            size_t satEnd = hasSignalId ? fields.size() - 1 : fields.size();

            for (size_t i = 4; i + 3 < satEnd && i < 20; i += 4) {
                if (!fields[i].empty()) {
                    GSVSatelliteData sat;
                    sat.svId = getInt(fields[i]);
                    sat.elevation = getInt(fields[i + 1]);
                    sat.azimuth = getInt(fields[i + 2]);
                    sat.cno = getInt(fields[i + 3]);
                    gsv->satellites.push_back(sat);
                }
            }

            if (hasSignalId && !fields.back().empty()) {
                gsv->signalId = getInt(fields.back(), 16);
            }
        }
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse GSV sentence: " << e.what() << "\n";
        return nullptr;
    }
    return gsv;
}

unique_ptr<NMEAMessage> NMEAParser::parseRMC(const vector<string>& fields) {
    auto rmc = make_unique<NmeaRMC>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) rmc->utcTime = parseTimeData(fields[1]);
        if (fields.size() > 2) rmc->status = getChar(fields[2]);

        if (fields.size() > 4) rmc->nsIndicator = getChar(fields[4]);
        if (fields.size() > 3 && !fields[3].empty()) {
            rmc->latitude = parseLatData(fields[3]);
            if (!rmc->latitude.empty() && (rmc->nsIndicator == 'S' || rmc->nsIndicator == 's')) {
                rmc->latitude = '-' + rmc->latitude;
            }
        }

        if (fields.size() > 6) rmc->ewIndicator = getChar(fields[6]);
        if (fields.size() > 5 && !fields[5].empty()) {
            rmc->longitude = parseLonData(fields[5]);
            if (!rmc->longitude.empty() && (rmc->ewIndicator == 'W' || rmc->ewIndicator == 'w')) {
                rmc->longitude = '-' + rmc->longitude;
            }
        }

        if (fields.size() > 7) rmc->speedGnd = getFloat(fields[7]);
        if (fields.size() > 8) rmc->courseGnd = getFloat(fields[8]);
        if (fields.size() > 9 && !fields[9].empty()) rmc->utcDate = parseDateData(fields[9]);
        if (fields.size() > 10) rmc->magVar = getFloat(fields[10]);
        if (fields.size() > 11) rmc->magVarEW = getChar(fields[11]);
        if (fields.size() > 12) rmc->posMode = getChar(fields[12]);
        if (fields.size() > 13) rmc->navStatus = getChar(fields[13]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse RMC sentence: " << e.what() << "\n";
        return nullptr;
    }
    return rmc;
}

unique_ptr<NMEAMessage> NMEAParser::parseZDA(const vector<string>& fields) {
    auto zda = make_unique<NmeaZDA>();
    try {
        if (fields.size() > 1 && !fields[1].empty()) zda->utcTime = parseTimeData(fields[1]);
        if (fields.size() > 2) zda->day = getInt(fields[2]);
        if (fields.size() > 3) zda->month = getInt(fields[3]);
        if (fields.size() > 4) zda->year = getInt(fields[4]);
        if (fields.size() > 5) zda->localTimeHrs = getInt(fields[5]);
        if (fields.size() > 6) zda->localTimeMins = getInt(fields[6]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse ZDA sentence: " << e.what() << "\n";
        return nullptr;
    }
    return zda;
}

unique_ptr<NMEAMessage> NMEAParser::parseVLW(const vector<string>& fields) {
    auto vlw = make_unique<NmeaVLW>();
    try {
        if (fields.size() > 1) vlw->totalWaterDist = getFloat(fields[1]);
        if (fields.size() > 2) vlw->twdUnit = getChar(fields[2]);
        if (fields.size() > 3) vlw->waterDist = getFloat(fields[3]);
        if (fields.size() > 4) vlw->wdUnit = getChar(fields[4]);
        if (fields.size() > 5) vlw->totalGndDist = getFloat(fields[5]);
        if (fields.size() > 6) vlw->tgdUnit = getChar(fields[6]);
        if (fields.size() > 7) vlw->gndDist = getFloat(fields[7]);
        if (fields.size() > 8) vlw->gdUnit = getChar(fields[8]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse VLW sentence: " << e.what() << "\n";
        return nullptr;
    }
    return vlw;
}

unique_ptr<NMEAMessage> NMEAParser::parseTXT(const vector<string>& fields) {
    auto txt = make_unique<NmeaTXT>();
    try {
        if (fields.size() > 1) txt->totalMsgs = getInt(fields[1]);
        if (fields.size() > 2) txt->msgNum = getInt(fields[2]);
        if (fields.size() > 3) txt->msgType = getInt(fields[3]);
        if (fields.size() > 4) {
            txt->textMsg = fields[4];
            for (size_t i = 5; i < fields.size(); ++i) {
                txt->textMsg += "," + fields[i];
            }
        }
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse TXT sentence: " << e.what() << "\n";
        return nullptr;
    }
    return txt;
}

unique_ptr<NMEAMessage> NMEAParser::parseVTG(const vector<string>& fields) {
    auto vtg = make_unique<NmeaVTG>();
    try {
        if (fields.size() > 1) vtg->courseTrue = getFloat(fields[1]);
        if (fields.size() > 2) vtg->trueInd = getChar(fields[2]);
        if (fields.size() > 3) vtg->courseMag = getFloat(fields[3]);
        if (fields.size() > 4) vtg->magInd = getChar(fields[4]);
        if (fields.size() > 5) vtg->speedKnots = getFloat(fields[5]);
        if (fields.size() > 6) vtg->knotsInd = getChar(fields[6]);
        if (fields.size() > 7) vtg->speedKph = getFloat(fields[7]);
        if (fields.size() > 8) vtg->kphInd = getChar(fields[8]);
        if (fields.size() > 9) vtg->posMode = getChar(fields[9]);
    } catch (const exception& e) {
        cerr << "Warning: Failed to parse VTG sentence: " << e.what() << "\n";
        return nullptr;
    }
    return vtg;
}

unique_ptr<NMEAMessage> NMEAParser::processSentence(const string& msgId,
                                                    const vector<string>& fields) {
    auto it = dispatcher.find(msgId);
    if (it != dispatcher.end()) {
        return it->second(fields);
    }
    return nullptr;
}