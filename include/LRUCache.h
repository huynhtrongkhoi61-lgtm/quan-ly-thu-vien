#pragma once
#include "DataStructures.h"

// =========================================================================
// MC4 (PHU) - [TU VIET #2]: DOUBLY LINKED LIST CHO LRU CACHE O(1)
// Quy tac nhom:
//   - Chi #include "DataStructures.h", khong include cheo module khac.
//   - Chi luu bookId (std::string), KHONG luu BookRecord* (tranh Dangling Pointer).
//   - Luon truyen LRUCache bang tham chieu (& / const &) va goi destroyCache()
//     truoc khi ket thuc chuong trinh de tranh Memory Leak / Shallow Copy.
// =========================================================================

constexpr int DEFAULT_LRU_CAPACITY = 20;

// 1. Khoi tao (hoac tai khoi tao an toan) bo nho dem voi suc chua toi da.
//    Time: O(K) neu cache dang co du lieu cu (de giai phong), O(1) neu rong.
//    Space: O(1) phu tro.
void initCache(LRUCache& cache, int capacity = DEFAULT_LRU_CAPACITY);

// 2. Cac ham noi bo thao tac truc tiep tren con tro Doubly Linked List.
//    - removeNode : Go node khoi chuoi DLL (CHUA delete, CHUA xoa map). Time: O(1) avg, O(K) worst (do guard check mapNode).
//    - moveToHead : Dua 1 node da thuoc DLL len vi tri head (MRU).     Time: O(1) avg, O(K) worst (do guard check mapNode).
//    - popTail    : Go va giai phong node cu nhat tai tail (LRU).      Time: O(1) avg, O(K) worst (map).
void removeNode(LRUCache& cache, LRUNode* node);
void moveToHead(LRUCache& cache, LRUNode* node);
void popTail(LRUCache& cache);

// 3. Cac ham nghiep vu chinh cho tang dieu phoi (main.cpp) goi.
//    - touchBook       : Ghi nhan sach vua xem/muon -> dua len head.   Time: O(1) avg, Space: O(1).
//    - removeFromCache : Xoa sach khoi cache khi sach bi xoa khoi kho. Time: O(1) avg, Space: O(1).
//    - getRecentBooks  : Tra ve danh sach bookId tu moi -> cu.         Time: O(K), Space: O(K).
//    - destroyCache    : Giai phong toan bo LRUNode tranh leak RAM.    Time: O(K), Space: O(1).
void touchBook(LRUCache& cache, const std::string& bookId);
bool removeFromCache(LRUCache& cache, const std::string& bookId);
std::vector<std::string> getRecentBooks(const LRUCache& cache);
void destroyCache(LRUCache& cache);
