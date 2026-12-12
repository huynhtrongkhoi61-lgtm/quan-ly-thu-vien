#pragma once
#include <string>
#include <vector>
#include <map>
#include <queue>
#include <functional>
#include <unordered_map>
#include <unordered_set>

using namespace std;

// =========================================================
// DỮ LIỆU CỐT LÕI: BẢN GHI SÁCH
// =========================================================
struct BookRecord {
    string bookId;        // Mã sách duy nhất (VD: "BK000001")
    string title;         // Tên sách
    string author;        // Tác giả
    string publisher;     // Nhà xuất bản
    int year = 0;         // Năm xuất bản (Key cho YearIndex)
    float rating = 0.0f;  // Đánh giá 0.0 - 5.0 (Key cho RatingIndex)
    int totalCopies = 0;  // Tổng số bản sách thư viện sở hữu
    int availCopies = 0;  // Số bản hiện còn trong kho
};

// =========================================================
// MC1 (KHÔI) - [TỰ VIẾT #1]: HASH TABLE (QUADRATIC PROBING)
// =========================================================
enum SlotState {
    SLOT_EMPTY,
    SLOT_OCCUPIED,
    SLOT_TOMBSTONE
};

struct HashSlot {
    BookRecord data;
    SlotState state = SLOT_EMPTY;
};

struct BookHashTable {
    vector<HashSlot> slots;
    int count = 0;        // Số ô đang SLOT_OCCUPIED
    int tombstones = 0;   // Số ô đã xóa (để quyết định rehash)
    int capacity = 0;     // Nên chọn lũy thừa của 2 (VD: 16384, 262144)
};

// =========================================================
// MC2 (KỲ) - [DÙNG STL]: CHỈ MỤC PHỤ TRUY VẤN KHOẢNG (MULTIMAP)
// Chỉ lưu mã sách (string), KHÔNG lưu con trỏ BookRecord*
// =========================================================
using YearIndex   = multimap<int, string>;    // year   -> bookId
using RatingIndex = multimap<float, string>;  // rating -> bookId

// =========================================================
// MC3 (TRƯỜNG) - [DÙNG STL]: MƯỢN/TRẢ & QUÁ HẠN (MIN-HEAP + MAP)
// =========================================================
struct LoanRecord {
    string loanId;        // Mã phiếu mượn (VD: "LN0001")
    string studentId;     // MSSV
    string bookId;        // Mã sách
    int quantity = 1;     // Số lượng mượn
    int borrowDate = 0;   // Định dạng YYYYMMDD (VD: 20261201) để so sánh nhanh
    int dueDate = 0;      // Ngày hạn trả YYYYMMDD (Khóa ưu tiên Min-Heap)
    bool isReturned = false; // Cờ Lazy Deletion (true = đã trả sách)
};

struct HeapItem {
    int dueDate;          // Nhỏ nhất nằm trên đỉnh (quá hạn lâu nhất / gấp nhất)
    string loanId;

    // Bắt buộc có toán tử > để priority_queue với greater<HeapItem> thành Min-Heap
    bool operator>(const HeapItem& other) const {
        return dueDate > other.dueDate;
    }
};

struct LoanManager {
    unordered_map<string, LoanRecord> loansById; // Tra cứu phiếu O(1)
    priority_queue<HeapItem, vector<HeapItem>, greater<HeapItem>> dueMinHeap;
};

// =========================================================
// MC4 (PHÚ) - [TỰ VIẾT #2]: DOUBLY LINKED LIST CHO LRU CACHE O(1)
// =========================================================
struct LRUNode {
    string bookId;
    LRUNode* prev = nullptr;
    LRUNode* next = nullptr;
};

struct LRUCache {
    int capacity = 20;    // Lưu tối đa 20 sách tra cứu/mượn gần nhất
    LRUNode* head = nullptr; // Mới nhất (Most Recently Used)
    LRUNode* tail = nullptr; // Cũ nhất (Least Recently Used)
    unordered_map<string, LRUNode*> mapNode; // Ánh xạ bookId -> con trỏ Node O(1)
};

// =========================================================
// MC5 (HUY) - [DÙNG STL]: TÌM KIẾM TỪ KHÓA (INVERTED INDEX)
// =========================================================
struct InvertedIndex {
    // Ánh xạ: từ khóa (đã lowercase) -> tập hợp các bookId chứa từ đó
    unordered_map<string, unordered_set<string>> wordToBooks;
};
