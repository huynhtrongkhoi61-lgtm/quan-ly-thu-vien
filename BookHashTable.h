#ifndef BOOKHASHTABLE_H
#define BOOKHASHTABLE_H

#include "DataStructures.h"

void initTable(BookHashTable& table, int initialCapacity = 16384);
size_t hashKey(const string& bookId, int capacity);
bool putBook(BookHashTable& table, const BookRecord& book);
BookRecord* getBook(BookHashTable& table, const string& bookId);
bool removeBook(BookHashTable& table, const string& bookId);
void rehashTable(BookHashTable& table, int newCapacity);
bool updateBook(BookHashTable& table, const BookRecord& updatedBook);

#endif