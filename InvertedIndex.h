#ifndef INVERTEDINDEX_H
#define INVERTEDINDEX_H

#include <string>
#include <vector>
#include "DataStructures.h"
#include "BookHashTable.h"

// Tách chuỗi thành các từ khóa chữ thường, bỏ dấu câu/ký tự phân tách
vector<string> tokenize(const string& text);

// Đưa 1 cuốn sách vào chỉ mục từ khóa (dựa trên bookId, title, author, publisher)
void indexBook(InvertedIndex& index, const BookRecord& book);

// Xóa bookId của 1 cuốn sách khỏi toàn bộ các từ khóa trong chỉ mục
void removeBookFromIndex(InvertedIndex& index, const BookRecord& book);

// Cập nhật lại chỉ mục khi thông tin sách thay đổi
void updateBookInIndex(InvertedIndex& index, const BookRecord& oldBook, const BookRecord& newBook);

// Đồng bộ toàn bộ InvertedIndex từ bảng băm sách (dùng sau khi nạp dữ liệu)
void rebuildSearchIndex(InvertedIndex& index, const BookHashTable& catalog);

// Tìm các bookId thỏa mãn TẤT CẢ từ khóa (phép giao tập hợp)
vector<string> searchBookIdsByKeywords(const InvertedIndex& index, const string& query);

// Tìm và trả về danh sách con trỏ BookRecord* khớp từ khóa từ bảng băm catalog
vector<BookRecord*> searchBooksByKeywords(InvertedIndex& index, BookHashTable& catalog, const string& query);

#endif