#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "DataStructures.h"
#include "BookHashTable.h"
#include "RangeIndex.h"
#include "FileIO.h"
#include "Benchmark.h"
#include "LoanManager.h"
#include "LRUCache.h"
#include "InvertedIndex.h"

using namespace std;

// =========================================================
// HAM HO TRO NHAP XUAT AN TOAN
// =========================================================
static void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

static bool readInt(const string& prompt, int& out) {
    cout << prompt;
    if (!(cin >> out)) {
        clearInput();
        cout << "[Loi] Gia tri so nguyen khong hop le!\n";
        return false;
    }
    clearInput();
    return true;
}

static bool readFloat(const string& prompt, float& out) {
    cout << prompt;
    if (!(cin >> out)) {
        clearInput();
        cout << "[Loi] Gia tri so thuc khong hop le!\n";
        return false;
    }
    clearInput();
    return true;
}

static void printBook(const BookRecord* b) {
    if (b == nullptr) return;
    cout << "Ma: " << b->bookId
         << " | Ten: " << b->title
         << " | Tac gia: " << b->author
         << " | NXB: " << b->publisher
         << " | Nam: " << b->year
         << " | Rating: " << fixed << setprecision(1) << b->rating
         << " | Con lai: " << b->availCopies << "/" << b->totalCopies << "\n";
}

static void printLoan(const LoanRecord& r) {
    cout << "Phieu: " << r.loanId
         << " | MSSV: " << r.studentId
         << " | Ma sach: " << r.bookId
         << " | SL: " << r.quantity
         << " | Muon: " << r.borrowDate
         << " | Han tra: " << r.dueDate
         << " | Trang thai: " << (r.isReturned ? "Da tra" : "Dang muon") << "\n";
}

// =========================================================
// HAM DONG BO DU LIEU TOAN HE THONG (5 MODULE)
// =========================================================
static bool loadSystemBooks(
    const string& filePath,
    BookHashTable& catalog,
    YearIndex& yearIndex,
    RatingIndex& ratingIndex,
    LRUCache& recentBooks,
    InvertedIndex& searchIndex
) {
    vector<BookRecord> books;
    string err;
    if (!loadBooksCSV(filePath, books, &err)) {
        cout << "[Loi] Khong the doc file " << filePath << ": " << err << "\n";
        return false;
    }

    int cap = max(16384, static_cast<int>(books.size()) * 2 + 100);
    initTable(catalog, cap);
    yearIndex.clear();
    ratingIndex.clear();
    searchIndex.wordToBooks.clear();
    initCache(recentBooks, DEFAULT_LRU_CAPACITY);

    for (const auto& b : books) {
        putBook(catalog, b);
        addToIndex(yearIndex, ratingIndex, b);
        indexBook(searchIndex, b);
    }

    cout << "[OK] Da nap " << books.size() << " dau sach tu " << filePath
         << " va dong bo MC1, MC2, MC4, MC5.\n";
    return true;
}

static void runBenchmarkForFile(const string& filePath, size_t queryCount) {
    vector<BookRecord> books;
    string err;
    if (!loadBooksCSV(filePath, books, &err)) {
        cout << "[Bo qua] Khong mo duoc " << filePath << " (" << err << ")\n";
        return;
    }

    BookHashTable tmpTable;
    initTable(tmpTable, static_cast<int>(books.size()) * 2 + 100);
    YearIndex tmpYear;
    RatingIndex tmpRating;
    for (const auto& b : books) {
        putBook(tmpTable, b);
        addToIndex(tmpYear, tmpRating, b);
    }

    cout << "\n--- Benchmark: " << filePath << " (" << books.size() << " sach, " << queryCount << " truy van) ---\n";
    auto exactRes = runExactLookupBenchmark(
        books,
        [&](const string& id) -> const BookRecord* { return getBook(tmpTable, id); },
        queryCount
    );
    cout << "  [MC1 Exact Lookup] ";
    printExactLookupBenchmark(exactRes, cout);

    auto rangeRes = runBenchmark(books, tmpYear, queryCount);
    cout << "  [MC2 Year Range]   ";
    printBenchmark(rangeRes, cout);
}

