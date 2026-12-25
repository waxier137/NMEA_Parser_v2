#ifndef NMEA_DEFINITIONS_H
#define NMEA_DEFINITIONS_H

#include <iomanip>
#include <iostream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

using TIME = std::string;
using LAT = std::string;
using LON = std::string;
using INT = int;
using FLOAT = float;
using CHAR = char;
using DATE = std::string;
using STRING = std::string;

inline std::string safeChar(CHAR c) {
    return c == '\0' ? "" : std::string(1, c);
}

struct NMEAMessage {
    STRING msgId;

    virtual ~NMEAMessage() = default;
    virtual void writeToCSV(std::ostream& out) const = 0;
};

struct NmeaDTM : public NMEAMessage {
    NmeaDTM() { msgId = "DTM"; }
    STRING localDatum;
    STRING subDatum;
    FLOAT latOffset = 0.0f;
    CHAR nsIndicator = '\0';
    FLOAT lonOffset = 0.0f;
    CHAR ewIndicator = '\0';
    FLOAT altOffset = 0.0f;
    STRING refDatum;

    void writeToCSV(std::ostream& out) const override {
        out << "DTM,"
            << "Local Datum Code (W84=WGS84; 999=User): " << localDatum << ","
            << "Sub-datum Field: " << subDatum << ","
            << "Offset in Latitude (min): " << latOffset << ","
            << "North/South: " << safeChar(nsIndicator) << ","
            << "Offset in Longitude (min): " << lonOffset << ","
            << "East/West: " << safeChar(ewIndicator) << ","
            << "Offset in Altitude (m): " << altOffset << ","
            << "Reference Datum Code (W84): " << refDatum << "\n";
    }
};

struct NmeaGBS : public NMEAMessage {
    NmeaGBS() { msgId = "GBS"; }
    TIME utcTime;
    FLOAT errLat = 0.0f;
    FLOAT errLon = 0.0f;
    FLOAT errAlt = 0.0f;
    INT svid = 0;
    FLOAT prob = 0.0f;
    FLOAT bias = 0.0f;
    FLOAT stddev = 0.0f;
    INT systemId = 0;
    INT signalId = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "GBS,"
            << "UTC Time: " << utcTime << ","
            << "Expected Lat Error (m): " << errLat << ","
            << "Expected Lon Error (m): " << errLon << ","
            << "Expected Alt Error (m): " << errAlt << ","
            << "Failed SV ID: " << svid << ","
            << "Prob of missed detection: " << prob << ","
            << "Estimate of Bias (m): " << bias << ","
            << "Std Dev of Bias (m): " << stddev << ","
            << "NMEA GNSS System ID: " << systemId << ","
            << "NMEA GNSS Signal ID: " << signalId << "\n";
    }
};

struct NmeaGGA : public NMEAMessage {
    NmeaGGA() { msgId = "GGA"; }
    TIME utcTime;
    LAT latitude;
    CHAR nsIndicator = '\0';
    LON longitude;
    CHAR ewIndicator = '\0';
    INT qualityInd = 0;
    INT numSV = 0;
    FLOAT hdop = 0.0f;
    FLOAT altitude = 0.0f;
    CHAR altUnit = '\0';
    FLOAT geoidSep = 0.0f;
    CHAR sepUnit = '\0';
    FLOAT diffAge = 0.0f;
    INT diffStation = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "GGA,"
            << "UTC Time: " << utcTime << ","
            << "Latitude: " << latitude << "," << safeChar(nsIndicator) << ","
            << "Longitude: " << longitude << "," << safeChar(ewIndicator) << ","
            << "Quality (0=Inv; 1=GPS; 2=DGPS; 4=RTK Fixed; 5=RTK Float; 6=DR): " << qualityInd << ","
            << "Sats Used: " << numSV << ","
            << "HDOP: " << hdop << ","
            << "Altitude (m): " << altitude << "," << safeChar(altUnit) << ","
            << "Geoid Sep (m): " << geoidSep << "," << safeChar(sepUnit) << ","
            << "Age of Diff Corr (s): " << diffAge << ","
            << "DGPS Station ID: " << diffStation << "\n";
    }
};

struct NmeaGLL : public NMEAMessage {
    NmeaGLL() { msgId = "GLL"; }
    LAT latitude;
    CHAR nsIndicator = '\0';
    LON longitude;
    CHAR ewIndicator = '\0';
    TIME utcTime;
    CHAR status = '\0';
    CHAR posMode = '\0';

