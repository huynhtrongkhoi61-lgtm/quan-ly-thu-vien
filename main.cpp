#include <iostream>
#include <string>
#include <vector>
#include "DataStructures.h"
#include "BookHashTable.h"
#include "InvertedIndex.h"

// YearIndex yearIndex;
// RatingIndex ratingIndex;
// LoanManager loanManager;
// LRUCache recentBooks;

using namespace std;

static void printBook(const BookRecord* b) {
    if (b == nullptr) {
        return;
    }
    cout << "Ma: " << b->bookId
         << " | Ten: " << b->title
         << " | Tac gia: " << b->author
         << " | NXB: " << b->publisher
         << " | Nam: " << b->year
         << " | Rating: " << b->rating
         << " | Con lai: " << b->availCopies << "/" << b->totalCopies << "\n";
}

static void seedSampleData(BookHashTable& catalog, InvertedIndex& searchIndex) {
    vector<BookRecord> samples = {
        {"BK001", "Clean Code", "Robert C. Martin", "Prentice Hall", 2008, 4.8f, 5, 5},
        {"BK002", "Giai Thuat Va Lap Trinh", "Le Minh Hoang", "NXB Dai Hoc Quoc Gia", 2002, 4.9f, 10, 8},
        {"BK003", "Cau Truc Du Lieu", "Nguyen Van A", "NXB Giao Duc", 2020, 4.5f, 4, 4}
    };

    for (int i = 0; i < (int)samples.size(); i++) {
        putBook(catalog, samples[i]);
    }

    rebuildSearchIndex(searchIndex, catalog);
}

int main() {
    BookHashTable catalog;
    InvertedIndex searchIndex;

    initTable(catalog, 17);
    seedSampleData(catalog, searchIndex);

    int choice = -1;
    while (true) {
        cout << "\n================ HE THONG QUAN LY THU VIEN ================\n";
        cout << "1. Tim kiem sach theo tu khoa (MC5 - Inverted Index)\n";
        cout << "2. Tra cuu chinh xac sach theo ma (MC1 - Hash Table)\n";
        cout << "3. Them sach moi va cap nhat chi muc\n";
        cout << "4. Liet ke tat ca sach dang co\n";
        cout << "0. Thoat\n";
        cout << "Chon chuc nang: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Nhap lua chon khong hop le!\n";
            continue;
        }
        cin.ignore(10000, '\n');

        if (choice == 0) {
            cout << "Tam biet!\n";
            break;
        }
        else if (choice == 1) {
            string keyword;
            cout << "Nhap tu khoa tim kiem: ";
            getline(cin, keyword);

            vector<BookRecord*> matches = searchBooksByKeywords(searchIndex, catalog, keyword);
            cout << "Tim thay " << matches.size() << " sach:\n";
            for (int i = 0; i < (int)matches.size(); i++) {
                printBook(matches[i]);
            }
        }
        else if (choice == 2) {
            string bookId;
            cout << "Nhap ma sach (VD: BK001): ";
            getline(cin, bookId);

            BookRecord* found = getBook(catalog, bookId);
            if (found != nullptr) {
                printBook(found);
            } else {
                cout << "Khong tim thay sach co ma: " << bookId << "\n";
            }
        }
        else if (choice == 3) {
            BookRecord b;
            cout << "Nhap ma sach: ";
            getline(cin, b.bookId);
            cout << "Nhap ten sach: ";
            getline(cin, b.title);
            cout << "Nhap tac gia: ";
            getline(cin, b.author);
            cout << "Nhap NXB: ";
            getline(cin, b.publisher);

            cout << "Nhap nam xuat ban: ";
            if (!(cin >> b.year)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Nam xuat ban khong hop le!\n";
                continue;
            }

            cout << "Nhap rating (0.0 - 5.0): ";
            if (!(cin >> b.rating)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Rating khong hop le!\n";
                continue;
            }

            cout << "Nhap tong so ban: ";
            if (!(cin >> b.totalCopies)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Tong so ban khong hop le!\n";
                continue;
            }
            b.availCopies = b.totalCopies;
            cin.ignore(10000, '\n');

            BookRecord* oldBook = getBook(catalog, b.bookId);
            if (oldBook != nullptr) {
                removeBookFromIndex(searchIndex, *oldBook);
            }

            if (putBook(catalog, b)) {
                indexBook(searchIndex, b);
                cout << "Da them/cap nhat sach va chi muc thanh cong!\n";
            } else {
                cout << "Them sach that bai!\n";
            }
        }
        else if (choice == 4) {
            cout << "Tong so dau sach hien tai: " << catalog.count << "\n";
            for (int i = 0; i < (int)catalog.slots.size(); i++) {
                if (catalog.slots[i].state == SLOT_OCCUPIED) {
                    printBook(&catalog.slots[i].data);
                }
            }
        }
        else {
            cout << "Chuc nang chua ho tro hoac khong hop le!\n";
        }
    }

    return 0;
}