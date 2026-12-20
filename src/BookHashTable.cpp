#include "BookHashTable.h"

// Ham phu kiem tra so nguyen to de chon kich thuoc bang bam
static bool isPrime(int n) {
    if (n < 2) return false;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return false;
    }
    return true;
}

static int nextPrime(int n) {
    if (n <= 2) return 2;
    while (!isPrime(n)) {
        n++;
    }
    return n;
}

void initTable(BookHashTable& table, int initialCapacity) {
    int cap = nextPrime(initialCapacity);
    table.capacity = cap;
    table.count = 0;
    table.tombstones = 0;
    table.slots.clear();
    table.slots.resize(cap);
}

size_t hashKey(const string& bookId, int capacity) {
    size_t h = 0;
    for (int i = 0; i < (int)bookId.length(); i++) {
        h = h * 31 + (unsigned char)bookId[i];
    }
    return h % capacity;
}

void rehashTable(BookHashTable& table, int newCapacity) {
    int cap = nextPrime(newCapacity);
    vector<HashSlot> oldSlots = table.slots;

    table.slots.clear();
    table.slots.resize(cap);
    table.capacity = cap;
    table.count = 0;
    table.tombstones = 0;

    // Bam lai cac sach dang con trong bang, bo qua cac o da xoa
    for (int i = 0; i < (int)oldSlots.size(); i++) {
        if (oldSlots[i].state == SLOT_OCCUPIED) {
            putBook(table, oldSlots[i].data);
        }
    }
}

bool putBook(BookHashTable& table, const BookRecord& book) {
    if (table.capacity == 0) {
        initTable(table);
    }

    // Kiem tra he so tai (load factor >= 0.5 thi rehash)
    double loadFactor = (double)(table.count + table.tombstones) / table.capacity;
    if (loadFactor >= 0.5) {
        int newCap = (table.count * 4 >= table.capacity) ? table.capacity * 2 : table.capacity;
        rehashTable(table, newCap);
    }

    size_t h = hashKey(book.bookId, table.capacity);
    int firstTombstone = -1;

    for (int i = 0; i < table.capacity; i++) {
        size_t idx = (h + (size_t)i * i) % table.capacity;

        if (table.slots[idx].state == SLOT_EMPTY) {
            if (firstTombstone != -1) {
                idx = firstTombstone;
                table.tombstones--;
            }
            table.slots[idx].data = book;
            table.slots[idx].state = SLOT_OCCUPIED;
            table.count++;
            return true;
        }
        else if (table.slots[idx].state == SLOT_OCCUPIED) {
            if (table.slots[idx].data.bookId == book.bookId) {
                table.slots[idx].data = book;
                return true;
            }
        }
        else if (table.slots[idx].state == SLOT_TOMBSTONE) {
            if (firstTombstone == -1) {
                firstTombstone = (int)idx;
            }
        }
    }

    if (firstTombstone != -1) {
        table.slots[firstTombstone].data = book;
        table.slots[firstTombstone].state = SLOT_OCCUPIED;
        table.tombstones--;
        table.count++;
        return true;
    }

    return false;
}

BookRecord* getBook(BookHashTable& table, const string& bookId) {
    if (table.capacity == 0 || table.count == 0) {
        return nullptr;
    }

    size_t h = hashKey(bookId, table.capacity);

    for (int i = 0; i < table.capacity; i++) {
        size_t idx = (h + (size_t)i * i) % table.capacity;

        if (table.slots[idx].state == SLOT_EMPTY) {
            return nullptr;
        }
        if (table.slots[idx].state == SLOT_OCCUPIED && table.slots[idx].data.bookId == bookId) {
            return &table.slots[idx].data;
        }
    }

    return nullptr;
}

bool removeBook(BookHashTable& table, const string& bookId) {
    if (table.capacity == 0 || table.count == 0) {
        return false;
    }

    size_t h = hashKey(bookId, table.capacity);

    for (int i = 0; i < table.capacity; i++) {
        size_t idx = (h + (size_t)i * i) % table.capacity;

        if (table.slots[idx].state == SLOT_EMPTY) {
            return false;
        }
        if (table.slots[idx].state == SLOT_OCCUPIED && table.slots[idx].data.bookId == bookId) {
            table.slots[idx].state = SLOT_TOMBSTONE;
            table.count--;
            table.tombstones++;
            return true;
        }
    }

    return false;
}

bool updateBook(BookHashTable& table, const BookRecord& updatedBook) {
    BookRecord* b = getBook(table, updatedBook.bookId);
    if (b == nullptr) {
        return false;
    }
    *b = updatedBook;
    return true;
}