    void writeToCSV(std::ostream& out) const override {
        out << "GLL,"
            << "Latitude: " << latitude << "," << safeChar(nsIndicator) << ","
            << "Longitude: " << longitude << "," << safeChar(ewIndicator) << ","
            << "UTC Time: " << utcTime << ","
            << "Status (A=Valid; V=Invalid): " << safeChar(status) << ","
            << "Positioning Mode: " << safeChar(posMode) << "\n";
    }
};

struct NmeaGNS : public NMEAMessage {
    NmeaGNS() { msgId = "GNS"; }
    TIME utcTime;
    LAT latitude;
    CHAR nsIndicator = '\0';
    LON longitude;
    CHAR ewIndicator = '\0';
    STRING posMode;
    INT numSV = 0;
    FLOAT hdop = 0.0f;
    FLOAT altitude = 0.0f;
    FLOAT geoidSep = 0.0f;
    FLOAT diffAge = 0.0f;
    INT diffStation = 0;
    CHAR navStatus = '\0';

    void writeToCSV(std::ostream& out) const override {
        out << "GNS,"
            << "UTC Time: " << utcTime << ","
            << "Latitude: " << latitude << "," << safeChar(nsIndicator) << ","
            << "Longitude: " << longitude << "," << safeChar(ewIndicator) << ","
            << "Mode (GPS;GLONASS): " << posMode << ","
            << "Sats Used: " << numSV << ","
            << "HDOP: " << hdop << ","
            << "Altitude (m): " << altitude << ","
            << "Geoid Sep (m): " << geoidSep << ","
            << "Age of Diff Corr (s): " << diffAge << ","
            << "DGPS Station ID: " << diffStation << ","
            << "Nav Status (V=Equipment not providing data): " << safeChar(navStatus) << "\n";
    }
};

struct NmeaGRS : public NMEAMessage {
    NmeaGRS() { msgId = "GRS"; }
    TIME utcTime;
    INT mode = 0;
    std::vector<FLOAT> residuals;
    INT systemId = 0;
    INT signalId = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "GRS,"
            << "UTC Time: " << utcTime << ","
            << "Mode (0=Calc; 1=Recomputed): " << mode << ",";
        out << "Residuals (m): ";
        for (const auto& res : residuals) out << res << ";";
        out << ",NMEA GNSS System ID: " << systemId << ","
            << "NMEA GNSS Signal ID: " << signalId << "\n";
    }
};

struct NmeaGSA : public NMEAMessage {
    NmeaGSA() { msgId = "GSA"; }
    CHAR opMode = '\0';
    INT navMode = 0;
    std::vector<INT> svIds;
    FLOAT pdop = 0.0f;
    FLOAT hdop = 0.0f;
    FLOAT vdop = 0.0f;
    INT systemId = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "GSA,"
            << "Op Mode (M=Manual; A=Auto): " << safeChar(opMode) << ","
            << "Nav Mode (1=No fix; 2=2D; 3=3D): " << navMode << ",";
        out << "SV IDs: ";
        for (const auto& id : svIds) out << id << ";";
        out << ",PDOP: " << pdop << ","
            << "HDOP: " << hdop << ","
            << "VDOP: " << vdop << ","
            << "NMEA GNSS System ID: " << systemId << "\n";
    }
};

struct NmeaGST : public NMEAMessage {
    NmeaGST() { msgId = "GST"; }
    TIME utcTime;
    FLOAT rangeRms = 0.0f;
    FLOAT stdMajor = 0.0f;
    FLOAT stdMinor = 0.0f;
    FLOAT orient = 0.0f;
    FLOAT stdLat = 0.0f;
    FLOAT stdLong = 0.0f;
    FLOAT stdAlt = 0.0f;

    void writeToCSV(std::ostream& out) const override {
        out << "GST,"
            << "UTC Time: " << utcTime << ","
            << "RMS deviation of ranges: " << rangeRms << ","
            << "Std Dev Semi-major axis: " << stdMajor << ","
            << "Std Dev Semi-minor axis: " << stdMinor << ","
            << "Orientation of semi-major axis: " << orient << ","
            << "Std Dev Lat Error: " << stdLat << ","
            << "Std Dev Lon Error: " << stdLong << ","
            << "Std Dev Alt Error: " << stdAlt << "\n";
    }
};

struct GSVSatelliteData {
    INT svId = 0;
    INT elevation = 0;
    INT azimuth = 0;
    INT cno = 0;
};

