// Test FileIO va Benchmark - Ky
// Bien dich (cung thu muc voi cac file .h/.cpp cua nhom):
//   g++ -std=c++17 -O2 test_io_benchmark.cpp FileIO.cpp RangeIndex.cpp BookHashTable.cpp Benchmark.cpp -o test_io_benchmark
// Chay (cung thu muc co books_10k.csv va books_100k.csv):
//   ./test_io_benchmark
#include "Benchmark.h"
#include "BookHashTable.h"
#include "FileIO.h"
#include "RangeIndex.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

static const std::string kHeader = "bookId,title,author,publisher,year,rating,totalCopies,availCopies";

static void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary);
    out << content;
}

// ---------- FileIO ----------

static void testLoadCleanFile() {
    writeFile("io_clean.csv", kHeader + "\nBK1,A,B,C,2020,4.2,2,2\nBK2,A,B,C,2021,3.0,2,1\n");
    std::vector<BookRecord> books;
    std::string err;
    assert(loadBooksCSV("io_clean.csv", books, &err));
    assert(books.size() == 2);
    assert(err.empty());
    assert(books[0].bookId == "BK1" && books[0].year == 2020 && books[0].rating == 4.2f);
    std::cout << "[PASS] FileIO: file dung dinh dang\n";
}

static void testCrlfBomAndNoHeader() {
    writeFile("io_crlf.csv", kHeader + "\r\nBK1,A,B,C,2020,4.2,2,2\r\n");
    std::vector<BookRecord> a;
    assert(loadBooksCSV("io_crlf.csv", a) && a.size() == 1);

    writeFile("io_bom.csv", "\xEF\xBB\xBF" + kHeader + "\nBK1,A,B,C,2020,4.2,2,2\n");
    std::vector<BookRecord> b;
    assert(loadBooksCSV("io_bom.csv", b) && b.size() == 1);

    writeFile("io_nohdr.csv", "BK1,A,B,C,2020,4.2,2,2\n");
    std::vector<BookRecord> c;
    assert(loadBooksCSV("io_nohdr.csv", c) && c.size() == 1);
    std::cout << "[PASS] FileIO: CRLF, BOM, khong co tieu de\n";
}

static void testBadRowsSkippedWithReason() {
    writeFile("io_bad.csv", kHeader + "\n"
        "BK1,A,B,C,2020,4.2,2,2\n"          // hop le
        "BK2,A,B,C,20x5,3,2,2\n"            // nam sai dinh dang
        "BK3,A,B,C,2022,nan,2,2\n"          // rating khong huu han
        "BK4,A,B,C,2022,9,2,2\n"            // rating ngoai [0,5]
        "BK5,A,B,C,2022,3,-1,0\n"           // so ban am
        "BK6,A,B,C,2022,3,2,3\n"            // availCopies > totalCopies
        "BK7,A,B,C,2022,3,2,2,THUA\n"       // thua cot
        ",A,B,C,2022,3,2,2\n"               // bookId rong
        "BK8,\"chua dong nhay,A,B,C,2022,3,2,2\n"  // nhay mo khong dong
        "BK9,12\" Ruler,A,P,2020,4.0,2,2\n");      // dau nhay giua truong: van hop le
    std::vector<BookRecord> books;
    std::string err;
    assert(loadBooksCSV("io_bad.csv", books, &err));
    assert(books.size() == 2);                      // chi BK1 va BK9
    assert(err.find("line 3") != std::string::npos);
    assert(err.find("line 4") != std::string::npos);
    assert(err.find("line 10") != std::string::npos);   // BK8: nhay mo khong dong
    std::cout << "[PASS] FileIO: dong loi bi bo va co ly do\n";
}

static void testDuplicateIdKeepsFirst() {
    writeFile("io_dup.csv", kHeader + "\nBK1,A,B,C,2020,4.0,2,2\nBK1,A2,B,C,1999,3.0,2,2\n");
    std::vector<BookRecord> books;
    std::string err;
    assert(loadBooksCSV("io_dup.csv", books, &err));
    assert(books.size() == 1 && books[0].year == 2020);
    assert(err.find("duplicate") != std::string::npos);
    std::cout << "[PASS] FileIO: bookId trung chi giu dong dau\n";
}

