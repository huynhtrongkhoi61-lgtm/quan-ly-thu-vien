#include "LoanManager.h"
#include "BookHashTable.h"
#include <fstream>
#include <sstream>

bool isLeapYear(int year) {
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

int daysInMonth(int month, int year) {
    int days[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    return days[month];
}

int dateToDays(int yyyymmdd) {
    int year = yyyymmdd / 10000;
    int month = (yyyymmdd / 100) % 100;
    int day = yyyymmdd % 100;

    int total = 0;
    for (int y = 1; y < year; y++) {
        if (isLeapYear(y)) {
            total += 366;
        } else {
            total += 365;
        }
    }
    for (int m = 1; m < month; m++) {
        total += daysInMonth(m, year);
    }
    total += day;
    return total;
}

bool borrowBook(LoanManager& lm, BookHashTable& catalog, const LoanRecord& newLoan) {
    if (newLoan.quantity <= 0) {
        return false;
    }

    // Kiem tra kho MC1 truoc de tranh thao tac thua neu het sach - O(1)
    BookRecord* sach = getBook(catalog, newLoan.bookId);
    if (sach == nullptr || sach->availCopies < newLoan.quantity) {
        return false;
    }

    // Vua kiem tra trung ma vua chen vao unordered_map trong 1 lan bam duy nhat - O(1)
    auto res = lm.loansById.emplace(newLoan.loanId, newLoan);
    if (!res.second) {
        return false;
    }
    res.first->second.isReturned = false;

    // Tru so luong sach con trong kho
    sach->availCopies -= newLoan.quantity;

    // Day vao Min-Heap theo ngay han tra - O(log N)
    HeapItem item;
    item.dueDate = newLoan.dueDate;
    item.loanId = newLoan.loanId;
    lm.dueMinHeap.push(move(item));

    return true;
}

bool returnBook(LoanManager& lm, BookHashTable& catalog, const string& loanId) {
    // Dung find() de chi bam key 1 lan duy nhat - O(1)
    auto it = lm.loansById.find(loanId);
    if (it == lm.loansById.end() || it->second.isReturned) {
        return false;
    }

    // Lazy Deletion: bat co da tra trong map O(1), khong xoa giua Min-Heap
    it->second.isReturned = true;

    // Cong tra lai so luong sach vao kho MC1
    BookRecord* sach = getBook(catalog, it->second.bookId);
    if (sach != nullptr) {
        sach->availCopies += it->second.quantity;
    }

    // Neu phan tu rac trong Heap qua nhieu (gap doi so phieu thuc te), don dep de tiet kiem RAM
    if ((int)lm.dueMinHeap.size() > (int)lm.loansById.size() * 2 + 50) {
        priority_queue<HeapItem, vector<HeapItem>, greater<HeapItem>> cleanHeap;
        for (const auto& p : lm.loansById) {
            if (!p.second.isReturned) {
                HeapItem item;
                item.dueDate = p.second.dueDate;
                item.loanId = p.second.loanId;
                cleanHeap.push(move(item));
            }
        }
        lm.dueMinHeap.swap(cleanHeap);
    }

    return true;
}

vector<LoanRecord> getMostOverdueLoans(LoanManager& lm, int currentDate, int k) {
    vector<LoanRecord> kq;
    if (k <= 0) {
        return kq;
    }

    // Cap phat truoc dung k phan tu de tranh cap phat lai bo nho dong nhieu lan
    kq.reserve(k);
    vector<HeapItem> tam;
    tam.reserve(k);

    while (!lm.dueMinHeap.empty() && (int)kq.size() < k) {
        HeapItem topItem = lm.dueMinHeap.top();

        // Dinh Min-Heap chua qua han thi cac phieu phia duoi cung chua qua han -> dung som
        if (topItem.dueDate >= currentDate) {
            break;
        }

        lm.dueMinHeap.pop();

        // Tim 1 lan bang find(), bo qua phieu da tra (Lazy Deletion)
        auto it = lm.loansById.find(topItem.loanId);
        if (it == lm.loansById.end() || it->second.isReturned) {
            continue;
        }

        kq.push_back(it->second);
        tam.push_back(move(topItem));
    }

    // Day lai cac phieu qua han chua tra vao Min-Heap
    int m = tam.size();
    for (int i = 0; i < m; i++) {
        lm.dueMinHeap.push(move(tam[i]));
    }

    return kq;
}

int calculateFine(int dueDate, int checkDate, int finePerDay) {
    if (checkDate <= dueDate) {
        return 0;
    }
    int soNgayTre = dateToDays(checkDate) - dateToDays(dueDate);
    return soNgayTre * finePerDay;
}

bool saveLoansCSV(const LoanManager& lm, const string& filePath) {
    ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << "loanId,studentId,bookId,quantity,borrowDate,dueDate,isReturned\n";

    // Dung tham chieu const LoanRecord& de khong copy chuoi trong RAM
    for (const auto& p : lm.loansById) {
        const LoanRecord& r = p.second;
        file << r.loanId << ","
             << r.studentId << ","
             << r.bookId << ","
             << r.quantity << ","
             << r.borrowDate << ","
             << r.dueDate << ","
             << (r.isReturned ? 1 : 0) << "\n";
    }

    file.close();
    return true;
}

bool loadLoansCSV(LoanManager& lm, const string& filePath) {
    ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    lm.loansById.clear();
    while (!lm.dueMinHeap.empty()) {
        lm.dueMinHeap.pop();
    }

    string line;
    bool dongDau = true;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        if (dongDau) {
            dongDau = false;
            if (line.find("loanId") != string::npos) {
                continue;
            }
        }

        stringstream ss(line);
        string loanId, studentId, bookId, qtyStr, borrowStr, dueStr, retStr;

        if (!getline(ss, loanId, ',')) continue;
        if (!getline(ss, studentId, ',')) continue;
        if (!getline(ss, bookId, ',')) continue;
        if (!getline(ss, qtyStr, ',')) continue;
        if (!getline(ss, borrowStr, ',')) continue;
        if (!getline(ss, dueStr, ',')) continue;
        if (!getline(ss, retStr, ',')) continue;

        LoanRecord r;
        r.loanId = move(loanId);
        r.studentId = move(studentId);
        r.bookId = move(bookId);
        r.quantity = stoi(qtyStr);
        r.borrowDate = stoi(borrowStr);
        r.dueDate = stoi(dueStr);
        r.isReturned = (stoi(retStr) == 1);

        if (!r.isReturned) {
            HeapItem item;
            item.dueDate = r.dueDate;
            item.loanId = r.loanId;
            lm.dueMinHeap.push(move(item));
        }

        // Chuyen quyen so huu du lieu (move) vao map de tiet kiem bo nho
        string key = r.loanId;
        lm.loansById.emplace(move(key), move(r));
    } 

    file.close();
    return true;
} 
