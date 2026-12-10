// Library Management System - C++17
// Concepts: classes, encapsulation, STL containers, file handling, exceptions.
// Build:  g++ -std=c++17 -Wall -o library library.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <cstdio>
#include <stdexcept>

using namespace std;

// ---------- Helpers ----------
const int    MAX_LOANS    = 3;    // books a member can hold at once
const int    LOAN_DAYS    = 14;   // loan period
const double FINE_PER_DAY = 2.0;  // fine after due date

vector<string> split(const string& s, char d = '|') {
    vector<string> out;
    string tok;
    istringstream is(s);
    while (getline(is, tok, d)) out.push_back(tok);
    return out;
}

string lower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return tolower(c); });
    return s;
}

string clean(string s) {               // '|' is our file delimiter
    replace(s.begin(), s.end(), '|', ' ');
    return s;
}

string fmtDate(time_t t) {
    if (t == 0) return "-";
    char buf[16];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&t));
    return buf;
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

int readInt(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos;
            int v = stoi(s, &pos);
            if (pos == s.size() && v > 0) return v;
        } catch (...) {}
        cout << "  Enter a positive whole number.\n";
    }
}

// ---------- Entities ----------
class Book {
    int id;
    string title, author;
    int copies, available;
public:
    Book(int i, string t, string a, int c, int av)
        : id(i), title(move(t)), author(move(a)), copies(c), available(av) {}
    int getId() const { return id; }
    const string& getTitle() const { return title; }
    const string& getAuthor() const { return author; }
    int getCopies() const { return copies; }
    int getAvailable() const { return available; }
    void addCopies(int n) { copies += n; available += n; }
    void checkOut() {
        if (available <= 0) throw runtime_error("No copies available");
        --available;
    }
    void checkIn() { ++available; }
    string serialize() const {
        ostringstream os;
        os << id << '|' << title << '|' << author << '|' << copies << '|' << available;
        return os.str();
    }
    void print() const {
        cout << "  [" << right << setw(3) << id << "] " << left << setw(30) << title.substr(0, 29)
             << setw(22) << author.substr(0, 21) << right
             << available << "/" << copies << " available\n";
    }
};

class Member {
    int id;
    string name;
public:
    Member(int i, string n) : id(i), name(move(n)) {}
    int getId() const { return id; }
    const string& getName() const { return name; }
    string serialize() const { return to_string(id) + '|' + name; }
};

struct Loan {
    int bookId, memberId;
    time_t issued, returned;           // returned == 0 -> still out
    time_t due() const { return issued + static_cast<time_t>(LOAN_DAYS) * 86400; }
    string serialize() const {
        ostringstream os;
        os << bookId << '|' << memberId << '|' << issued << '|' << returned;
        return os.str();
    }
};

// ---------- Library ----------
class Library {
    vector<Book> books;
    vector<Member> members;
    vector<Loan> loans;
    const string bookFile = "books.dat", memberFile = "members.dat", loanFile = "loans.dat";

    template <typename T>
    void saveFile(const string& path, const vector<T>& items) const {
        string tmp = path + ".tmp";
        {
            ofstream f(tmp, ios::trunc);
            if (!f) throw runtime_error("Cannot write " + path);
            for (const auto& x : items) f << x.serialize() << '\n';
        }
        remove(path.c_str());
        if (rename(tmp.c_str(), path.c_str()) != 0) throw runtime_error("Cannot update " + path);
    }
    void saveAll() const {
        saveFile(bookFile, books);
        saveFile(memberFile, members);
        saveFile(loanFile, loans);
    }

    void load() {
        string line;
        { ifstream f(bookFile);
          while (getline(f, line)) {
              auto p = split(line);
              if (p.size() == 5) try { books.emplace_back(stoi(p[0]), p[1], p[2], stoi(p[3]), stoi(p[4])); } catch (...) {}
          } }
        { ifstream f(memberFile);
          while (getline(f, line)) {
              auto p = split(line);
              if (p.size() == 2) try { members.emplace_back(stoi(p[0]), p[1]); } catch (...) {}
          } }
        { ifstream f(loanFile);
          while (getline(f, line)) {
              auto p = split(line);
              if (p.size() == 4) try {
                  loans.push_back({stoi(p[0]), stoi(p[1]),
                                   static_cast<time_t>(stoll(p[2])), static_cast<time_t>(stoll(p[3]))});
              } catch (...) {}
          } }
    }

    Book* findBook(int id) {
        for (auto& b : books) if (b.getId() == id) return &b;
        return nullptr;
    }
    Member* findMember(int id) {
        for (auto& m : members) if (m.getId() == id) return &m;
        return nullptr;
    }
    int activeLoans(int memberId) const {
        return count_if(loans.begin(), loans.end(),
                        [&](const Loan& l) { return l.memberId == memberId && l.returned == 0; });
    }

public:
    Library() { load(); }

    int addBook(const string& title, const string& author, int copies) {
        // Same title+author already exists? Just add copies.
        for (auto& b : books)
            if (lower(b.getTitle()) == lower(title) && lower(b.getAuthor()) == lower(author)) {
                b.addCopies(copies);
                saveAll();
                return b.getId();
            }
        int id = 1;
        for (const auto& b : books) id = max(id, b.getId() + 1);
        books.emplace_back(id, clean(title), clean(author), copies, copies);
        saveAll();
        return id;
    }