int main() {
    // Quy uoc ten bien dung chung cua nhom
    BookHashTable catalog;
    YearIndex yearIndex;
    RatingIndex ratingIndex;
    LoanManager loanManager;
    LRUCache recentBooks;
    InvertedIndex searchIndex;

    string booksFile = "books_10k.csv";
    string loansFile = "loans.csv";

    initTable(catalog, 16384);
    initCache(recentBooks, DEFAULT_LRU_CAPACITY);

    // Tu dong nap du lieu khi khoi dong
    if (!loadSystemBooks(booksFile, catalog, yearIndex, ratingIndex, recentBooks, searchIndex)) {
        cout << "[Canh bao] Khoi dong voi kho sach rong. Ban co the them sach hoac nap CSV o menu.\n";
    }
    if (loadLoansCSV(loanManager, loansFile)) {
        cout << "[OK] Da nap " << loanManager.loansById.size() << " phieu muon tu " << loansFile << "\n";
    } else {
        cout << "[Canh bao] Chua co file " << loansFile << " — khoi dong danh sach muon rong.\n";
    }

    int choice = -1;
    while (true) {
        cout << "\n================ HE THONG QUAN LY THU VIEN (DSA - 5 MODULES) ================\n";
        cout << " 1. [MC1] Tra cuu chinh xac sach theo ma O(1) (+ luu LRU)\n";
        cout << " 2. [MC5] Tim kiem sach theo tu khoa nhieu chu (Inverted Index)\n";
        cout << " 3. [MC2] Loc sach theo khoang Nam xuat ban (std::multimap)\n";
        cout << " 4. [MC2] Loc sach theo khoang Danh gia / Rating (std::multimap)\n";
        cout << " 5. [MC1+2+5] Them sach moi vao he thong\n";
        cout << " 6. [MC1+2+5] Cap nhat thong tin sach\n";
        cout << " 7. [MC1+2+4+5] Xoa sach khoi he thong\n";
        cout << " 8. [MC3] Muon sach (tru kho MC1 + day vao Min-Heap)\n";
        cout << " 9. [MC3] Tra sach (Lazy Deletion + cong lai kho MC1)\n";
        cout << "10. [MC3] Xem Top K phieu qua han lau nhat & tinh tien phat\n";
        cout << "11. [MC4] Xem danh sach sach vua xem gan nhat (LRU Cache - DLL)\n";
        cout << "12. [MC2] Chay Benchmark hieu nang 10k vs 100k dong\n";
        cout << "13. [CSV] Nap lai du lieu (10k / 100k) hoac Luu toan bo ra CSV\n";
        cout << " 0. Thoat (va giai phong bo nho LRU Cache)\n";
        cout << "=============================================================================\n";

        if (!readInt("Chon chuc nang: ", choice)) continue;

        if (choice == 0) {
            destroyCache(recentBooks);
            cout << "Da giai phong bo nho LRU Cache. Tam biet!\n";
            break;
        }
        else if (choice == 1) {
            string bookId;
            cout << "Nhap ma sach (VD: BK000001): ";
            getline(cin, bookId);

            BookRecord* found = getBook(catalog, bookId);
            if (found != nullptr) {
                touchBook(recentBooks, found->bookId);
                printBook(found);
            } else {
                cout << "Khong tim thay sach co ma: " << bookId << "\n";
            }
        }
        else if (choice == 2) {
            string keyword;
            cout << "Nhap tu khoa tim kiem: ";
            getline(cin, keyword);

            vector<BookRecord*> matches = searchBooksByKeywords(searchIndex, catalog, keyword);
            cout << "Tim thay " << matches.size() << " sach (hien thi toi da 20 ket qua dau):\n";
            int limit = min(static_cast<int>(matches.size()), 20);
            for (int i = 0; i < limit; ++i) {
                printBook(matches[i]);
            }
        }
        else if (choice == 3) {
            int minY, maxY;
            if (!readInt("Nhap nam bat dau: ", minY)) continue;
            if (!readInt("Nhap nam ket thuc: ", maxY)) continue;

            vector<string> ids = searchByYearRange(yearIndex, minY, maxY);
            cout << "Tim thay " << ids.size() << " sach trong khoang nam (hien thi toi da 20):\n";
            int limit = min(static_cast<int>(ids.size()), 20);
            for (int i = 0; i < limit; ++i) {
                printBook(getBook(catalog, ids[i]));
            }
        }
        else if (choice == 4) {
            float minR, maxR;
            if (!readFloat("Nhap rating toi thieu (0.0 - 5.0): ", minR)) continue;
            if (!readFloat("Nhap rating toi da (0.0 - 5.0): ", maxR)) continue;

            vector<string> ids = searchByRatingRange(ratingIndex, minR, maxR);
            cout << "Tim thay " << ids.size() << " sach trong khoang rating (hien thi toi da 20):\n";
            int limit = min(static_cast<int>(ids.size()), 20);
            for (int i = 0; i < limit; ++i) {
                printBook(getBook(catalog, ids[i]));
            }
        }
        else if (choice == 5) {
            BookRecord b;
            cout << "Nhap ma sach: "; getline(cin, b.bookId);
            if (b.bookId.empty()) { cout << "[Loi] Ma sach khong duoc rong!\n"; continue; }
            if (getBook(catalog, b.bookId) != nullptr) {
                cout << "[Loi] Ma sach da ton tai! Hay dung chuc nang 6 de cap nhat.\n";
                continue;
            }
            cout << "Nhap ten sach: "; getline(cin, b.title);
            cout << "Nhap tac gia: "; getline(cin, b.author);
            cout << "Nhap NXB: "; getline(cin, b.publisher);
            if (!readInt("Nhap nam xuat ban: ", b.year)) continue;
            if (!readFloat("Nhap rating (0.0 - 5.0): ", b.rating)) continue;
            if (!readInt("Nhap tong so ban: ", b.totalCopies)) continue;
            b.availCopies = b.totalCopies;

            if (putBook(catalog, b)) {
                addToIndex(yearIndex, ratingIndex, b);
                indexBook(searchIndex, b);
                cout << "[OK] Da them sach va dong bo MC1, MC2, MC5!\n";
            } else {
                cout << "[Loi] Them sach that bai!\n";
            }
        }
        else if (choice == 6) {
            string bookId;
            cout << "Nhap ma sach can sua: ";
            getline(cin, bookId);
            BookRecord* existing = getBook(catalog, bookId);
            if (!existing) {
                cout << "Khong tim thay sach co ma: " << bookId << "\n";
                continue;
            }
            BookRecord oldBook = *existing;
            BookRecord updated = oldBook;

            cout << "Thong tin hien tai:\n";
            printBook(&oldBook);

            string tmp;
            cout << "Ten moi (Enter de giu nguyen): "; getline(cin, tmp);
            if (!tmp.empty()) updated.title = tmp;
            cout << "Tac gia moi (Enter de giu nguyen): "; getline(cin, tmp);
            if (!tmp.empty()) updated.author = tmp;
            cout << "NXB moi (Enter de giu nguyen): "; getline(cin, tmp);
            if (!tmp.empty()) updated.publisher = tmp;

int newYear = oldBook.year;
            if (readInt("Nam xuat ban moi: ", newYear)) updated.year = newYear;
            float newRating = oldBook.rating;
            if (readFloat("Rating moi (0.0 - 5.0): ", newRating)) {
                if (newRating >= 0.0f && newRating <= 5.0f) updated.rating = newRating;
                else cout << "[Canh bao] Rating ngoai [0.0, 5.0], giu rating cu.\n";
            }
            int newTotal = oldBook.totalCopies;
            if (readInt("Tong so ban moi: ", newTotal) && newTotal >= 0) {
                updated.totalCopies = newTotal;
            }
            int newAvail = oldBook.availCopies;
            if (readInt("So ban con lai moi: ", newAvail)) {
                if (newAvail >= 0 && newAvail <= updated.totalCopies) updated.availCopies = newAvail;
                else cout << "[Canh bao] So ban con lai khong hop le, giu gia tri cu.\n";
            }

            removeFromIndex(yearIndex, ratingIndex, oldBook);
            if (updateBook(catalog, updated)) {
                addToIndex(yearIndex, ratingIndex, updated);
                updateBookInIndex(searchIndex, oldBook, updated);
                cout << "[OK] Da cap nhat sach va dong bo toan bo chi muc!\n";
            } else {
                addToIndex(yearIndex, ratingIndex, oldBook);
                cout << "[Loi] Cap nhat kho sach MC1 that bai, da khoi phuc chi muc!\n";
            }
        }
        else if (choice == 7) {
            string bookId;
            cout << "Nhap ma sach can xoa: ";
            getline(cin, bookId);
            BookRecord* existing = getBook(catalog, bookId);
            if (!existing) {
                cout << "Khong tim thay sach co ma: " << bookId << "\n";
                continue;
            }

            bool hasActiveLoan = false;
            for (const auto& kv : loanManager.loansById) {
                if (kv.second.bookId == bookId && !kv.second.isReturned) {
                    hasActiveLoan = true;
                    break;
                }
            }
            if (hasActiveLoan) {
                cout << "[Loi] Sach " << bookId << " dang co phieu muon chua tra, khong the xoa!\n";
                continue;
            }

            BookRecord oldBook = *existing;
            removeBook(catalog, bookId);
            removeFromIndex(yearIndex, ratingIndex, oldBook);
            removeFromCache(recentBooks, bookId);
            removeBookFromIndex(searchIndex, oldBook);
            cout << "[OK] Da xoa sach " << bookId << " khoi MC1, MC2, MC4 va MC5!\n";
        }
        else if (choice == 8) {
            LoanRecord r;
            cout << "Nhap ma phieu muon (VD: LN9001): "; getline(cin, r.loanId);
            cout << "Nhap MSSV: "; getline(cin, r.studentId);
            cout << "Nhap ma sach: "; getline(cin, r.bookId);
            if (!readInt("Nhap so luong muon: ", r.quantity)) continue;
            if (!readInt("Nhap ngay muon (YYYYMMDD, VD 20261201): ", r.borrowDate)) continue;
            if (!readInt("Nhap ngay han tra (YYYYMMDD, VD 20261210): ", r.dueDate)) continue;

            if (borrowBook(loanManager, catalog, r)) {
                touchBook(recentBooks, r.bookId);
                cout << "[OK] Muon sach thanh cong! Da tru kho MC1 va ghi nhan LRU.\n";
            } else {
                cout << "[Loi] Muon sach that bai (trung ma phieu, sai ma sach, hoac het sach trong kho).\n";
            }
        }
        else if (choice == 9) {
            string loanId;
            cout << "Nhap ma phieu can tra: ";
            getline(cin, loanId);
            if (returnBook(loanManager, catalog, loanId)) {
                cout << "[OK] Da tra sach thanh cong (Lazy Deletion + cong lai kho MC1)!\n";
            } else {
                cout << "[Loi] Khong tim thay phieu hoac phieu da duoc tra truoc do.\n";
            }
        }
        else if (choice == 10) {
            int currentDate, k, finePerDay;
            if (!readInt("Nhap ngay kiem tra (YYYYMMDD, VD 20261217): ", currentDate)) continue;
            if (!readInt("Nhap so luong Top K phieu qua han: ", k)) continue;
            if (!readInt("Nhap muc phat/ngay (VND, VD 5000): ", finePerDay)) continue;

            vector<LoanRecord> overdue = getMostOverdueLoans(loanManager, currentDate, k);
            if (overdue.empty()) {
                cout << "Khong co phieu nao qua han tinh den ngay " << currentDate << ".\n";
            } else {
                cout << "Top " << overdue.size() << " phieu qua han lau nhat:\n";
                for (size_t i = 0; i < overdue.size(); ++i) {
                    int fine = calculateFine(overdue[i].dueDate, currentDate, finePerDay);
                    cout << "  #" << (i + 1) << " ";
                    printLoan(overdue[i]);
                    cout << "      -> Tien phat: " << fine << " VND\n";
                }
            }
        }
        else if (choice == 11) {
            vector<string> recentIds = getRecentBooks(recentBooks);
            if (recentIds.empty()) {
                cout << "Chua co sach nao trong LRU Cache.\n";
            } else {
                cout << "Danh sach " << recentIds.size() << " sach vua xem (Moi nhat -> Cu nhat):\n";
                for (size_t i = 0; i < recentIds.size(); ++i) {
                    cout << "  [" << (i + 1) << "] ";
                    printBook(getBook(catalog, recentIds[i]));
                }
            }
        }
        else if (choice == 12) {
            int qCount = 300;
            if (!readInt("Nhap so luong truy van benchmark (VD 300): ", qCount)) continue;
            if (qCount <= 0) qCount = 300;
            runBenchmarkForFile("books_10k.csv", static_cast<size_t>(qCount));
            runBenchmarkForFile("books_100k.csv", static_cast<size_t>(qCount));
        }
        else if (choice == 13) {
            int sub = 0;
            cout << "  1. Nap lai books_10k.csv\n";
            cout << "  2. Nap books_100k.csv\n";
            cout << "  3. Luu toan bo kho sach & phieu muon ra CSV\n";
            if (!readInt("Chon: ", sub)) continue;

            if (sub == 1) {
                booksFile = "books_10k.csv";
                loadSystemBooks(booksFile, catalog, yearIndex, ratingIndex, recentBooks, searchIndex);
            } else if (sub == 2) {
                booksFile = "books_100k.csv";
                loadSystemBooks(booksFile, catalog, yearIndex, ratingIndex, recentBooks, searchIndex);
            } else if (sub == 3) {
                string err;
                bool okB = saveBooksCSV(booksFile, catalog, &err);
                bool okL = saveLoansCSV(loanManager, loansFile);
                if (okB) cout << "[OK] Da luu kho sach vao " << booksFile << "\n";
                else cout << "[Loi] Luu kho sach that bai: " << err << "\n";
                if (okL) cout << "[OK] Da luu phieu muon vao " << loansFile << "\n";
                else cout << "[Loi] Luu phieu muon that bai!\n";
            }
        }
        else {
            cout << "Lua chon khong hop le!\n";
        }
    }

    return 0;
}
