#include <iostream>
#include "BookHashTable.h"

using namespace std;

int main() {
    BookHashTable table;
    initTable(table, 11);
    cout << "Khoi tao bang bam - capacity: " << table.capacity << "\n\n";

    // 1. Test them sach
    BookRecord b1 = {"BK001", "Clean Code", "Robert C. Martin", "Prentice Hall", 2008, 4.8f, 5, 5};
    BookRecord b2 = {"BK002", "Giai Thuat Va Lap Trinh", "Le Minh Hoang", "NXB Dai Hoc Quoc Gia", 2002, 4.9f, 10, 8};
    BookRecord b3 = {"BK003", "Cau Truc Du Lieu", "Nguyen Van A", "NXB Giao Duc", 2020, 4.5f, 4, 4};

    putBook(table, b1);
    putBook(table, b2);
    putBook(table, b3);
    cout << "Da them 3 sach. Tong so sach hien tai: " << table.count << "\n";

    // 2. Test tim kiem
    BookRecord* kq = getBook(table, "BK002");
    if (kq != nullptr) {
        cout << "Tim thay BK002: " << kq->title << " (con " << kq->availCopies << " cuon)\n";
    } else {
        cout << "Khong tim thay BK002\n";
    }

    if (getBook(table, "BK999") == nullptr) {
        cout << "Tim BK999: Khong co trong thu vien (dung)\n";
    }

    // 3. Test cap nhat
    BookRecord b2Moi = b2;
    b2Moi.availCopies = 7;
    if (updateBook(table, b2Moi)) {
        cout << "Cap nhat BK002 thanh cong -> so cuon con lai: " << getBook(table, "BK002")->availCopies << "\n";
    }

    // 4. Test xoa Tombstone
    if (removeBook(table, "BK001")) {
        cout << "Da xoa BK001. Count = " << table.count << ", Tombstones = " << table.tombstones << "\n";
    }
    if (getBook(table, "BK001") == nullptr && getBook(table, "BK003") != nullptr) {
        cout << "Kiem tra sau khi xoa: BK001 da mat, BK003 van tim duoc binh thuong\n";
    }

    // 5. Test rehash tu dong khi them nhieu sach
    cout << "\nThem them 15 cuon sach de test rehash...\n";
    for (int i = 4; i <= 18; i++) {
        string id = "BK0" + to_string(i);
        BookRecord tmp = {id, "Sach thu " + to_string(i), "Tac gia", "NXB", 2021, 4.0f, 3, 3};
        putBook(table, tmp);
    }

    cout << "Sau khi rehash -> capacity: " << table.capacity
         << ", count: " << table.count
         << ", tombstones: " << table.tombstones << "\n";

    BookRecord* checkLast = getBook(table, "BK018");
    if (checkLast != nullptr) {
        cout << "Tim thu sach cuoi BK018: " << checkLast->title << " -> OK!\n";
    }

    return 0;
}