    int addMember(const string& name) {
        int id = 100;
        for (const auto& m : members) id = max(id, m.getId() + 1);
        members.emplace_back(id, clean(name));
        saveAll();
        return id;
    }

    void issueBook(int bookId, int memberId) {
        Book* b = findBook(bookId);
        Member* m = findMember(memberId);
        if (!b) throw runtime_error("Book not found");
        if (!m) throw runtime_error("Member not found");
        if (activeLoans(memberId) >= MAX_LOANS)
            throw runtime_error("Member already has " + to_string(MAX_LOANS) + " books");
        for (const auto& l : loans)
            if (l.bookId == bookId && l.memberId == memberId && l.returned == 0)
                throw runtime_error("Member already has this book");
        b->checkOut();
        Loan l{bookId, memberId, time(nullptr), 0};
        loans.push_back(l);
        saveAll();
        cout << "Issued '" << b->getTitle() << "' to " << m->getName()
             << ". Due on " << fmtDate(l.due()) << ".\n";
    }

    void returnBook(int bookId, int memberId) {
        for (auto& l : loans) {
            if (l.bookId == bookId && l.memberId == memberId && l.returned == 0) {
                l.returned = time(nullptr);
                findBook(bookId)->checkIn();
                saveAll();
                cout << "Book returned.\n";
                if (l.returned > l.due()) {
                    int daysLate = static_cast<int>((l.returned - l.due() + 86399) / 86400);
                    cout << "Overdue by " << daysLate << " day(s). Fine: Rs "
                         << fixed << setprecision(2) << daysLate * FINE_PER_DAY << '\n';
                }
                return;
            }
        }
        throw runtime_error("No matching active loan found");
    }

    // Case-insensitive substring search on title or author.
    void search(const string& query, bool byTitle) const {
        string q = lower(query);
        bool any = false;
        for (const auto& b : books) {
            const string& field = byTitle ? b.getTitle() : b.getAuthor();
            if (lower(field).find(q) != string::npos) { b.print(); any = true; }
        }
        if (!any) cout << "  No matching books.\n";
    }

    void listBooks() const {
        if (books.empty()) cout << "  No books yet.\n";
        for (const auto& b : books) b.print();
    }

    void listMembers() const {
        if (members.empty()) cout << "  No members yet.\n";
        for (const auto& m : members)
            cout << "  [" << m.getId() << "] " << m.getName()
                 << "  (" << activeLoans(m.getId()) << " book(s) out)\n";
    }

    void showMemberLoans(int memberId) {
        Member* m = findMember(memberId);
        if (!m) throw runtime_error("Member not found");
        bool any = false;
        for (const auto& l : loans) {
            if (l.memberId != memberId || l.returned != 0) continue;
            const Book* b = findBook(l.bookId);
            cout << "  [" << l.bookId << "] " << (b ? b->getTitle() : "?")
                 << "  issued " << fmtDate(l.issued) << ", due " << fmtDate(l.due())
                 << (time(nullptr) > l.due() ? "  ** OVERDUE **" : "") << '\n';
            any = true;
        }
        if (!any) cout << "  " << m->getName() << " has no books out.\n";
    }
};

// ---------- UI ----------
int main() {
    Library lib;
    while (true) {
        cout << "\n===== LIBRARY MANAGEMENT SYSTEM =====\n"
             << "1. Add book           5. Search by title\n"
             << "2. Add member         6. Search by author\n"
             << "3. Issue book         7. List all books\n"
             << "4. Return book        8. List members\n"
             << "9. Books held by a member\n"
             << "0. Exit\n";
        string c = readLine("Choice: ");
        try {
            if (c == "1") {
                string t = readLine("Title: "), a = readLine("Author: ");
                if (t.empty() || a.empty()) throw runtime_error("Title and author are required");
                int n = readInt("Number of copies: ");
                cout << "Book saved with ID " << lib.addBook(t, a, n) << ".\n";
            } else if (c == "2") {
                string n = readLine("Member name: ");
                if (n.empty()) throw runtime_error("Name is required");
                cout << "Member added with ID " << lib.addMember(n) << ".\n";
            } else if (c == "3") {
                int b = readInt("Book ID: "), m = readInt("Member ID: ");
                lib.issueBook(b, m);
            } else if (c == "4") {
                int b = readInt("Book ID: "), m = readInt("Member ID: ");
                lib.returnBook(b, m);
            } else if (c == "5") { lib.search(readLine("Title contains: "), true);
            } else if (c == "6") { lib.search(readLine("Author contains: "), false);
            } else if (c == "7") { lib.listBooks();
            } else if (c == "8") { lib.listMembers();
            } else if (c == "9") { lib.showMemberLoans(readInt("Member ID: "));
            } else if (c == "0") { cout << "Goodbye!\n"; break;
            } else cout << "Invalid choice.\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
        if (!cin) break;
    }
    return 0;
}