struct NmeaGSV : public NMEAMessage {
    NmeaGSV() { msgId = "GSV"; }
    INT numMsg = 0;
    INT msgNum = 0;
    INT numSV = 0;
    std::vector<GSVSatelliteData> satellites;
    INT signalId = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "GSV,"
            << "Total Msg count: " << numMsg << ","
            << "Msg Number: " << msgNum << ","
            << "Sats in view: " << numSV << ",";
        for (const auto& sat : satellites) {
            out << "ID:" << sat.svId << "|El:" << sat.elevation
                << "|Az:" << sat.azimuth << "|CNo:" << sat.cno << ";";
        }
        out << ",NMEA GNSS Signal ID: " << signalId << "\n";
    }
};

struct NmeaRMC : public NMEAMessage {
    NmeaRMC() { msgId = "RMC"; }
    TIME utcTime;
    CHAR status = '\0';
    LAT latitude;
    CHAR nsIndicator = '\0';
    LON longitude;
    CHAR ewIndicator = '\0';
    FLOAT speedGnd = 0.0f;
    FLOAT courseGnd = 0.0f;
    DATE utcDate;
    FLOAT magVar = 0.0f;
    CHAR magVarEW = '\0';
    CHAR posMode = '\0';
    CHAR navStatus = '\0';

    void writeToCSV(std::ostream& out) const override {
        out << "RMC,"
            << "UTC Time: " << utcTime << ","
            << "Status (A=Data Valid; V=Warning): " << safeChar(status) << ","
            << "Latitude: " << latitude << "," << safeChar(nsIndicator) << ","
            << "Longitude: " << longitude << "," << safeChar(ewIndicator) << ","
            << "Speed Over Ground (knots): " << speedGnd << ","
            << "Course Over Ground (true): " << courseGnd << ","
            << "Date (YYYY-MM-DD): " << utcDate << ","
            << "Mag Variation: " << magVar << "," << safeChar(magVarEW) << ","
            << "Pos Mode: " << safeChar(posMode) << ","
            << "Nav Status: " << safeChar(navStatus) << "\n";
    }
};

struct NmeaTXT : public NMEAMessage {
    NmeaTXT() { msgId = "TXT"; }
    INT totalMsgs = 0;
    INT msgNum = 0;
    INT msgType = 0;
    STRING textMsg;

    void writeToCSV(std::ostream& out) const override {
        out << "TXT,"
            << "Total Msgs: " << totalMsgs << ","
            << "Msg Num: " << msgNum << ","
            << "Msg Type (00=Err; 01=Warn; 02=Notice; 07=User): " << msgType << ","
            << "Text: " << textMsg << "\n";
    }
};

struct NmeaVLW : public NMEAMessage {
    NmeaVLW() { msgId = "VLW"; }
    FLOAT totalWaterDist = 0.0f;
    CHAR twdUnit = '\0';
    FLOAT waterDist = 0.0f;
    CHAR wdUnit = '\0';
    FLOAT totalGndDist = 0.0f;
    CHAR tgdUnit = '\0';
    FLOAT gndDist = 0.0f;
    CHAR gdUnit = '\0';

    void writeToCSV(std::ostream& out) const override {
        out << "VLW,"
            << "Total Water Dist (nm): " << totalWaterDist << ","
            << "Water Dist Since Reset (nm): " << waterDist << ","
            << "Total Gnd Dist (nm): " << totalGndDist << ","
            << "Gnd Dist Since Reset (nm): " << gndDist << "\n";
    }
};

struct NmeaVTG : public NMEAMessage {
    NmeaVTG() { msgId = "VTG"; }
    FLOAT courseTrue = 0.0f;
    CHAR trueInd = '\0';
    FLOAT courseMag = 0.0f;
    CHAR magInd = '\0';
    FLOAT speedKnots = 0.0f;
    CHAR knotsInd = '\0';
    FLOAT speedKph = 0.0f;
    CHAR kphInd = '\0';
    CHAR posMode = '\0';

    void writeToCSV(std::ostream& out) const override {
        out << "VTG,"
            << "Course (true): " << courseTrue << ","
            << "Course (magnetic): " << courseMag << ","
            << "Speed (knots): " << speedKnots << ","
            << "Speed (km/h): " << speedKph << ","
            << "Mode: " << safeChar(posMode) << "\n";
    }
};

struct NmeaZDA : public NMEAMessage {
    NmeaZDA() { msgId = "ZDA"; }
    TIME utcTime;
    INT day = 0;
    INT month = 0;
    INT year = 0;
    INT localTimeHrs = 0;
    INT localTimeMins = 0;

    void writeToCSV(std::ostream& out) const override {
        out << "ZDA,"
            << "UTC Time: " << utcTime << ","
            << "Day: " << day << ","
            << "Month: " << month << ","
            << "Year: " << year << ","
            << "Local Zone Offset (hrs): " << localTimeHrs << ","
            << "Local Zone Offset (min): " << localTimeMins << "\n";
    }
};

#endif