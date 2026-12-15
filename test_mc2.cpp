// Test don gian cho RangeIndex (MC2)
// Bien dich: g++ -std=c++17 test_mc2.cpp RangeIndex.cpp -o test_mc2.exe
#include "RangeIndex.h"
#include <cassert>
#include <iostream>

static BookRecord makeBook(const string& id, int year, float rating) {
    BookRecord b;
    b.bookId = id; b.year = year; b.rating = rating;
    return b;
}

int main() {
    YearIndex yi;
    RatingIndex ri;

    // Them 3 sach
    addToIndex(yi, ri, makeBook("A", 2020, 3.5f));
    addToIndex(yi, ri, makeBook("B", 2021, 4.0f));
    addToIndex(yi, ri, makeBook("C", 2021, 2.0f));

    // Tim theo nam: khoang dong [2020, 2021]
    vector<string> r1 = searchByYearRange(yi, 2020, 2021);
    assert(r1.size() == 3);
    cout << "Tim nam 2020-2021: " << r1.size() << " sach (mong doi 3)\n";

    // Tim theo nam: chi nam 2021
    vector<string> r2 = searchByYearRange(yi, 2021, 2021);
    assert(r2.size() == 2);
    cout << "Tim nam 2021: " << r2.size() << " sach (mong doi 2)\n";

    // Tim theo rating: [3.0, 4.0]
    vector<string> r3 = searchByRatingRange(ri, 3.0f, 4.0f);
    assert(r3.size() == 2);
    cout << "Tim rating 3.0-4.0: " << r3.size() << " sach (mong doi 2)\n";

    // Xoa sach B, roi tim lai
    assert(removeFromIndex(yi, ri, makeBook("B", 2021, 4.0f)));
    vector<string> r4 = searchByYearRange(yi, 2021, 2021);
    assert(r4.size() == 1 && r4[0] == "C");
    cout << "Sau khi xoa B, nam 2021 con: " << r4.size() << " sach (mong doi 1)\n";

    // Khoang rong: khong co ket qua
    assert(searchByYearRange(yi, 1900, 1950).empty());
    cout << "Khoang 1900-1950: rong (dung)\n";

    cout << "Tat ca test deu PASS\n";
    return 0;
}
