#include "InvertedIndex.h"
#include <cctype>

// Kiểm tra ký tự có phải chữ cái hoặc chữ số không
static bool isWordChar(unsigned char ch) {
    return std::isalnum(ch) != 0 || ch == '+' || ch == '#';
}

// Chuyển 1 ký tự sang chữ thường an toàn với unsigned char
static char toLowerChar(unsigned char ch) {
    return (char)std::tolower(ch);
}

vector<string> tokenize(const string& text) {
    vector<string> tokens;
    string current = "";

    for (int i = 0; i < (int)text.size(); i++) {
        unsigned char ch = (unsigned char)text[i];
        if (isWordChar(ch)) {
            current += toLowerChar(ch);
        } else {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

// Hàm phụ thêm 1 danh sách từ khóa cho cùng 1 bookId
static void addTokensForBook(InvertedIndex& index, const string& bookId, const vector<string>& tokens) {
    for (int i = 0; i < (int)tokens.size(); i++) {
        const string& word = tokens[i];
        index.wordToBooks[word].insert(bookId);
    }
}

// Hàm phụ xóa bookId khỏi 1 danh sách từ khóa
static void removeTokensForBook(InvertedIndex& index, const string& bookId, const vector<string>& tokens) {
    for (int i = 0; i < (int)tokens.size(); i++) {
        const string& word = tokens[i];
        auto it = index.wordToBooks.find(word);
        if (it != index.wordToBooks.end()) {
            it->second.erase(bookId);
            // Nếu từ khóa không còn cuốn sách nào chứa thì xóa luôn key cho gọn
            if (it->second.empty()) {
                index.wordToBooks.erase(it);
            }
        }
    }
}

void indexBook(InvertedIndex& index, const BookRecord& book) {
    if (book.bookId.empty()) {
        return;
    }

    vector<string> idTokens = tokenize(book.bookId);
    vector<string> titleTokens = tokenize(book.title);
    vector<string> authorTokens = tokenize(book.author);
    vector<string> pubTokens = tokenize(book.publisher);

    addTokensForBook(index, book.bookId, idTokens);
    addTokensForBook(index, book.bookId, titleTokens);
    addTokensForBook(index, book.bookId, authorTokens);
    addTokensForBook(index, book.bookId, pubTokens);
}

void removeBookFromIndex(InvertedIndex& index, const BookRecord& book) {
    if (book.bookId.empty()) {
        return;
    }

    vector<string> idTokens = tokenize(book.bookId);
    vector<string> titleTokens = tokenize(book.title);
    vector<string> authorTokens = tokenize(book.author);
    vector<string> pubTokens = tokenize(book.publisher);

    removeTokensForBook(index, book.bookId, idTokens);
    removeTokensForBook(index, book.bookId, titleTokens);
    removeTokensForBook(index, book.bookId, authorTokens);
    removeTokensForBook(index, book.bookId, pubTokens);
}

void updateBookInIndex(InvertedIndex& index, const BookRecord& oldBook, const BookRecord& newBook) {
    removeBookFromIndex(index, oldBook);
    indexBook(index, newBook);
}

void rebuildSearchIndex(InvertedIndex& index, const BookHashTable& catalog) {
    index.wordToBooks.clear();

    for (int i = 0; i < (int)catalog.slots.size(); i++) {
        if (catalog.slots[i].state == SLOT_OCCUPIED) {
            indexBook(index, catalog.slots[i].data);
        }
    }
}

vector<string> searchBookIdsByKeywords(const InvertedIndex& index, const string& query) {
    vector<string> result;
    vector<string> keywords = tokenize(query);

    if (keywords.empty()) {
        return result;
    }

    // Tìm từ khóa có số lượng sách ít nhất làm tập ứng viên ban đầu
    int smallestIdx = 0;
    size_t smallestSize = 0;
    bool hasSmallest = false;

    for (int i = 0; i < (int)keywords.size(); i++) {
        auto it = index.wordToBooks.find(keywords[i]);
        if (it == index.wordToBooks.end() || it->second.empty()) {
            // Có bất kỳ từ khóa nào không xuất hiện ở cuốn sách nào thì giao sẽ rỗng
            return result;
        }

        size_t currentSize = it->second.size();
        if (!hasSmallest || currentSize < smallestSize) {
            smallestSize = currentSize;
            smallestIdx = i;
            hasSmallest = true;
        }
    }

    const unordered_set<string>& baseSet = index.wordToBooks.at(keywords[smallestIdx]);
    vector<string> candidateIds;
    for (const string& id : baseSet) {
        candidateIds.push_back(id);
    }

    // Kiểm tra từng ứng viên xem có có mặt ở tất cả các từ khóa còn lại không
    for (int i = 0; i < (int)candidateIds.size(); i++) {
        const string& id = candidateIds[i];
        bool matchedAll = true;

        for (int k = 0; k < (int)keywords.size(); k++) {
            if (k == smallestIdx) {
                continue;
            }

            auto wordIt = index.wordToBooks.find(keywords[k]);
            if (wordIt == index.wordToBooks.end() || wordIt->second.find(id) == wordIt->second.end()) {
                matchedAll = false;
                break;
            }
        }

        if (matchedAll) {
            result.push_back(id);
        }
    }

    return result;
}

vector<BookRecord*> searchBooksByKeywords(InvertedIndex& index, BookHashTable& catalog, const string& query) {
    vector<BookRecord*> foundBooks;
    vector<string> ids = searchBookIdsByKeywords(index, query);

    for (int i = 0; i < (int)ids.size(); i++) {
        BookRecord* bookPtr = getBook(catalog, ids[i]);
        if (bookPtr != nullptr) {
            foundBooks.push_back(bookPtr);
        }
    }

    return foundBooks;
}