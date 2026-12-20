#pragma once

#include "DataStructures.h"

void addToIndex(YearIndex& yearIdx, RatingIndex& ratingIdx, const BookRecord& book);
bool removeFromIndex(YearIndex& yearIdx, RatingIndex& ratingIdx, const BookRecord& book);
vector<string> searchByYearRange(const YearIndex& yearIdx, int minYear, int maxYear);
vector<string> searchByRatingRange(const RatingIndex& ratingIdx, float minRating, float maxRating);

