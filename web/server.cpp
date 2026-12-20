#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#endif

#include "httplib.h"
#include "json.hpp"

#include "DataStructures.h"
#include "BookHashTable.h"
#include "RangeIndex.h"
#include "FileIO.h"
#include "Benchmark.h"
#include "LoanManager.h"
#include "LRUCache.h"
#include "InvertedIndex.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

using json = nlohmann::json;

// =========================================================
// TRẠNG THÁI TOÀN CỤC CỦA 5 MODULE DSA
// =========================================================
struct LibraryApp {
    BookHashTable catalog;
    YearIndex yearIndex;
    RatingIndex ratingIndex;
    LoanManager loanManager;
    LRUCache recentBooks;
    InvertedIndex searchIndex;
    std::string activeBooksFile = "data/books_10k.csv";
    std::string activeLoansFile = "data/loans.csv";
    std::mutex mtx;
};

static json bookToJson(const BookRecord& b) {
    return {
        {"bookId", b.bookId},
        {"title", b.title},
        {"author", b.author},
        {"publisher", b.publisher},
        {"year", b.year},
        {"rating", b.rating},
        {"totalCopies", b.totalCopies},
        {"availCopies", b.availCopies}
    };
}

static json loanToJson(const LoanRecord& r) {
    return {
        {"loanId", r.loanId},
        {"studentId", r.studentId},
        {"bookId", r.bookId},
        {"quantity", r.quantity},
        {"borrowDate", r.borrowDate},
        {"dueDate", r.dueDate},
        {"isReturned", r.isReturned}
    };
}

static bool reloadBooksDataset(LibraryApp& app, const std::string& filePath, std::string& errOut, int& loadedCount) {
    std::vector<BookRecord> books;
    std::string errMsg;
    if (!loadBooksCSV(filePath, books, &errMsg)) {
        errOut = errMsg.empty() ? ("Khong mo duoc file: " + filePath) : errMsg;
        return false;
    }

    int initCap = std::max(16384, static_cast<int>(books.size()) * 2 + 100);
    initTable(app.catalog, initCap);
    app.yearIndex.clear();
    app.ratingIndex.clear();
    app.searchIndex.wordToBooks.clear();
    initCache(app.recentBooks, DEFAULT_LRU_CAPACITY);

    for (const auto& b : books) {
        putBook(app.catalog, b);
        addToIndex(app.yearIndex, app.ratingIndex, b);
        indexBook(app.searchIndex, b);
    }

    app.activeBooksFile = filePath;
    loadedCount = static_cast<int>(books.size());
    return true;
}

static void sendJson(httplib::Response& res, const json& body, int status = 200) {
    res.status = status;
    res.set_content(body.dump(), "application/json; charset=utf-8");
}

