#include "RangeIndex.h"
#include <cmath>
#include <utility>

void addToIndex(YearIndex& yearIdx, RatingIndex& ratingIdx, const BookRecord& book) {
    //Thêm vào trực tiếp luôn mà không cần phải tạo ra 1 bản sao pair như insert
    yearIdx.emplace(book.year, book.bookId);
    ratingIdx.emplace(book.rating, book.bookId);
}

bool removeFromIndex(YearIndex& yearIdx, RatingIndex& ratingIdx, const BookRecord& book) {
    auto yRange = yearIdx.equal_range(book.year);
    auto yIt = yRange.second;
    for (auto it = yRange.first; it != yRange.second; ++it) {
        if (it->second == book.bookId) {
            yIt = it;
            break;
        }
    }

    auto rRange = ratingIdx.equal_range(book.rating);
    auto rIt = rRange.second;
    for (auto it = rRange.first; it != rRange.second; ++it) {
        if (it->second == book.bookId) {
            rIt = it;
            break;
        }
    }

    if (yIt == yRange.second || rIt == rRange.second) {
        return false;
    }

    yearIdx.erase(yIt);
    ratingIdx.erase(rIt);
    return true;
}

vector<string> searchByYearRange(const YearIndex& yearIdx, int minYear, int maxYear) {
    if (minYear > maxYear) {
        swap(minYear, maxYear);
    }

    vector<string> results;
    //Iterator trỏ vào phần tử đầu tiên có key là minYear
    const auto itLow = yearIdx.lower_bound(minYear);
    //Iterator trỏ vào phần tử cuối có key ngay sau maxYear
    const auto itHigh = yearIdx.upper_bound(maxYear);

    for (auto it = itLow; it != itHigh; ++it) {
        results.push_back(it->second);
    }
    return results;
}

vector<string> searchByRatingRange(const RatingIndex& ratingIdx, float minRating, float maxRating) {
    //Is Not a Number -> (isnan)
    if (isnan(minRating) || isnan(maxRating)) {
        return {};
    }
    if (minRating > maxRating) {
        swap(minRating, maxRating);
    }

    vector<string> results;
    const auto itLow = ratingIdx.lower_bound(minRating);
    const auto itHigh = ratingIdx.upper_bound(maxRating);

    for (auto it = itLow; it != itHigh; ++it) {
        results.push_back(it->second);
    }
    return results;
}