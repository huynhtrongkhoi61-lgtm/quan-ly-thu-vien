#include <iostream>
#include <vector>
#include <string>
#include "DataStructures.h"
#include "BookHashTable.h"
#include "InvertedIndex.h"

using namespace std;

int main() {
    BookHashTable catalog;
    InvertedIndex searchIndex;

    initTable(catalog, 17);

    BookRecord b1 = {"BK001", "Clean Code: A Handbook of Agile Software Craftsmanship", "Robert C. Martin", "Prentice Hall", 2008, 4.8f, 5, 5};
    BookRecord b2 = {"BK002", "Giai Thuat Va Lap Trinh", "Le Minh Hoang", "NXB Dai Hoc Quoc Gia", 2002, 4.9f, 10, 8};
    BookRecord b3 = {"BK003", "Cau Truc Du Lieu Va Giai Thuat", "Nguyen Van A", "NXB Giao Duc", 2020, 4.5f, 4, 4};

    putBook(catalog, b1);
    putBook(catalog, b2);
    putBook(catalog, b3);

    rebuildSearchIndex(searchIndex, catalog);

    cout << "=== Test 1: Tim kiem khong phan biet hoa thuong + dau cau ===\n";
    vector<BookRecord*> r1 = searchBooksByKeywords(searchIndex, catalog, "CLEAN, code!");
    cout << "So ket qua cho 'CLEAN, code!': " << r1.size() << "\n";
    for (int i = 0; i < (int)r1.size(); i++) {
        cout << " - [" << r1[i]->bookId << "] " << r1[i]->title << "\n";
    }

    cout << "\n=== Test 2: Tim nhieu tu khoa (phep giao) ===\n";
    vector<BookRecord*> r2 = searchBooksByKeywords(searchIndex, catalog, "giai thuat trinh");
    cout << "So ket qua cho 'giai thuat trinh': " << r2.size() << "\n";
    for (int i = 0; i < (int)r2.size(); i++) {
        cout << " - [" << r2[i]->bookId << "] " << r2[i]->title << "\n";
    }

    cout << "\n=== Test 3: Tu khoa khong ton tai ===\n";
    vector<BookRecord*> r3 = searchBooksByKeywords(searchIndex, catalog, "khongcotukhoanay");
    cout << "So ket qua: " << r3.size() << " (mong doi: 0)\n";

    cout << "\n=== Test 4: Xoa sach va kiem tra lai chi muc ===\n";
    BookRecord oldB2 = *getBook(catalog, "BK002");
    removeBook(catalog, "BK002");
    removeBookFromIndex(searchIndex, oldB2);

    vector<BookRecord*> r4 = searchBooksByKeywords(searchIndex, catalog, "trinh");
    cout << "So ket qua cho 'trinh' sau khi xoa BK002: " << r4.size() << " (mong doi: 0)\n";

    return 0;
}