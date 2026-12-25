# NMEA 0183 Message Parser

![Language](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Build](https://img.shields.io/badge/Build-CMake-064F8C.svg)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

> A C++17 CLI tool that validates and parses raw GNSS NMEA 0183 serial logs into structured CSV reports and 3D Google Earth KML tracklogs.

<p align="center">
  <img src="https://github.com/user-attachments/assets/250876a3-c99d-4068-a671-c738ef88376b" alt="3D GPS tracklog from the University of Calgary through downtown Calgary rendered in Google Earth" width="672" />
  <br />
  <em>Sample 3D KML trajectory generated from University of Calgary through downtown Calgary.</em>
</p>

## Overview

Raw GNSS receivers stream NMEA 0183 sentences over serial links where line corruption, empty fields, and mixed sentence types make direct analysis error-prone. This tool verifies every sentence with strict XOR checksum validation, dispatches 14 standard NMEA message types through a polymorphic parser, and converts valid position fixes into high-precision decimal degrees for CSV inspection and 3D KML visualization. Written in C++17 with `std::unique_ptr` ownership and `libkml`, it keeps parsing, validation, and export decoupled so new sentence formatters or output formats can be added cleanly.

### Key Features

- **14 NMEA 0183 Sentence Parsers:** Supports `DTM`, `GBS`, `GGA`, `GLL`, `GNS`, `GRS`, `GSA`, `GST`, `GSV`, `RMC`, `TXT`, `VLW`, `VTG`, and `ZDA` via a polymorphic `std::map` dispatcher.
- **Strict XOR Checksum & Field Validation:** Verifies leading `$`, exact 2-digit hex checksums, and numeric/coordinate bounds before parsing, isolating failed or unsupported lines into `error_logs.csv`.
- **High-Precision 3D KML Export:** Converts `DDMM.MMMM` coordinates to 8-decimal-place degrees (~1 mm precision), deduplicates same-epoch fixes across `GGA`/`GNS`/`RMC`/`GLL`, and writes extruded `ALTITUDEMODE_ABSOLUTE` `LineString` tracklogs using `libkml`.
- **RAII Memory Management:** Uses `std::unique_ptr<NMEAMessage>` across the parser and exporter pipeline with zero manual `new`/`delete` lifecycle management.

## Architecture

```mermaid
flowchart LR
    A[Raw NMEA Log File] --> B[Checksum Validator & Stripper]
    B -->|Invalid| E[error_logs.csv]
    B -->|Valid| C[NMEAParser 14-Type Dispatcher]
    C -->|Malformed / Unsupported| E
    C -->|Parsed Messages| D1[CSV Exporter -> parsed_messages.csv]
    C -->|Valid Position Fixes| D2[3D KML Exporter via libkml -> parsed_messages.kml]
```

Each sentence is validated and stripped of its `*XX` suffix before tokenization, ensuring malformed payloads never leak into parsed fields or downstream exporters.

### Project Structure

```text
NMEA-parser/
├── include/                  # Polymorphic message definitions, parser, helper, and exporter headers
├── src/                      # Core parsing, checksum validation, CSV/KML export, and CLI entry point
├── data/                     # Sample NMEA 0183 GNSS log file (nmea_logs.txt)
├── CMakeLists.txt            # CMake + vcpkg build configuration
├── NMEASentenceStructure.txt # NMEA 0183 sentence format reference notes
└── README.md
```

## Getting Started

### Prerequisites

- **Compiler:** C++17-compatible compiler (GCC 11+, Clang 14+, MSVC 2019+, or MinGW-w64 UCRT64)
- **Build Tools:** CMake 3.10+, vcpkg (and Ninja if building with MinGW)
- **Dependencies:** `libkml` (installed via `vcpkg install libkml`)

### Installation & Build

```bash
# Clone the repository
git clone [https://github.com/waxier137/NMEA-parser.git](https://github.com/waxier137/NMEA-parser.git)
cd NMEA-parser

# Configure & build with vcpkg (Release mode)
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release --parallel
```

<details>
<summary>Windows (PowerShell + Ninja / MinGW) Build Commands</summary>

```powershell
# Configure with Ninja and MinGW static triplet (no Visual Studio required)
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-mingw-static `
  -DVCPKG_HOST_TRIPLET=x64-mingw-static

# Build
cmake --build build --parallel
```

</details>

### Usage

```bash
# Run with default sample log (auto-detects data/nmea_logs.txt)
./build/NMEAParser

# Run on a custom NMEA log file
./build/NMEAParser data/nmea_logs.txt
```

| Argument / Output | Default | Description |
| :--- | :--- | :--- |
| `<log_file>` *(optional)* | `data/nmea_logs.txt` | Positional path to an input NMEA 0183 log file (falls back to `../data/nmea_logs.txt`) |
| `parsed_messages.csv` | *(generated in cwd)* | Human-readable CSV breakdown of all valid parsed sentences |
| `error_logs.csv` | *(generated in cwd)* | Failed checksum, malformed, and unsupported sentences |
| `parsed_messages.kml` | *(generated in cwd)* | 3D Google Earth `LineString` tracklog styled with `libkml` |

<details>
<summary>Sample Output</summary>

```text
Reading logs from: data/nmea_logs.txt
Successfully parsed 10 messages.
Found 0 error logs.
Parsed messages exported to CSV: parsed_messages.csv
Error logs exported to CSV: error_logs.csv
Successfully exported tracklog via libkml to parsed_messages.kml
```

</details>

## Verification & Results

Verify the build against the included Calgary `$GPGGA` tracklog:

```bash
./build/NMEAParser data/nmea_logs.txt
```

| Test Scenario | Result | Notes |
| :--- | :--- | :--- |
| Sample Calgary Tracklog (`data/nmea_logs.txt`) | Pass (10/10) | All 10 `$GPGGA` fixes validated, parsed to 8-decimal degrees, and exported to 3D KML |
| Multi-Sentence Edge-Case Check (`GGA`, `TXT`, `GRS`, `RMC`, `DTM`, `GSV`) | Pass (6/6) | Verified checksum stripping, embedded commas in `TXT`, hex `signalId` in `GSV`, `GRS` empty slots, and same-epoch KML deduplication |
| Corrupted Checksum Rejection | Pass | Sentences with mismatched or truncated `*XX` checksums routed to `error_logs.csv` |

## Limitations & Roadmap

**Known Limitations**
- Batch file processing only; live UART/serial stream ingestion is not yet implemented.
- Output filenames (`parsed_messages.csv`, `error_logs.csv`, `parsed_messages.kml`) are written to the current working directory.
- Assumes WGS84 coordinates for KML export and 21st-century (`20YY`) years for 2-digit `RMC` date fields.
- Single-threaded execution.

**Roadmap**
- [x] Polymorphic parser for 14 NMEA 0183 sentence types
- [x] Strict XOR checksum validation, error logging, and 3D KML export
- [ ] Add automated unit tests with GoogleTest and `ctest`
- [ ] Configure GitHub Actions CI for Windows and Ubuntu builds
- [ ] Add CLI flags (`--output-dir`, `--kml-only`) for configurable export paths

## References

- [`NMEASentenceStructure.txt`](NMEASentenceStructure.txt) — Local reference for NMEA 0183 sentence framing, talker/formatter IDs, and XOR checksum rules.
- [libkml](https://github.com/libkml/libkml) — C++ library used to construct and serialize OGC KML 2.2 tracklogs.

## License

Distributed under the MIT License. See [`LICENSE`](LICENSE) for details.