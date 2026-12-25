#include "../include/NMEAExporter.h"
#include "../include/HelperFunctions.h"
#include "../include/NMEADefinitions.h"
#include "kml/base/color32.h"
#include "kml/base/file.h"
#include "kml/dom.h"
#include "kml/engine.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

void exportParsedMessagesToCSV(const vector<unique_ptr<NMEAMessage>>& validMessages,
                               const string& outputFileName) {
    ofstream outputFile(outputFileName);
    if (!outputFile.is_open()) {
        cerr << "Error opening file: " << outputFileName << endl;
        return;
    }

    for (const auto& msg : validMessages) {
        if (!msg) continue;
        outputFile << "New NMEA Log\n";
        msg->writeToCSV(outputFile);
        outputFile << "\n";
    }

    cout << "Parsed messages exported to CSV: " << outputFileName << endl;
}

void exportErrorLogsToCSV(const vector<string>& errorMessages, const string& outputFileName) {
    ofstream outputFile(outputFileName);
    if (!outputFile.is_open()) {
        cerr << "Error opening file: " << outputFileName << endl;
        return;
    }

    outputFile << "Error Logs\n";
    for (const string& errorMessage : errorMessages) {
        outputFile << errorMessage << "\n";
    }

    cout << "Error logs exported to CSV: " << outputFileName << endl;
}

using kmldom::CoordinatesPtr;
using kmldom::DocumentPtr;
using kmldom::KmlFactory;
using kmldom::KmlPtr;
using kmldom::LineStringPtr;
using kmldom::LineStylePtr;
using kmldom::PlacemarkPtr;
using kmldom::StylePtr;

namespace {

struct TrackPoint {
    string utcTime;
    double lat = 0.0;
    double lon = 0.0;
    double alt = 0.0;
    bool hasAlt = false;
};

} // namespace

void exportParsedMessagesToKML(const vector<unique_ptr<NMEAMessage>>& validMessages,
                               const string& outputFileName) {
    KmlFactory* factory = KmlFactory::GetFactory();

    KmlPtr kml = factory->CreateKml();
    DocumentPtr document = factory->CreateDocument();
    kml->set_feature(document);

    StylePtr style = factory->CreateStyle();
    style->set_id("blueLine");

    LineStylePtr lineStyle = factory->CreateLineStyle();
    lineStyle->set_color(kmlbase::Color32("ffff0000"));
    lineStyle->set_width(4.0);
    style->set_linestyle(lineStyle);
    document->add_styleselector(style);

    PlacemarkPtr placemark = factory->CreatePlacemark();
    placemark->set_name("GPS Path");
    placemark->set_styleurl("#blueLine");

    LineStringPtr lineString = factory->CreateLineString();
    lineString->set_extrude(true);
    lineString->set_tessellate(true);

    vector<TrackPoint> track;
    bool hasAnyAltitude = false;

    for (const auto& msg : validMessages) {
        if (!msg) continue;

        string latStr;
        string lonStr;
        string utcTime;
        double alt = 0.0;
        bool hasAlt = false;

        if (msg->msgId == "GGA") {
            const auto* gga = static_cast<const NmeaGGA*>(msg.get());
            if (gga->qualityInd > 0) {
                utcTime = gga->utcTime;
                latStr = gga->latitude;
                lonStr = gga->longitude;
                alt = gga->altitude;
                hasAlt = true;
            }
        } else if (msg->msgId == "GNS") {
            const auto* gns = static_cast<const NmeaGNS*>(msg.get());
            if (!gns->posMode.empty() && gns->posMode.find_first_not_of('N') != string::npos) {
                utcTime = gns->utcTime;
                latStr = gns->latitude;
                lonStr = gns->longitude;
                alt = gns->altitude;
                hasAlt = true;
            }
        } else if (msg->msgId == "RMC") {
            const auto* rmc = static_cast<const NmeaRMC*>(msg.get());
            if (rmc->status == 'A') {
                utcTime = rmc->utcTime;
                latStr = rmc->latitude;
                lonStr = rmc->longitude;
            }
        } else if (msg->msgId == "GLL") {
            const auto* gll = static_cast<const NmeaGLL*>(msg.get());
            if (gll->status == 'A') {
                utcTime = gll->utcTime;
                latStr = gll->latitude;
                lonStr = gll->longitude;
            }
        }

        if (!latStr.empty() && !lonStr.empty()) {
            try {
                TrackPoint pt{utcTime, stod(latStr), stod(lonStr), alt, hasAlt};
                if (hasAlt) hasAnyAltitude = true;

                // Deduplicate same-epoch fixes, preferring 3D fixes (GGA/GNS) over 2D (RMC/GLL)
                if (!track.empty() && !pt.utcTime.empty() && track.back().utcTime == pt.utcTime) {
                    if (!track.back().hasAlt && pt.hasAlt) {
                        track.back() = pt;
                    }
                } else {
                    track.push_back(pt);
                }
            } catch (const exception& e) {
                cerr << "Skipping coordinate due to stod conversion error: " << e.what() << endl;
            }
        }
    }

    CoordinatesPtr coordinates = factory->CreateCoordinates();
    if (hasAnyAltitude) {
        lineString->set_altitudemode(kmldom::ALTITUDEMODE_ABSOLUTE);
        for (const auto& pt : track) {
            coordinates->add_latlngalt(pt.lat, pt.lon, pt.alt);
        }
    } else {
        for (const auto& pt : track) {
            coordinates->add_latlng(pt.lat, pt.lon);
        }
    }

    lineString->set_coordinates(coordinates);
    placemark->set_geometry(lineString);
    document->add_feature(placemark);

    string xml_output = kmldom::SerializePretty(kml);
    if (xml_output.empty()) {
        cerr << "Error: libkml failed to generate KML data." << endl;
        return;
    }

    ofstream outFile(outputFileName);
    if (!outFile.is_open()) {
        cerr << "Error opening KML output file: " << outputFileName << endl;
        return;
    }

    outFile << xml_output;
    cout << "Successfully exported tracklog via libkml to " << outputFileName << endl;
}