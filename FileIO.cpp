#include "FileIO.h"
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <unordered_set>
#include <utility>

namespace {
const char* const kHeader = "bookId,title,author,publisher,year,rating,totalCopies,availCopies";

bool parseCsvRow(const std::string& line, std::vector<std::string>& fields) {
    fields.clear();
    std::string field;
    bool quoted = false;
    bool fieldStarted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { field += '"'; ++i; }
                else quoted = false;
            } else field += ch;
        } else if (ch == ',') {
            fields.push_back(std::move(field)); field.clear(); fieldStarted = false;
        } else if (ch == '"' && !fieldStarted) {          
            quoted = true; fieldStarted = true;
        } else {
            field += ch; fieldStarted = true;
        }
    }
    if (quoted) return false;                             
    fields.push_back(std::move(field));
    return true;
}

std::string csvEscape(const std::string& value) {
    std::string clean = value;
    for (char& ch : clean) if (ch == '\r' || ch == '\n') ch = ' ';  
    if (clean.find_first_of(",\"") == std::string::npos) return clean;
    std::string escaped = "\"";
    for (char ch : clean) { if (ch == '"') escaped += '"'; escaped += ch; }
    return escaped + '"';
}

bool parseInt(const std::string& text, int& value) {
    std::istringstream in(text);
    in >> value;
    return !in.fail() && in.peek() == std::char_traits<char>::eof();
}

bool parseFloat(const std::string& text, float& value) {
    char* end = nullptr;
    errno = 0;
    value = std::strtof(text.c_str(), &end);
    return errno == 0 && end != text.c_str() && *end == '\0' && std::isfinite(value);
}

void setError(std::string* target, const std::string& message) { if (target) *target = message; }
}  

bool loadBooksCSV(const std::string& filePath, std::vector<BookRecord>& books, std::string* errorMessage) {
    std::ifstream input(filePath, std::ios::binary);
    if (!input) { setError(errorMessage, "Cannot open CSV for reading: " + filePath); return false; }

    std::vector<BookRecord> loaded;
    std::unordered_set<std::string> seenIds;
    std::string warnings;
    std::string line;
    std::vector<std::string> fields;
    std::size_t lineNumber = 0;

    auto skip = [&](const std::string& reason) {
        warnings += "line " + std::to_string(lineNumber) + ": " + reason + "; ";
    };

    while (std::getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // UTF-8 BOM
        if (!line.empty() && line.back() == '\r') line.pop_back();                       // CRLF
        if (line.empty()) continue;
        if (lineNumber == 1 && line.rfind("bookId", 0) == 0) continue;                    // header

        if (!parseCsvRow(line, fields) || fields.size() != 8) { skip("wrong column count or broken quotes"); continue; }

        BookRecord book;
        book.bookId = fields[0]; book.title = fields[1]; book.author = fields[2]; book.publisher = fields[3];
        if (book.bookId.empty()) { skip("empty bookId"); continue; }
        if (!parseInt(fields[4], book.year) || !parseFloat(fields[5], book.rating) ||
            !parseInt(fields[6], book.totalCopies) || !parseInt(fields[7], book.availCopies)) {
            skip("invalid number"); continue;
        }
        if (book.rating < 0.0f || book.rating > 5.0f) { skip("rating outside [0, 5]"); continue; }
        if (book.totalCopies < 0 || book.availCopies < 0 || book.availCopies > book.totalCopies) {
            skip("invalid copies (need 0 <= availCopies <= totalCopies)"); continue;
        }
        if (!seenIds.insert(book.bookId).second) { skip("duplicate bookId " + book.bookId); continue; }

        loaded.push_back(std::move(book));
    }
    if (input.bad()) { setError(errorMessage, "I/O error while reading CSV: " + filePath); return false; }

    books.swap(loaded);
    setError(errorMessage, warnings);  
    return true;
}

bool saveBooksCSV(const std::string& filePath, const BookHashTable& table, std::string* errorMessage) {
    std::ofstream output(filePath, std::ios::trunc | std::ios::binary);
    if (!output) { setError(errorMessage, "Cannot open CSV for writing: " + filePath); return false; }

    output << std::setprecision(std::numeric_limits<float>::max_digits10);
    output << kHeader << '\n';
    for (const HashSlot& slot : table.slots) {          
        if (slot.state != SLOT_OCCUPIED) continue;
        const BookRecord& book = slot.data;
        output << csvEscape(book.bookId) << ',' << csvEscape(book.title) << ',' << csvEscape(book.author) << ','
               << csvEscape(book.publisher) << ',' << book.year << ',' << book.rating << ','
               << book.totalCopies << ',' << book.availCopies << '\n';
    }
    output.flush();
    if (!output) { setError(errorMessage, "I/O error while writing CSV: " + filePath); return false; }
    setError(errorMessage, "");
    return true;
}
