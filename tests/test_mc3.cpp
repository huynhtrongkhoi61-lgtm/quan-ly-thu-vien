#include <iostream>
#include "LoanManager.h"
#include "BookHashTable.h"

using namespace std;

int main() {
    BookHashTable kho;
    initTable(kho, 11);

    BookRecord b1 = {"BK001", "Clean Code", "Robert C. Martin", "Prentice Hall", 2008, 4.8f, 3, 3};
    BookRecord b2 = {"BK002", "Giai Thuat Va Lap Trinh", "Le Minh Hoang", "NXB Dai Hoc Quoc Gia", 2002, 4.9f, 5, 5};
    BookRecord b3 = {"BK003", "Cau Truc Du Lieu", "Nguyen Van A", "NXB Giao Duc", 2020, 4.5f, 2, 2};

    putBook(kho, b1);
    putBook(kho, b2);
    putBook(kho, b3);

    LoanManager lm;
    cout << "Khoi tao kho 3 sach va LoanManager xong.\n\n";

    // 1. Test muon sach hop le
    LoanRecord p1 = {"LN001", "SV001", "BK001", 2, 20261120, 20261128, false};
    if (borrowBook(lm, kho, p1)) {
        cout << "Muon LN001 thanh cong -> BK001 con lai: " << getBook(kho, "BK001")->availCopies << " cuon\n";
    }

    // 2. Test muon vuot kho va trung ma phieu
    LoanRecord pVuot = {"LN002", "SV002", "BK001", 2, 20261121, 20261129, false};
    if (!borrowBook(lm, kho, pVuot)) {
        cout << "Muon 2 cuon BK001 khi chi con 1: Khong cho muon (dung)\n";
    }

    LoanRecord pTrung = {"LN001", "SV002", "BK002", 1, 20261121, 20261129, false};
    if (!borrowBook(lm, kho, pTrung)) {
        cout << "Muon trung ma LN001: Khong cho muon (dung)\n";
    }

    // Muon them 3 phieu de test Min-Heap
    LoanRecord p2 = {"LN002", "SV002", "BK001", 1, 20261122, 20261202, false};
    LoanRecord p3 = {"LN003", "SV003", "BK002", 2, 20261123, 20261205, false};
    LoanRecord p4 = {"LN004", "SV004", "BK003", 1, 20261201, 20261220, false};
    borrowBook(lm, kho, p2);
    borrowBook(lm, kho, p3);
    borrowBook(lm, kho, p4);
    cout << "Tong so phieu hien co: " << lm.loansById.size() << "\n\n";

    // 3. Test tra sach som (LN001 co han tra som nhat -> kiem tra Lazy Deletion)
    if (returnBook(lm, kho, "LN001")) {
        cout << "Da tra LN001 -> BK001 con lai: " << getBook(kho, "BK001")->availCopies << " cuon\n";
    }
    if (!returnBook(lm, kho, "LN001")) {
        cout << "Tra LN001 them lan nua: Khong cho tra (dung)\n";
    }

    // 4. Test Min-Heap lay top phieu qua han
    int homNay = 20261210;
    vector<LoanRecord> dsQuaHan = getMostOverdueLoans(lm, homNay, 5);
    cout << "\nDanh sach qua han tinh den " << homNay << " (tim thay " << dsQuaHan.size() << " phieu):\n";

    int n = dsQuaHan.size();
    for (int i = 0; i < n; i++) {
        int phat = calculateFine(dsQuaHan[i].dueDate, homNay, 5000);
        cout << "- " << dsQuaHan[i].loanId
             << " (sach " << dsQuaHan[i].bookId << ")"
             << ", han tra: " << dsQuaHan[i].dueDate
             << ", phat: " << phat << " VND\n";
    }

    if (n == 2 && dsQuaHan[0].loanId == "LN002" && dsQuaHan[1].loanId == "LN003") {
        cout << "Kiem tra Min-Heap va Lazy Deletion: Bo qua LN001 va LN004 -> OK!\n";
    } else {
        cout << "Kiem tra Min-Heap bi sai!\n";
    }

    // 5. Test tinh tien phat
    cout << "\nTest tinh tien phat:\n";
    cout << "Tre 7 ngay (20261128 -> 20261205): " << calculateFine(20261128, 20261205, 5000) << " VND\n";
    cout << "Tra som (20261210 -> 20261205): " << calculateFine(20261210, 20261205, 5000) << " VND\n";

    // 6. Test ghi va doc lai file CSV
    cout << "\nTest luu va doc file CSV...\n";
    if (saveLoansCSV(lm, "loans.csv")) {
        LoanManager lmMoi;
        if (loadLoansCSV(lmMoi, "loans.csv")) {
            vector<LoanRecord> kqDoc = getMostOverdueLoans(lmMoi, homNay, 5);
            cout << "Doc file thanh cong -> tong phieu: " << lmMoi.loansById.size()
                 << ", qua han trong Heap: " << kqDoc.size() << "\n";
            if (!kqDoc.empty() && kqDoc[0].loanId == "LN002") {
                cout << "Kiem tra dinh Heap sau khi load CSV (LN002) -> OK!\n";
            }
        }
    } else {
        cout << "Khong mo duoc file loans.csv\n";
    }

    return 0;
} 
