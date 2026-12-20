#include "Benchmark.h"
#include "RangeIndex.h"
#include <algorithm>
#include <chrono>
#include <functional>
#include <ostream>
#include <string>
#include <vector>


ExactLookupBenchmarkResult runExactLookupBenchmark(
    const std::vector<BookRecord>& books,
    const std::function<const BookRecord*(const std::string&)>& hashLookup,
    std::size_t queryCount) {
    ExactLookupBenchmarkResult result;
    result.recordCount = books.size(); result.queryCount = queryCount;
    if (books.empty() || queryCount == 0 || !hashLookup) {
        result.resultsMatch = books.empty() || queryCount == 0;
        return result;
    }
    std::vector<std::string> queries;
    queries.reserve(queryCount);
    for (std::size_t i = 0; i < queryCount; ++i)
        queries.push_back(books[(i * 7919) % books.size()].bookId);
    for (const auto& id : queries) {
        const BookRecord* expected = nullptr;
        for (const auto& book : books) if (book.bookId == id) { expected = &book; break; }
        const BookRecord* actual = hashLookup(id);
        if (!expected || !actual || expected->bookId != actual->bookId) return result;
    }
    const auto vectorStart = std::chrono::steady_clock::now();
    std::size_t vectorChecksum = 0;
    for (const auto& id : queries)
        for (const auto& book : books) if (book.bookId == id) { vectorChecksum += std::hash<std::string>{}(book.bookId); break; }
    const auto vectorEnd = std::chrono::steady_clock::now();
    const std::size_t rounds = 1000;   // lap de thoi gian du lon; ket qua do dung o vong dau
    std::size_t hashChecksum = 0;
    const auto hashStart = std::chrono::steady_clock::now();
    for (std::size_t r = 0; r < rounds; ++r) {
        for (const auto& id : queries) {
            const BookRecord* book = hashLookup(id);
            if (book && r == 0) hashChecksum += std::hash<std::string>{}(book->bookId);
        }
    }
    const auto hashEnd = std::chrono::steady_clock::now();
    result.vectorScanMilliseconds = std::chrono::duration<double, std::milli>(vectorEnd - vectorStart).count();
    result.hashTableMilliseconds = std::chrono::duration<double, std::milli>(hashEnd - hashStart).count() / rounds;
    result.resultsMatch = vectorChecksum == hashChecksum;
    return result;
}

void printExactLookupBenchmark(const ExactLookupBenchmarkResult& r, std::ostream& output) {
    output << "records=" << r.recordCount << ", queries=" << r.queryCount
           << ", vector_exact_ms=" << r.vectorScanMilliseconds
           << ", hash_table_ms=" << r.hashTableMilliseconds
           << ", results_match=" << (r.resultsMatch ? "true" : "false") << '\n';
}

BenchmarkResult runBenchmark(const std::vector<BookRecord>& books, const YearIndex& yearIndex,
                             std::size_t queryCount) {
    BenchmarkResult result;
    result.recordCount = books.size(); result.queryCount = queryCount;
    if (books.empty() || queryCount == 0) { result.resultsMatch = books.empty() || queryCount == 0; return result; }
    std::vector<std::pair<int, int>> queries;
    queries.reserve(queryCount);
    const int lowYear = std::min_element(books.begin(), books.end(), [](const auto& a, const auto& b) { return a.year < b.year; })->year;
    const int highYear = std::max_element(books.begin(), books.end(), [](const auto& a, const auto& b) { return a.year < b.year; })->year;
    for (std::size_t i = 0; i < queryCount; ++i) {
        const int a = lowYear + static_cast<int>((i * 37) % static_cast<std::size_t>(highYear - lowYear + 1));
        const int width = static_cast<int>(i % 3);
        queries.emplace_back(a, std::min(highYear, a + width));
    }
    // Validate exact result sets outside the timed sections; timings stay focused on query work.
    for (const auto& range : queries) {
        const int left = range.first, right = range.second;
        std::vector<std::string> expected;
        for (const auto& book : books) if (book.year >= left && book.year <= right) expected.push_back(book.bookId);
        auto actual = searchByYearRange(yearIndex, left, right);
        std::sort(expected.begin(), expected.end()); std::sort(actual.begin(), actual.end());
        if (expected != actual) { result.resultsMatch = false; return result; }
    }
    std::size_t checksumVector = 0, checksumTree = 0;
    const auto vectorStart = std::chrono::steady_clock::now();
    for (const auto& range : queries) {
        const int left = range.first, right = range.second;
        std::vector<std::string> found;
        for (const auto& book : books)
            if (book.year >= left && book.year <= right) found.push_back(book.bookId);
        for (const auto& id : found) checksumVector += std::hash<std::string>{}(id);
    }
    const auto vectorEnd = std::chrono::steady_clock::now();
    const auto treeStart = std::chrono::steady_clock::now();
    for (const auto& range : queries) {
        const int left = range.first, right = range.second;
        for (const auto& id : searchByYearRange(yearIndex, left, right)) checksumTree += std::hash<std::string>{}(id);
    }
    const auto treeEnd = std::chrono::steady_clock::now();
    result.vectorScanMilliseconds = std::chrono::duration<double, std::milli>(vectorEnd - vectorStart).count();
    result.multimapMilliseconds = std::chrono::duration<double, std::milli>(treeEnd - treeStart).count();
    result.resultsMatch = checksumVector == checksumTree; // Secondary guard against timed-path divergence.
    return result;
}

void printBenchmark(const BenchmarkResult& r, std::ostream& output) {
    output << "records=" << r.recordCount << ", queries=" << r.queryCount
           << ", vector_scan_ms=" << r.vectorScanMilliseconds
           << ", multimap_ms=" << r.multimapMilliseconds
           << ", results_match=" << (r.resultsMatch ? "true" : "false") << '\n';
}