static void testEmptyAndMissing() {
    writeFile("io_empty.csv", "");
    std::vector<BookRecord> books{BookRecord()};
    assert(loadBooksCSV("io_empty.csv", books) && books.empty());

    std::string err;
    assert(!loadBooksCSV("khong_ton_tai_xyz.csv", books, &err));
    assert(!err.empty());
    std::cout << "[PASS] FileIO: file rong va file khong ton tai\n";
}

static void testSaveSkipsDeletedAndRoundTrips() {
    BookHashTable table;
    initTable(table);
    BookRecord a{"BK1", "Algorithms, 4th \"Ed\"", "Cormen", "MIT", 2009, 4.2f, 3, 2};
    BookRecord b{"BK2", "Dong1\nDong2", "X", "Y", 2010, 3.1f, 1, 1};
    BookRecord c{"BK3", "Da xoa", "Z", "W", 2011, 0.0f, 1, 1};
    assert(putBook(table, a) && putBook(table, b) && putBook(table, c));
    assert(removeBook(table, "BK3"));

    std::string err;
    assert(saveBooksCSV("io_save.csv", table, &err));

    std::vector<BookRecord> back;
    assert(loadBooksCSV("io_save.csv", back, &err));
    assert(back.size() == 2);                         // BK3 da xoa khong duoc ghi
    for (const auto& r : back) assert(r.bookId != "BK3");
    for (const auto& r : back) {
        if (r.bookId == "BK1") {
            assert(r.title == a.title && r.author == a.author && r.rating == 4.2f);
        }
        if (r.bookId == "BK2") {
            assert(r.title == "Dong1 Dong2");        // xuong dong doi thanh dau cach
        }
    }
    std::cout << "[PASS] FileIO: luu roi nap lai, bo qua sach da xoa\n";
}

static void testSaveFailsOnBadPath() {
    BookHashTable table;
    initTable(table);
    std::string err;
    assert(!saveBooksCSV("khong_co_thu_muc/out.csv", table, &err));
    assert(!err.empty());
    std::cout << "[PASS] FileIO: ghi that bai thi bao loi\n";
}

// ---------- Benchmark ----------
// Yeu cau de: do o 2 moc quy mo cach nhau it nhat 10 lan, tren du lieu that.

static bool benchmarkOn(const std::string& csvPath, const std::string& label) {
    std::vector<BookRecord> books;
    std::string err;
    assert(loadBooksCSV(csvPath, books, &err));
    assert(!books.empty());

    YearIndex yi;
    RatingIndex ri;
    for (const auto& b : books) addToIndex(yi, ri, b);

    BookHashTable table;
    initTable(table, int(books.size() * 2));
    for (const auto& b : books) assert(putBook(table, b));

    // MC2: truy van khoang nam, so voi duyet tuyen tinh
    BenchmarkResult r2 = runBenchmark(books, yi, 1000);
    assert(r2.resultsMatch);
    assert(r2.recordCount == books.size());

    // MC1: tra cuu theo ma, so voi duyet tuyen tinh
    auto lookup = [&](const std::string& id) -> const BookRecord* { return getBook(table, id); };
    ExactLookupBenchmarkResult r1 = runExactLookupBenchmark(books, lookup, 1000);
    assert(r1.resultsMatch);

    std::cout << "[PASS] Benchmark " << label << " (" << books.size() << " ban ghi)\n";
    printBenchmark(r2, std::cout);
    printExactLookupBenchmark(r1, std::cout);
    return true;
}

int main() {
    testLoadCleanFile();
    testCrlfBomAndNoHeader();
    testBadRowsSkippedWithReason();
    testDuplicateIdKeepsFirst();
    testEmptyAndMissing();
    testSaveSkipsDeletedAndRoundTrips();
    testSaveFailsOnBadPath();

    benchmarkOn("books_10k.csv", "10.000");
    benchmarkOn("books_100k.csv", "100.000");

    std::cout << "TAT CA TEST DEU PASS\n";
    return 0;
}
