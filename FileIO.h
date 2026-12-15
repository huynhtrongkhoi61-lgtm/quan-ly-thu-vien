#pragma once
#include "DataStructures.h"
#include "BookHashTable.h"
#include <string>
#include <vector>

bool loadBooksCSV(const std::string& filePath, std::vector<BookRecord>& books,
                  std::string* errorMessage = nullptr);
bool saveBooksCSV(const std::string& filePath, const BookHashTable& table,
                  std::string* errorMessage = nullptr);
