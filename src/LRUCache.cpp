#include "LRUCache.h"

namespace {

// Kiem tra nhanh O(1) trung binh xem node co dang thuc su gan trong DLL hay khong.
// Ngan chan loi ghi de head/tail neu ben ngoai vo tinh truyen vao node roi rac.
bool isLinkedNode(const LRUCache& cache, const LRUNode* node) {
    if (node == nullptr) {
        return false;
    }
    if (node->prev == nullptr && node != cache.head) {
        return false;
    }
    if (node->next == nullptr && node != cache.tail) {
        return false;
    }
    // Doi chieu dia chi con tro trong mapNode cua chinh cache nay
    auto it = cache.mapNode.find(node->bookId);
    if (it == cache.mapNode.end() || it->second != node) {
        return false;
    }
    return true;

}

// Gan mot node da tach roi (hoac moi tao) vao ngay vi tri head (MRU) - O(1).
void attachToHead(LRUCache& cache, LRUNode* node) {
    if (node == nullptr) {
        return;
    }

    node->prev = nullptr;
    node->next = cache.head;

    if (cache.head != nullptr) {
        cache.head->prev = node;
    } else {
        // Danh sach dang rong -> node dau tien vua la head vua la tail.
        cache.tail = node;
    }
    cache.head = node;
}

// Cap phat va khoi tao mot LRUNode moi sach se - O(1).
LRUNode* createNode(const std::string& bookId) {
    LRUNode* node = new LRUNode();
    node->bookId = bookId;
    node->prev = nullptr;
    node->next = nullptr;
    return node;
}

} // namespace

// =========================================================================
// 1. KHOI TAO CACHE
// =========================================================================

void initCache(LRUCache& cache, int capacity) {
    destroyCache(cache);
    cache.capacity = (capacity > 0) ? capacity : DEFAULT_LRU_CAPACITY;
}

// =========================================================================
// 2. CAC HAM NOI BO DOUBLY LINKED LIST (TU CAI DAT CON TRO)
// =========================================================================

void removeNode(LRUCache& cache, LRUNode* node) {
    if (!isLinkedNode(cache, node)) {
        return;
    }

    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        cache.head = node->next;
    }

    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        cache.tail = node->prev;
    }

    node->prev = nullptr;
    node->next = nullptr;
}

void moveToHead(LRUCache& cache, LRUNode* node) {
    if (!isLinkedNode(cache, node) || node == cache.head) {
        return;
    }

    removeNode(cache, node);
    attachToHead(cache, node);
}

void popTail(LRUCache& cache) {
    if (cache.tail == nullptr) {
        return;
    }

    LRUNode* oldTail = cache.tail;
    removeNode(cache, oldTail);
    cache.mapNode.erase(oldTail->bookId);
    delete oldTail;
}

// =========================================================================
// 3. CAC HAM NGHIEP VU CHINH
// =========================================================================

void touchBook(LRUCache& cache, const std::string& bookId) {
    if (cache.capacity <= 0 || bookId.empty()) {
        return;
    }

    auto it = cache.mapNode.find(bookId);
    if (it != cache.mapNode.end()) {
        moveToHead(cache, it->second);
        return;
    }

    // Dung vong while thay vi if de an toan ngay ca khi capacity tung bi giam.
    while (static_cast<int>(cache.mapNode.size()) >= cache.capacity) {
        popTail(cache);
    }

    LRUNode* newNode = createNode(bookId);
    attachToHead(cache, newNode);
    cache.mapNode[bookId] = newNode;
}

bool removeFromCache(LRUCache& cache, const std::string& bookId) {
    auto it = cache.mapNode.find(bookId);
    if (it == cache.mapNode.end()) {
        return false;
    }

    LRUNode* target = it->second;
    removeNode(cache, target);
    cache.mapNode.erase(it);
    delete target;
    return true;
}

std::vector<std::string> getRecentBooks(const LRUCache& cache) {
    std::vector<std::string> recentList;
    recentList.reserve(cache.mapNode.size());

    for (const LRUNode* curr = cache.head; curr != nullptr; curr = curr->next) {
        recentList.push_back(curr->bookId);
    }
    return recentList;
}

void destroyCache(LRUCache& cache) {
    LRUNode* curr = cache.head;
    while (curr != nullptr) {
        LRUNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }

    cache.head = nullptr;
    cache.tail = nullptr;
    cache.mapNode.clear();
}
