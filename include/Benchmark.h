#pragma once
#include "DataStructures.h"
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <vector>

struct ExactLookupBenchmarkResult {
    std::size_t recordCount = 0;
    std::size_t queryCount = 0;
    double vectorScanMilliseconds = 0.0;
    double hashTableMilliseconds = 0.0;
    bool resultsMatch = false;
};

struct BenchmarkResult {
    std::size_t recordCount = 0;
    std::size_t queryCount = 0;
    double vectorScanMilliseconds = 0.0;
    double multimapMilliseconds = 0.0;
    bool resultsMatch = false;
};

// Compares exact lookup in a vector with MC1's custom hash table through a callback.
// Pass getBook(catalog, id) from BookHashTable.cpp when the MC1 module is integrated.
ExactLookupBenchmarkResult runExactLookupBenchmark(
    const std::vector<BookRecord>& books,
    const std::function<const BookRecord*(const std::string&)>& hashLookup,
    std::size_t queryCount = 1000);
void printExactLookupBenchmark(const ExactLookupBenchmarkResult& result, std::ostream& output);

// Compares MC2 year-range queries (0-2 year spans) against a linear scan on the same records.
BenchmarkResult runBenchmark(const std::vector<BookRecord>& books, const YearIndex& yearIndex,
                             std::size_t queryCount = 1000);
void printBenchmark(const BenchmarkResult& result, std::ostream& output);
