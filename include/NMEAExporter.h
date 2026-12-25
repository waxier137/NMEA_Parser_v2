#ifndef NMEA_EXPORTER_H
#define NMEA_EXPORTER_H

#include "NMEADefinitions.h"
#include <memory>
#include <string>
#include <vector>

void exportParsedMessagesToCSV(const std::vector<std::unique_ptr<NMEAMessage>>& validMessages,
                               const std::string& outputFileName);

void exportErrorLogsToCSV(const std::vector<std::string>& errorMessages,
                          const std::string& outputFileName);

void exportParsedMessagesToKML(const std::vector<std::unique_ptr<NMEAMessage>>& validMessages,
                               const std::string& outputFileName);

#endif