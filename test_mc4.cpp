#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include "LRUCache.h"

namespace {

// Kiem tra toan ven 2 chieu cua Doubly Linked List va tinh dong bo voi mapNode.
// Neu co bat ky loi lech con tro prev/next, chu trinh, hay lech size nao -> assert fail ngay.
void verifyDLLIntegrity(const LRUCache& cache) {
    const std::size_t expectedSize = cache.mapNode.size();
    assert(static_cast<int>(expectedSize) <= cache.capacity);

    if (expectedSize == 0) {
        assert(cache.head == nullptr);
        assert(cache.tail == nullptr);
        return;
    }

    assert(cache.head != nullptr);
    assert(cache.tail != nullptr);
    assert(cache.head->prev == nullptr);
    assert(cache.tail->next == nullptr);

    // 1. Duyet xuoi: head -> tail
    std::size_t forwardCount = 0;
    const LRUNode* curr = cache.head;
    const LRUNode* lastVisited = nullptr;
    while (curr != nullptr) {
        ++forwardCount;
        assert(forwardCount <= expectedSize); // Chan vong lap vo han (cycle)

        auto it = cache.mapNode.find(curr->bookId);
        assert(it != cache.mapNode.end());
        assert(it->second == curr);

        if (curr->next != nullptr) {
            assert(curr->next->prev == curr);
        }
        lastVisited = curr;
        curr = curr->next;
    }
    assert(forwardCount == expectedSize);
    assert(lastVisited == cache.tail);

    // 2. Duyet nguoc: tail -> head
    std::size_t backwardCount = 0;
    curr = cache.tail;
    const LRUNode* firstVisited = nullptr;
    while (curr != nullptr) {
        ++backwardCount;
        assert(backwardCount <= expectedSize);

        if (curr->prev != nullptr) {
            assert(curr->prev->next == curr);
        }
        firstVisited = curr;
        curr = curr->prev;
    }
    assert(backwardCount == expectedSize);
    assert(firstVisited == cache.head);
}

std::string makeBookId(int index) {
    return (index < 10 ? "BK00" : "BK0") + std::to_string(index);
}

void testBasicAndDuplicateAccess() {
    LRUCache cache;
    initCache(cache, 3);
    verifyDLLIntegrity(cache);

    touchBook(cache, "BK001");
    touchBook(cache, "BK002");
    touchBook(cache, "BK003");
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK003", "BK002", "BK001"}));
    verifyDLLIntegrity(cache);

    // Truy cap trung node DANG LA HEAD (edge case de tu noi vao chinh minh)
    touchBook(cache, "BK003");
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK003", "BK002", "BK001"}));
    verifyDLLIntegrity(cache);

    // Truy cap trung node O CUOI (tail -> head)
    touchBook(cache, "BK001");
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK001", "BK003", "BK002"}));
    verifyDLLIntegrity(cache);

    // Truy cap trung node O GIUA (middle -> head)
    touchBook(cache, "BK003");
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK003", "BK001", "BK002"}));
    verifyDLLIntegrity(cache);

    destroyCache(cache);
    std::cout << "[PASS] Test 1: Truy cap moi & truy cap trung (head / middle / tail)\n";
}

void testCapacity20Eviction() {
    LRUCache cache;
    initCache(cache, 20);

    for (int i = 1; i <= 25; ++i) {
        touchBook(cache, makeBookId(i));
        verifyDLLIntegrity(cache);
    }

    std::vector<std::string> recent = getRecentBooks(cache);
    assert(recent.size() == 20);
    assert(recent.front() == "BK025");
    assert(recent.back() == "BK006");

    // 5 cuon cu nhat (BK001..BK005) bat buoc phai bi day ra
    for (int i = 1; i <= 5; ++i) {
        assert(cache.mapNode.find(makeBookId(i)) == cache.mapNode.end());
    }

    // Xem lai cuon cu nhat BK006 -> nhay len head, cuon tiep theo bi day la BK007
    touchBook(cache, "BK006");
    touchBook(cache, "BK026");
    verifyDLLIntegrity(cache);
    assert(cache.mapNode.find("BK006") != cache.mapNode.end());
    assert(cache.mapNode.find("BK007") == cache.mapNode.end());
    assert(cache.head->bookId == "BK026");
    assert(cache.tail->bookId == "BK008");

    destroyCache(cache);
    std::cout << "[PASS] Test 2: Vuot capacity chuan = 20 & co che day LRU\n";
}

void testRemoveHeadMiddleTailAndSingle() {
    LRUCache cache;
    initCache(cache, 4);
    touchBook(cache, "BK001");
    touchBook(cache, "BK002");
    touchBook(cache, "BK003");
    touchBook(cache, "BK004"); // [BK004, BK003, BK002, BK001]

    // Xoa node giua
    assert(removeFromCache(cache, "BK003") == true);
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK004", "BK002", "BK001"}));
    verifyDLLIntegrity(cache);

    // Xoa node dau (head)
    assert(removeFromCache(cache, "BK004") == true);
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK002", "BK001"}));
    verifyDLLIntegrity(cache);

    // Xoa node cuoi (tail)
    assert(removeFromCache(cache, "BK001") == true);
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK002"}));
    assert(cache.head == cache.tail);
    verifyDLLIntegrity(cache);

    // Xoa node duy nhat -> head va tail deu phai ve nullptr
    assert(removeFromCache(cache, "BK002") == true);
    assert(cache.head == nullptr && cache.tail == nullptr);
    verifyDLLIntegrity(cache);

    // Xoa ma sach khong ton tai -> false
    assert(removeFromCache(cache, "BK999") == false);

    // Kiem tra guard: truyen node ngoai lai vao removeNode khong duoc pha hong cache
    touchBook(cache, "BK010");
    LRUNode detachedNode{"BK_FAKE", nullptr, nullptr};
    removeNode(cache, &detachedNode);
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK010"}));
    verifyDLLIntegrity(cache);

    // Kiem tra guard nang cao: truyen node dang nam giua mot cache KHAC
    LRUCache otherCache;
    initCache(otherCache, 3);
    touchBook(otherCache, "BK_A");
    touchBook(otherCache, "BK_B"); // BK_B nam o head, thu them BK_C de BK_B ra giua
    touchBook(otherCache, "BK_C"); 
    
    LRUNode* foreignMiddleNode = otherCache.head->next; // Con tro cua BK_B trong otherCache
    removeNode(cache, foreignMiddleNode);              // Truyen nham vao cache hien tai
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK010"})); // Cache hien tai van an toan
    verifyDLLIntegrity(cache);
    
    destroyCache(otherCache);
    destroyCache(cache);
    std::cout << "[PASS] Test 3: Xoa node giua, dau, cuoi, duy nhat & guard node ngoai lai\n";
}

void testEdgeCasesCapacityOneAndInvalidInputs() {
    LRUCache cache;

    // Capacity <= 0 tu dong fallback ve mac dinh 20
    initCache(cache, 0);
    assert(cache.capacity == DEFAULT_LRU_CAPACITY);

    // Edge case: capacity = 1 (head luon trung tail)
    initCache(cache, 1);
    touchBook(cache, ""); // bookId rong phai bi bo qua
    assert(getRecentBooks(cache).empty());
    verifyDLLIntegrity(cache);

    touchBook(cache, "BK001");
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK001"}));
    verifyDLLIntegrity(cache);

    touchBook(cache, "BK001"); // Xem lai chinh no khi capacity = 1
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK001"}));
    verifyDLLIntegrity(cache);

    touchBook(cache, "BK002"); // Day BK001, thay bang BK002
    assert((getRecentBooks(cache) == std::vector<std::string>{"BK002"}));
    assert(cache.mapNode.find("BK001") == cache.mapNode.end());
    verifyDLLIntegrity(cache);

    destroyCache(cache);
    std::cout << "[PASS] Test 4: Edge cases (capacity = 1, capacity <= 0, bookId rong)\n";
}

void testDestroyAndReinitMemorySafety() {
    LRUCache cache;
    initCache(cache, 3);
    touchBook(cache, "BK001");
    touchBook(cache, "BK002");

    // Goi destroyCache 2 lan lien tiep (lan 2 tren cache rong khong duoc crash)
    destroyCache(cache);
    verifyDLLIntegrity(cache);
    destroyCache(cache);
    verifyDLLIntegrity(cache);

    // Tai khoi tao khi cache dang chua du lieu cu (initCache tu don RAM cu)
    initCache(cache, 2);
    touchBook(cache, "A");
    touchBook(cache, "B");
    touchBook(cache, "C");
    assert((getRecentBooks(cache) == std::vector<std::string>{"C", "B"}));
    verifyDLLIntegrity(cache);

    initCache(cache, 2);
    assert(getRecentBooks(cache).empty());
    verifyDLLIntegrity(cache);

    destroyCache(cache);
    std::cout << "[PASS] Test 5: Giai phong bo nho (destroyCache) & Re-init an toan\n";
}

} // namespace

int main() {
    testBasicAndDuplicateAccess();
    testCapacity20Eviction();
    testRemoveHeadMiddleTailAndSingle();
    testEdgeCasesCapacityOneAndInvalidInputs();
    testDestroyAndReinitMemorySafety();

    std::cout << "=======================================================\n";
    std::cout << "ALL MC4 UNIT TESTS PASSED SUCCESSFULLY (0 WARNINGS)!\n";
    std::cout << "=======================================================\n";
    return 0;
}