int main() {
    LibraryApp app;
    initTable(app.catalog, 16384);
    initCache(app.recentBooks, DEFAULT_LRU_CAPACITY);

    std::string initErr;
    int initCount = 0;
    if (reloadBooksDataset(app, app.activeBooksFile, initErr, initCount)) {
        std::cout << "[OK] Da nap " << initCount << " sach tu " << app.activeBooksFile << "\n";
    } else {
        std::cout << "[WARN] " << initErr << " (khoi dong voi kho rong)\n";
    }

    if (loadLoansCSV(app.loanManager, app.activeLoansFile)) {
        std::cout << "[OK] Da nap " << app.loanManager.loansById.size()
                  << " phieu muon tu " << app.activeLoansFile << "\n";
    } else {
        std::cout << "[WARN] Chua nap duoc " << app.activeLoansFile << " (khoi dong voi danh sach muon rong)\n";
    }

    httplib::Server svr;

    // Serve giao dien tinh tu thu muc ./web
    if (!svr.set_mount_point("/", "./web")) {
        std::cout << "[WARN] Khong the mount thu muc ./web cho index.html\n";
    }

    // =========================================================
    // 1. THONG KE TONG QUAN
    // =========================================================
    svr.Get("/api/stats", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        long long totalCopies = 0;
        long long availCopies = 0;
        for (const auto& slot : app.catalog.slots) {
            if (slot.state == SLOT_OCCUPIED) {
                totalCopies += slot.data.totalCopies;
                availCopies += slot.data.availCopies;
            }
        }
        int activeLoans = 0;
        for (const auto& kv : app.loanManager.loansById) {
            if (!kv.second.isReturned) activeLoans++;
        }
        sendJson(res, {
            {"totalBooks", app.catalog.count},
            {"hashCapacity", app.catalog.capacity},
            {"tombstones", app.catalog.tombstones},
            {"totalCopies", totalCopies},
            {"availCopies", availCopies},
            {"totalLoans", static_cast<int>(app.loanManager.loansById.size())},
            {"activeLoans", activeLoans},
            {"recentCount", static_cast<int>(app.recentBooks.mapNode.size())},
            {"indexedWords", static_cast<int>(app.searchIndex.wordToBooks.size())},
            {"activeDataset", app.activeBooksFile}
        });
    });

    // =========================================================
    // 2. DANH SACH SACH PHAN TRANG (KHONG LAG TRINH DUYET)
    // =========================================================
    svr.Get("/api/books", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        int page = 1;
        int limit = 20;
        if (req.has_param("page")) page = std::max(1, std::stoi(req.get_param_value("page")));
        if (req.has_param("limit")) limit = std::clamp(std::stoi(req.get_param_value("limit")), 1, 100);

        int offset = (page - 1) * limit;
        int seen = 0;
        json items = json::array();

        for (const auto& slot : app.catalog.slots) {
            if (slot.state != SLOT_OCCUPIED) continue;
            if (seen >= offset && static_cast<int>(items.size()) < limit) {
                items.push_back(bookToJson(slot.data));
            }
            seen++;
        }

        int totalPages = std::max(1, (app.catalog.count + limit - 1) / limit);
        sendJson(res, {
            {"items", items},
            {"page", page},
            {"limit", limit},
            {"total", app.catalog.count},
            {"totalPages", totalPages}
        });
    });

    // =========================================================
    // 3. MC5: TIM KIEM TU KHOA (INVERTED INDEX)
    // =========================================================
    svr.Get("/api/books/search", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string q = req.has_param("q") ? req.get_param_value("q") : "";
        int limit = req.has_param("limit") ? std::clamp(std::stoi(req.get_param_value("limit")), 1, 200) : 50;

        std::vector<BookRecord*> matches = searchBooksByKeywords(app.searchIndex, app.catalog, q);
        json items = json::array();
        int cap = std::min(static_cast<int>(matches.size()), limit);
        for (int i = 0; i < cap; ++i) {
            if (matches[i]) items.push_back(bookToJson(*matches[i]));
        }

        sendJson(res, {
            {"query", q},
            {"total", static_cast<int>(matches.size())},
            {"returned", static_cast<int>(items.size())},
            {"items", items}
        });
    });

    // =========================================================
    // 4. MC2: LOC THEO KHOANG NAM & RATING (STD::MULTIMAP)
    // =========================================================
    svr.Get("/api/books/range", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        bool hasYear = req.has_param("minYear") && req.has_param("maxYear")
                       && !req.get_param_value("minYear").empty() && !req.get_param_value("maxYear").empty();
        bool hasRating = req.has_param("minRating") && req.has_param("maxRating")
                         && !req.get_param_value("minRating").empty() && !req.get_param_value("maxRating").empty();
        int limit = req.has_param("limit") ? std::clamp(std::stoi(req.get_param_value("limit")), 1, 200) : 50;

        std::vector<std::string> ids;
        if (hasYear && hasRating) {
            int minY = std::stoi(req.get_param_value("minYear"));
            int maxY = std::stoi(req.get_param_value("maxYear"));
            float minR = std::stof(req.get_param_value("minRating"));
            float maxR = std::stof(req.get_param_value("maxRating"));

            auto yearIds = searchByYearRange(app.yearIndex, minY, maxY);
            auto ratingIds = searchByRatingRange(app.ratingIndex, minR, maxR);
            std::unordered_set<std::string> ratingSet(ratingIds.begin(), ratingIds.end());
            for (const auto& id : yearIds) {
                if (ratingSet.count(id)) ids.push_back(id);
            }
        } else if (hasYear) {
            int minY = std::stoi(req.get_param_value("minYear"));
            int maxY = std::stoi(req.get_param_value("maxYear"));
            ids = searchByYearRange(app.yearIndex, minY, maxY);
        } else if (hasRating) {
            float minR = std::stof(req.get_param_value("minRating"));
            float maxR = std::stof(req.get_param_value("maxRating"));
            ids = searchByRatingRange(app.ratingIndex, minR, maxR);
        } else {
            sendJson(res, {{"error", "Vui long nhap khoang Nam hoac Rating"}}, 400);
            return;
        }

        json items = json::array();
        int cap = std::min(static_cast<int>(ids.size()), limit);
        for (int i = 0; i < cap; ++i) {
            BookRecord* b = getBook(app.catalog, ids[i]);
            if (b) items.push_back(bookToJson(*b));
        }

        sendJson(res, {
            {"total", static_cast<int>(ids.size())},
            {"returned", static_cast<int>(items.size())},
            {"items", items}
        });
    });

    // =========================================================
    // 5. MC4: SACH VUA XEM GAN NHAT (DOUBLY LINKED LIST LRU)
    // =========================================================
    svr.Get("/api/books/recent", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::vector<std::string> ids = getRecentBooks(app.recentBooks);
        json items = json::array();
        for (const auto& id : ids) {
            BookRecord* b = getBook(app.catalog, id);
            if (b) items.push_back(bookToJson(*b));
        }
        sendJson(res, {
            {"capacity", app.recentBooks.capacity},
            {"count", static_cast<int>(items.size())},
            {"items", items}
        });
    });

    // =========================================================
    // 6. LUU & IMPORT CSV (MC2 + MC3)
    // =========================================================
    svr.Post("/api/books/save", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string errMsg;
        bool okBooks = saveBooksCSV(app.activeBooksFile, app.catalog, &errMsg);
        bool okLoans = saveLoansCSV(app.loanManager, app.activeLoansFile);
        if (!okBooks || !okLoans) {
            sendJson(res, {{"error", "Luu file that bai: " + errMsg}}, 500);
            return;
        }
        sendJson(res, {
            {"message", "Da luu thanh cong vao " + app.activeBooksFile + " va " + app.activeLoansFile}
        });
    });

    svr.Post("/api/books/import", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        try {
            auto body = json::parse(req.body);
            std::string targetPath;

            if (body.contains("csvContent") && body["csvContent"].is_string()) {
                // Luu tam noi dung CSV upload len va nap bang loadBooksCSV
                targetPath = "data/uploaded_books.csv";
                std::ofstream out(targetPath, std::ios::binary | std::ios::trunc);
                out << body["csvContent"].get<std::string>();
                out.close();
            } else if (body.contains("dataset")) {
                std::string ds = body["dataset"].get<std::string>();
                if (ds == "100k") targetPath = "data/books_100k.csv";
                else targetPath = "data/books_10k.csv";
            } else {
                sendJson(res, {{"error", "Thieu tham so dataset hoac csvContent"}}, 400);
                return;
            }

            std::string errOut;
            int loaded = 0;
            if (!reloadBooksDataset(app, targetPath, errOut, loaded)) {
                sendJson(res, {{"error", errOut}}, 400);
                return;
            }
            sendJson(res, {
                {"message", "Da nap " + std::to_string(loaded) + " sach tu " + targetPath},
                {"count", loaded},
                {"activeDataset", targetPath}
            });
        } catch (const std::exception& e) {
            sendJson(res, {{"error", std::string("Du lieu khong hop le: ") + e.what()}}, 400);
        }
    });

    // =========================================================
    // 7. MC1: TRA CUU CHINH XAC O(1) + CAP NHAT LRU (MC4)
    // =========================================================
    svr.Get(R"(/api/books/([^/]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string bookId = req.matches[1];
        BookRecord* b = getBook(app.catalog, bookId);
        if (!b) {
            sendJson(res, {{"error", "Khong tim thay sach co ma: " + bookId}}, 404);
            return;
        }
        // Ghi nhan vao LRU Cache (MC4)
        touchBook(app.recentBooks, bookId);
        sendJson(res, bookToJson(*b));
    });

    // =========================================================
    // 8. THEM SACH MOI (DONG BO MC1 + MC2 + MC5)
    // =========================================================
    svr.Post("/api/books", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        try {
            auto body = json::parse(req.body);
            BookRecord b;
            b.bookId = body.at("bookId").get<std::string>();
            b.title = body.at("title").get<std::string>();
            b.author = body.at("author").get<std::string>();
            b.publisher = body.value("publisher", "");
            b.year = body.at("year").get<int>();
            b.rating = body.at("rating").get<float>();
            b.totalCopies = body.at("totalCopies").get<int>();
            b.availCopies = body.value("availCopies", b.totalCopies);

            if (b.bookId.empty() || b.title.empty()) {
                sendJson(res, {{"error", "Ma sach va Ten sach khong duoc de trong"}}, 400);
                return;
            }
            if (b.rating < 0.0f || b.rating > 5.0f || b.totalCopies < 0 || b.availCopies < 0 || b.availCopies > b.totalCopies) {
                sendJson(res, {{"error", "Rating (0-5) hoac so luong ban khong hop le"}}, 400);
                return;
            }
            if (getBook(app.catalog, b.bookId) != nullptr) {
                sendJson(res, {{"error", "Ma sach da ton tai: " + b.bookId}}, 409);
                return;
            }

            if (!putBook(app.catalog, b)) {
                sendJson(res, {{"error", "Them sach vao Hash Table that bai"}}, 500);
                return;
            }
            addToIndex(app.yearIndex, app.ratingIndex, b);
            indexBook(app.searchIndex, b);

            sendJson(res, {{"message", "Da them sach thanh cong"}, {"book", bookToJson(b)}}, 201);
        } catch (const std::exception& e) {
            sendJson(res, {{"error", std::string("Du lieu khong hop le: ") + e.what()}}, 400);
        }
    });

    // =========================================================
    // 9. SUA / NHAP THEM SO LUONG SACH (DONG BO MC1 + MC2 + MC5)
    // =========================================================
    svr.Put(R"(/api/books/([^/]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string bookId = req.matches[1];
        BookRecord* existing = getBook(app.catalog, bookId);
        if (!existing) {
            sendJson(res, {{"error", "Khong tim thay sach: " + bookId}}, 404);
            return;
        }
        try {
            BookRecord oldBook = *existing;
            auto body = json::parse(req.body);

            BookRecord updated = oldBook;
            if (body.contains("title")) updated.title = body["title"].get<std::string>();
            if (body.contains("author")) updated.author = body["author"].get<std::string>();
            if (body.contains("publisher")) updated.publisher = body["publisher"].get<std::string>();
            if (body.contains("year")) updated.year = body["year"].get<int>();
            if (body.contains("rating")) updated.rating = body["rating"].get<float>();
            if (body.contains("totalCopies")) updated.totalCopies = body["totalCopies"].get<int>();
            if (body.contains("availCopies")) updated.availCopies = body["availCopies"].get<int>();

            // Ho tro nhap them kho nhanh (addCopies)
            if (body.contains("addCopies")) {
                int add = body["addCopies"].get<int>();
                updated.totalCopies += add;
                updated.availCopies += add;
            }

            if (updated.rating < 0.0f || updated.rating > 5.0f || updated.totalCopies < 0 ||
                updated.availCopies < 0 || updated.availCopies > updated.totalCopies) {
                sendJson(res, {{"error", "Thong so cap nhat khong hop le"}}, 400);
                return;
            }

            removeFromIndex(app.yearIndex, app.ratingIndex, oldBook);
            updateBook(app.catalog, updated);
            addToIndex(app.yearIndex, app.ratingIndex, updated);
            updateBookInIndex(app.searchIndex, oldBook, updated);

            sendJson(res, {{"message", "Da cap nhat sach thanh cong"}, {"book", bookToJson(updated)}});
        } catch (const std::exception& e) {
            sendJson(res, {{"error", std::string("Du lieu khong hop le: ") + e.what()}}, 400);
        }
    });

    // =========================================================
    // 10. XOA SACH (DONG BO MC1 + MC2 + MC4 + MC5)
    // =========================================================
    svr.Delete(R"(/api/books/([^/]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string bookId = req.matches[1];
        BookRecord* existing = getBook(app.catalog, bookId);
        if (!existing) {
            sendJson(res, {{"error", "Khong tim thay sach: " + bookId}}, 404);
            return;
        }
        BookRecord oldBook = *existing;
        removeBook(app.catalog, bookId);
        removeFromIndex(app.yearIndex, app.ratingIndex, oldBook);
        removeFromCache(app.recentBooks, bookId);
        removeBookFromIndex(app.searchIndex, oldBook);

        sendJson(res, {{"message", "Da xoa sach " + bookId + " khoi toan bo he thong"}});
    });

    // =========================================================
    // 11. MC3: QUAN LY MUON / TRA & CANH BAO QUA HAN
    // =========================================================
    svr.Get("/api/loans", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        std::string status = req.has_param("status") ? req.get_param_value("status") : "all";
        json items = json::array();
        for (const auto& kv : app.loanManager.loansById) {
            const LoanRecord& r = kv.second;
            if (status == "active" && r.isReturned) continue;
            if (status == "returned" && !r.isReturned) continue;
            items.push_back(loanToJson(r));
        }
        sendJson(res, {{"total", static_cast<int>(items.size())}, {"items", items}});
    });

    svr.Post("/api/loans/borrow", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        try {
            auto body = json::parse(req.body);
            LoanRecord r;
            r.loanId = body.at("loanId").get<std::string>();
            r.studentId = body.at("studentId").get<std::string>();
            r.bookId = body.at("bookId").get<std::string>();
            r.quantity = body.value("quantity", 1);
            r.borrowDate = body.at("borrowDate").get<int>();
            r.dueDate = body.at("dueDate").get<int>();
            r.isReturned = false;

            if (!borrowBook(app.loanManager, app.catalog, r)) {
                sendJson(res, {{"error", "Muon sach that bai (trung ma phieu, sai ma sach, hoac het sach trong kho)"}}, 400);
                return;
            }
            touchBook(app.recentBooks, r.bookId);
            sendJson(res, {{"message", "Muon sach thanh cong"}, {"loan", loanToJson(r)}}, 201);
        } catch (const std::exception& e) {
            sendJson(res, {{"error", std::string("Du lieu khong hop le: ") + e.what()}}, 400);
        }
    });

    svr.Post("/api/loans/return", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        try {
            auto body = json::parse(req.body);
            std::string loanId = body.at("loanId").get<std::string>();
            if (!returnBook(app.loanManager, app.catalog, loanId)) {
                sendJson(res, {{"error", "Khong the tra sach (khong tim thay phieu hoac da tra truoc do)"}}, 400);
                return;
            }
            sendJson(res, {{"message", "Da tra sach thanh cong (Lazy Deletion + cong lai kho MC1)"}});
        } catch (const std::exception& e) {
            sendJson(res, {{"error", std::string("Du lieu khong hop le: ") + e.what()}}, 400);
        }
    });

    svr.Get("/api/loans/overdue", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(app.mtx);
        int currentDate = req.has_param("date") ? std::stoi(req.get_param_value("date")) : 20261217;
        int k = req.has_param("k") ? std::clamp(std::stoi(req.get_param_value("k")), 1, 100) : 10;
        int finePerDay = req.has_param("finePerDay") ? std::stoi(req.get_param_value("finePerDay")) : 5000;

        auto overdueList = getMostOverdueLoans(app.loanManager, currentDate, k);
        json items = json::array();
        for (const auto& r : overdueList) {
            json item = loanToJson(r);
            item["fine"] = calculateFine(r.dueDate, currentDate, finePerDay);
            items.push_back(item);
        }
        sendJson(res, {
            {"currentDate", currentDate},
            {"finePerDay", finePerDay},
            {"count", static_cast<int>(items.size())},
            {"items", items}
        });
    });

    // =========================================================
    // 12. MC2: BENCHMARK HIEU NANG 10K VS 100K
    // =========================================================
    svr.Get("/api/benchmark", [&](const httplib::Request& req, httplib::Response& res) {
        std::size_t queries = req.has_param("queries")
            ? static_cast<std::size_t>(std::clamp(std::stoi(req.get_param_value("queries")), 50, 2000))
            : 300;

        auto benchFile = [&](const std::string& path) -> json {
            std::vector<BookRecord> books;
            std::string err;
            if (!loadBooksCSV(path, books, &err)) {
                return {{"available", false}, {"error", err}};
            }

            BookHashTable tmpTable;
            initTable(tmpTable, static_cast<int>(books.size()) * 2 + 100);
            YearIndex tmpYear;
            RatingIndex tmpRating;
            for (const auto& b : books) {
                putBook(tmpTable, b);
                addToIndex(tmpYear, tmpRating, b);
            }

            auto exactRes = runExactLookupBenchmark(
                books,
                [&](const std::string& id) -> const BookRecord* {
                    return getBook(tmpTable, id);
                },
                queries
            );
            auto rangeRes = runBenchmark(books, tmpYear, queries);

            return {
                {"available", true},
                {"file", path},
                {"recordCount", exactRes.recordCount},
                {"queryCount", exactRes.queryCount},
                {"exactLookup", {
                    {"vectorMs", exactRes.vectorScanMilliseconds},
                    {"hashTableMs", exactRes.hashTableMilliseconds},
                    {"resultsMatch", exactRes.resultsMatch}
                }},
                {"rangeQuery", {
                    {"vectorMs", rangeRes.vectorScanMilliseconds},
                    {"multimapMs", rangeRes.multimapMilliseconds},
                    {"resultsMatch", rangeRes.resultsMatch}
                }}
            };
        };

        json result = {
            {"queries", queries},
            {"dataset10k", benchFile("data/books_10k.csv")},
            {"dataset100k", benchFile("data/books_100k.csv")}
        };
        sendJson(res, result);
    });

    std::cout << "====================================================\n";
    std::cout << "  Library DSA Web Server dang chay tai:\n";
    std::cout << "  http://localhost:8080\n";
    std::cout << "====================================================\n";

    svr.listen("0.0.0.0", 8080);

    // Giai phong bo nho Doubly Linked List (MC4) khi tat server
    destroyCache(app.recentBooks);
    return 0;
}