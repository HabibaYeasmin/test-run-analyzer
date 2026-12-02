#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n\f");
    if (first == std::string::npos) {
        return "";
    }

    const auto last = text.find_last_not_of(" \t\r\n\f");
    return text.substr(first, last - first + 1);
}

std::string lowercase(std::string text) {
    for (char& character : text) {
        character = static_cast<char>(
            std::tolower(static_cast<unsigned char>(character))
        );
    }
    return text;
}

std::vector<std::string> splitRow(const std::string& row, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (std::size_t i = 0; i < row.size(); ++i) {
        const char character = row[i];

        if (delimiter == ',' && character == '"') {
            if (inQuotes && i + 1 < row.size() && row[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (character == delimiter && !inQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += character;
        }
    }

    fields.push_back(trim(field));
    return fields;
}

int report(std::istream& input, const std::string& filename, bool fromPdf) {
    const std::regex pdfColumnGap(" {2,}");
    std::string row;
    char delimiter = ',';
    std::size_t idColumn = 0;
    std::size_t statusColumn = 0;
    bool foundHeader = false;

    int passed = 0;
    int notRun = 0;
    int needsReview = 0;
    std::vector<std::string> failedIds;

    while (std::getline(input, row)) {
        if (row.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            row.erase(0, 3);
        }
        if (trim(row).empty()) {
            continue;
        }

        if (fromPdf) {
            row = std::regex_replace(trim(row), pdfColumnGap, "\t");
        }

        if (!foundHeader) {
            delimiter = row.find('\t') != std::string::npos ? '\t' : ',';
            auto headers = splitRow(row, delimiter);

            for (auto& header : headers) {
                header = lowercase(header);
            }

            const auto id = std::find(headers.begin(), headers.end(), "test_id");
            const auto status = std::find(headers.begin(), headers.end(), "status");

            if (id != headers.end() && status != headers.end()) {
                idColumn = static_cast<std::size_t>(id - headers.begin());
                statusColumn = static_cast<std::size_t>(status - headers.begin());
                foundHeader = true;
            }
            continue;
        }

        const auto fields = splitRow(row, delimiter);
        if (idColumn >= fields.size() || statusColumn >= fields.size() ||
            fields[idColumn].empty()) {
            ++needsReview;
            continue;
        }

        const std::string& id = fields[idColumn];
        const std::string status = lowercase(fields[statusColumn]);

        // Skip repeated headers, such as those on later PDF pages.
        if (lowercase(id) == "test_id" && status == "status") {
            continue;
        }

        if (status == "pass") {
            ++passed;
        } else if (status == "fail") {
            failedIds.push_back(id);
        } else if (status == "not_run") {
            ++notRun;
        } else {
            ++needsReview;
        }
    }

    if (!foundHeader) {
        std::cout << "Could not find test_id and status columns.\n";
        return 1;
    }

    std::cout << "Source: " << filename << '\n';
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failedIds.size() << '\n';
    std::cout << "Not run: " << notRun << '\n';
    std::cout << "Needs review: " << needsReview << '\n';

    if (!failedIds.empty()) {
        std::cout << "Failed test IDs:\n";
        for (const auto& id : failedIds) {
            std::cout << "- " << id << '\n';
        }
    }

    return 0;
}

int readTextReport(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) {
        std::cout << "Could not open " << filename << '\n';
        return 1;
    }

    return report(input, filename, false);
}

#ifndef _WIN32
std::string quoteFilename(const std::string& filename) {
    std::string quoted = "'";
    for (char character : filename) {
        if (character == '\'') {
            quoted += "'\\''";
        } else {
            quoted += character;
        }
    }
    return quoted + "'";
}
#endif

int readPdfReport(const std::string& filename) {
#ifdef _WIN32
    std::cout << "Direct PDF reading requires pdftotext in a Linux or macOS "
                 "environment. You can export the table to CSV and read it here.\n";
    return 1;
#else
    // A leading dash must be treated as part of the filename.
    const std::string path =
        filename.front() == '-' ? "./" + filename : filename;

    const std::string command =
        "pdftotext -layout " + quoteFilename(path) + " -";

    FILE* pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
        std::cout << "Could not start pdftotext.\n";
        return 1;
    }

    std::string text;
    char buffer[4096];
    while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        text += buffer;
    }

    if (pclose(pipe) != 0) {
        std::cout << "Could not extract PDF text. Check the filename "
                     "and make sure pdftotext is installed.\n";
        return 1;
    }

    std::istringstream input(text);
    return report(input, filename, true);
#endif
}

int main(int argc, char* argv[]) {
    const std::string filename = argc > 1 ? argv[1] : "seemo.txt";
    const auto dot = filename.find_last_of('.');
    const std::string extension =
        dot == std::string::npos ? "" : lowercase(filename.substr(dot));

    if (extension == ".csv" || extension == ".txt" || extension == ".tsv") {
        return readTextReport(filename);
    }

    if (extension == ".pdf") {
        return readPdfReport(filename);
    }

    std::cout << "Unsupported file type. Use .csv, .txt, .tsv, or .pdf.\n";
    return 1;
}
