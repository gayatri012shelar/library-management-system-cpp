#include <bits/stdc++.h>
using namespace std;

// Compile: g++ -std=c++17 -O2 -o lms lms.cpp
// Execute: .\lms.exe

// ---------- Utilities ----------
namespace util {

    // trim helpers
    static inline string ltrim(string s) {
        s.erase(s.begin(), find_if(s.begin(), s.end(), [](unsigned char ch) {
            return !isspace(ch);
        }));
        return s;
    }

    static inline string rtrim(string s) {
        s.erase(find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
            return !isspace(ch);
        }).base(), s.end());
        return s;
    }

    static inline string trim(string s) {
        return rtrim(ltrim(s));
    }

    // CSV escaping: minimal RFC4180 compliance
    static inline string csv_escape(const string &field) {
        bool needQuotes = field.find_first_of(",\n\r\"") != string::npos;
        string out = field;
        size_t pos = 0;

        while ((pos = out.find('"', pos)) != string::npos) {
            out.insert(pos, 1, '"');
            pos += 2;
        }

        if (needQuotes) {
            return string("\"") + out + "\"";
        }
        return out;
    }

    static inline vector<string> csv_split(const string &line) {
        vector<string> fields;
        string cur;
        bool inQuotes = false;

        for (size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            if (inQuotes) {
                if (c == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') {
                        cur.push_back('"');
                        ++i;
                    }
                    else {
                        inQuotes = false;
                    }
                }
                else {
                    cur.push_back(c);
                }
            }
            else {
                if (c == '"') {
                    inQuotes = true;
                }
                else if (c == ',') {
                    fields.push_back(cur);
                    cur.clear();
                }
                else {
                    cur.push_back(c);
                }
            }
        }

        fields.push_back(cur);
        return fields;
    }

    // date: YYYY-MM-DD
    static inline tm parse_date(const string &s) {
        tm t{};
        t.tm_isdst = -1;
        if (s.size() >= 10) {
            t.tm_year = stoi(s.substr(0, 4)) - 1900;
            t.tm_mon  = stoi(s.substr(5, 2)) - 1;
            t.tm_mday = stoi(s.substr(8, 2));
        }
        return t;
    }

    static inline string fmt_date(const tm &t) {
        char buf[16];
        tm c = t;
        strftime(buf, sizeof(buf), "%Y-%m-%d", &c);
        return string(buf);
    }

    static inline string today() {
        time_t now = time(nullptr);
        tm *lt = localtime(&now);
        return fmt_date(*lt);
    }

    static inline string add_days(const string &date, int days) {
        tm t = parse_date(date);
        time_t tt = mktime(&t);
        tt += static_cast<long long>(days) * 24 * 60 * 60;
        tm *lt = localtime(&tt);
        return fmt_date(*lt);
    }

    static inline int days_between(const string &a, const string &b) {
        tm ta = parse_date(a);
        tm tb = parse_date(b);
        time_t tta = mktime(&ta);
        time_t ttb = mktime(&tb);
        long long diff = (ttb - tta) / (24 * 60 * 60);
        return static_cast<int>(diff);
    }

    // ID generator based on time + counter
    static inline string make_id(const string &prefix) {
        static atomic<long long> counter{0};
        long long c = ++counter;
        long long ms = chrono::duration_cast<chrono::milliseconds>(
            chrono::system_clock::now().time_since_epoch()).count();
        return prefix + to_string(ms) + string("-") + to_string(c);
    }

    template <typename T>
    string join_csv_row(const vector<T> &cols) {
        string out;
        for (size_t i = 0; i < cols.size(); ++i) {
            if (i) {
                out.push_back(',');
            }
            out += csv_escape(string(cols[i]));
        }
        return out;
    }
}

// ---------- Models ----------
struct Item {
    string itemId, title, authors, isbn, language, format, subjects, status;
};

struct Copy {
    string barcode, itemId, branch, shelf, condition, price, acquiredOn, lendable, status;
};

struct Patron {
    string patronId, name, type, phone, email, status;
};

struct Loan {
    string loanId, barcode, patronId, issueDate, dueDate, returnDate, renewals;
};

struct Hold {
    string holdId, patronId, itemId, pickupBranch, status, createdOn, expiresOn, queuePos;
};

// ---------- Policies (simple defaults) ----------
struct Policy {
    int maxLoans, loanDays, maxRenew, finePerDay, maxHolds;
};

static map<string, Policy> POLICY = {
    {"Adult", {8,  21, 2, 3,  10}},
    {"Student", {5,  14, 1, 2,  5}},
    {"Senior", {8,  28, 3, 1,  10}},
    {"Child", {3,  14, 1, 1,  3}},
    {"Guest", {1,  7,  0, 5,  1}},
    {"Staff", {10, 30, 3, 0, 15}}
};

// Loan duration adjustment by format (negative = shorter)
static map<string, int> FORMAT_LEND_DAYS = {
    {"Book", 0}, {"DVD", -14}, {"Audio", -7}, {"Audio Book", -7}, {"Magazine", -7}, {"eBook", -14}
};

static unordered_set<string> NON_LENDABLE_FORMATS = {"Reference"};

// ---------- Generic File Repository (templates) ----------
template <typename T>
struct CsvMapper {
    static vector<string> to_vec(const T &);
    static T from_vec(const vector<string> &);
    static string header();
};

template <typename T>
class FileRepo {
    string path;
    bool ensureHeader;

public:
    FileRepo(string p, bool withHeader = true) : path(move(p)), ensureHeader(withHeader) {
        if (ensureHeader && !ifstream(path).good()) {
            ofstream f(path);
            f << CsvMapper<T>::header() << "\n";
        }
    }

    vector<T> loadAll() {
        vector<T> v;
        ifstream f(path);
        string line;
        if (!f.good()) return v;

        bool first = true;
        while (getline(f, line)) {
            if (line.empty()) continue;
            if (first) {
                first = false;
                if (line.rfind(CsvMapper<T>::header(), 0) == 0) continue;
            }
            auto cols = util::csv_split(line);
            v.push_back(CsvMapper<T>::from_vec(cols));
        }
        return v;
    }

    void overwriteAll(const vector<T> &rows) {
        ofstream f(path);
        f << CsvMapper<T>::header() << "\n";
        for (const auto &r : rows) {
            auto cols = CsvMapper<T>::to_vec(r);
            f << util::join_csv_row(cols) << "\n";
        }
    }

    void append(const T &row) {
        ofstream f(path, ios::app);
        auto cols = CsvMapper<T>::to_vec(row);
        f << util::join_csv_row(cols) << "\n";
    }
};

// ---------- CSV Mappers ----------
template <>
struct CsvMapper<Item> {
    static vector<string> to_vec(const Item &x) {
        return {x.itemId, x.title, x.authors, x.isbn, x.language, x.format, x.subjects, x.status};
    }

    static Item from_vec(const vector<string> &v) {
        Item x;
        auto a = v;
        a.resize(8);
        x.itemId = a[0];
        x.title = a[1];
        x.authors = a[2];
        x.isbn = a[3];
        x.language = a[4];
        x.format = a[5];
        x.subjects = a[6];
        x.status = a[7];
        return x;
    }

    static string header() {
        return "itemId,title,authors,isbn,language,format,subjects,status";
    }
};

template <>
struct CsvMapper<Copy> {
    static vector<string> to_vec(const Copy &x) {
        return {x.barcode, x.itemId, x.branch, x.shelf, x.condition, x.price, x.acquiredOn, x.lendable, x.status};
    }

    static Copy from_vec(const vector<string> &v) {
        Copy x;
        auto a = v;
        a.resize(9);
        x.barcode = a[0];
        x.itemId = a[1];
        x.branch = a[2];
        x.shelf = a[3];
        x.condition = a[4];
        x.price = a[5];
        x.acquiredOn = a[6];
        x.lendable = a[7];
        x.status = a[8];
        return x;
    }

    static string header() {
        return "barcode,itemId,branch,shelf,condition,price,acquiredOn,lendable,status";
    }
};

template <>
struct CsvMapper<Patron> {
    static vector<string> to_vec(const Patron &x) {
        return {x.patronId, x.name, x.type, x.phone, x.email, x.status};
    }

    static Patron from_vec(const vector<string> &v) {
        Patron x;
        auto a = v;
        a.resize(6);
        x.patronId = a[0];
        x.name = a[1];
        x.type = a[2];
        x.phone = a[3];
        x.email = a[4];
        x.status = a[5];
        return x;
    }

    static string header() {
        return "patronId,name,type,phone,email,status";
    }
};

template <>
struct CsvMapper<Loan> {
    static vector<string> to_vec(const Loan &x) {
        return {x.loanId, x.barcode, x.patronId, x.issueDate, x.dueDate, x.returnDate, x.renewals};
    }

    static Loan from_vec(const vector<string> &v) {
        Loan x;
        auto a = v;
        a.resize(7);
        x.loanId = a[0];
        x.barcode = a[1];
        x.patronId = a[2];
        x.issueDate = a[3];
        x.dueDate = a[4];
        x.returnDate = a[5];
        x.renewals = a[6];
        return x;
    }

    static string header() {
        return "loanId,barcode,patronId,issueDate,dueDate,returnDate,renewals";
    }
};

template <>
struct CsvMapper<Hold> {
    static vector<string> to_vec(const Hold &x) {
        return {x.holdId, x.patronId, x.itemId, x.pickupBranch, x.status, x.createdOn, x.expiresOn, x.queuePos};
    }

    static Hold from_vec(const vector<string> &v) {
        Hold x;
        auto a = v;
        a.resize(8);
        x.holdId = a[0];
        x.patronId = a[1];
        x.itemId = a[2];
        x.pickupBranch = a[3];
        x.status = a[4];
        x.createdOn = a[5];
        x.expiresOn = a[6];
        x.queuePos = a[7];
        return x;
    }

    static string header() {
        return "holdId,patronId,itemId,pickupBranch,status,createdOn,expiresOn,queuePos";
    }
};

// ---------- Global repos ----------
static FileRepo<Item>   items("items.csv");
static FileRepo<Copy>   copies("copies.csv");
static FileRepo<Patron> patrons("patrons.csv");
static FileRepo<Loan>   loans("loans.csv");
static FileRepo<Hold>   holds("holds.csv");

// ---------- In-memory caches + indexes ----------
static vector<Item>   ITEMS_MEM;
static vector<Copy>   COPIES_MEM;
static vector<Patron> PATRONS_MEM;
static vector<Loan>   LOANS_MEM;
static vector<Hold>   HOLDS_MEM;

static unordered_map<string, size_t> IDX_ITEM_BY_ID;   // itemId  -> index in ITEMS_MEM
static unordered_map<string, size_t> IDX_COPY_BY_BAR;  // barcode -> index in COPIES_MEM
static unordered_map<string, size_t> IDX_PATRON_BY_ID; // patronId-> index in PATRONS_MEM

static void rebuild_indexes() {
    IDX_ITEM_BY_ID.clear();
    for (size_t i = 0; i < ITEMS_MEM.size(); ++i) {
        IDX_ITEM_BY_ID[ITEMS_MEM[i].itemId] = i;
    }

    IDX_COPY_BY_BAR.clear();
    for (size_t i = 0; i < COPIES_MEM.size(); ++i) {
        IDX_COPY_BY_BAR[COPIES_MEM[i].barcode] = i;
    }

    IDX_PATRON_BY_ID.clear();
    for (size_t i = 0; i < PATRONS_MEM.size(); ++i) {
        IDX_PATRON_BY_ID[PATRONS_MEM[i].patronId] = i;
    }
}

// ---------- Prompt helpers (readable menus + defaults) ----------
static inline string to_lower_str(string s) {
    for (char &c : s) {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

// Show a numbered list and return the chosen value.
// Accepts: empty (default), a number, or a case-insensitive text match.
static string prompt_choice(const string &title, const vector<string> &options, int defaultIndex) {
    cout << "\n" << title << "\n";
    for (size_t i = 0; i < options.size(); ++i) {
        cout << "  " << (i + 1) << ") " << options[i];
        if (static_cast<int>(i) == defaultIndex) {
            cout << "  [default]";
        }
        cout << "\n";
    }

    cout << "Choose [1-" << options.size() << "] or type value (Enter = "
         << options[defaultIndex] << "): " << flush;

    string line;
    getline(cin, line);
    if (line.empty()) {
        return options[defaultIndex];
    }

    // If numeric
    bool allDigits = !line.empty() && all_of(line.begin(), line.end(), ::isdigit);
    if (allDigits) {
        int k = stoi(line);
        if (k >= 1 && k <= static_cast<int>(options.size())) {
            return options[static_cast<size_t>(k - 1)];
        }
    }

    // Try case-insensitive text match
    string q = to_lower_str(line);
    for (const auto &opt : options) {
        if (to_lower_str(opt) == q) return opt;

        // allow prefix before slash (e.g., "A1" for "A1/Fiction")
        auto slashPos = opt.find('/');
        if (slashPos != string::npos) {
            string prefix = opt.substr(0, slashPos);
            if (to_lower_str(prefix) == q) {
                return opt;
            }
        }
    }

    cout << "Using default: " << options[defaultIndex] << "\n";
    return options[defaultIndex];
}

// Simple prompt with default value on empty input
static string prompt_with_default(const string &label, const string &defVal) {
    cout << label << " (Enter = " << defVal << "): " << flush;
    string s;
    getline(cin, s);
    if (s.empty()) {
        return defVal;
    }
    return s;
}

// ---------- Helper queries (use memory) ----------
static optional<Item> getItem(const string &itemId) {
    auto it = IDX_ITEM_BY_ID.find(itemId);
    if (it == IDX_ITEM_BY_ID.end()) {
        return nullopt;
    }
    return ITEMS_MEM[it->second];
}

static optional<Copy> getCopy(const string &barcode) {
    auto it = IDX_COPY_BY_BAR.find(barcode);
    if (it == IDX_COPY_BY_BAR.end()) {
        return nullopt;
    }
    return COPIES_MEM[it->second];
}

static optional<Patron> getPatron(const string &pid) {
    auto it = IDX_PATRON_BY_ID.find(pid);
    if (it == IDX_PATRON_BY_ID.end()) {
        return nullopt;
    }
    return PATRONS_MEM[it->second];
}

static vector<Loan> getActiveLoansByPatron(const string &pid) {
    vector<Loan> out;
    for (const auto &l : LOANS_MEM) {
        if (l.patronId == pid && l.returnDate.empty()) {
            out.push_back(l);
        }
    }
    return out;
}

static vector<Hold> getHoldsForItem(const string &itemId) {
    vector<Hold> out;
    for (const auto &h : HOLDS_MEM) {
        if (h.itemId == itemId && h.status == "Waiting") {
            out.push_back(h);
        }
    }
    sort(out.begin(), out.end(), [](const Hold &a, const Hold &b) {
        return stoi(a.queuePos) < stoi(b.queuePos);
    });
    return out;
}

// ---------- Core operations (mutate memory, sync file) ----------
static void op_add_item() {
    Item x;
    x.itemId = util::make_id("IT-");
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Title: " << flush;
    getline(cin, x.title);

    cout << "Authors (comma-separated): " << flush;
    getline(cin, x.authors);

    cout << "ISBN (optional): " << flush;
    getline(cin, x.isbn);

    x.language = prompt_with_default("Language", "English");

    const vector<string> formats = {"Book", "DVD", "Audio Book", "Magazine", "Reference", "eBook"};
    x.format = prompt_choice("Format", formats, /*defaultIndex=*/0);

    cout << "Subjects/Tags (examples: Fiction | Philosophy | Psychology)\n"
            "Use ' | ' to separate multiple (Enter = General)\n> " << flush;
    getline(cin, x.subjects);
    if (x.subjects.empty()) {
        x.subjects = "General";
    }

    x.status = "Active";
    ITEMS_MEM.push_back(x);
    IDX_ITEM_BY_ID[x.itemId] = ITEMS_MEM.size() - 1;
    items.append(x);

    cout << "** Added Item with ID: " << x.itemId << " **\n";
}

static void op_add_copy() {
    Copy c;
    string itemId;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Item ID to add copy to: " << flush;
    getline(cin, itemId);
    if (!getItem(itemId)) {
        cout << "-- Item not found. --\n";
        return;
    }

    c.barcode = util::make_id("BC-");
    c.itemId  = itemId;

    const vector<string> branches = {
        "Main Library", "Central Library", "Community Branch", "Children's Library", "Research Library"
    };
    c.branch = prompt_choice("Branch", branches, /*defaultIndex=*/0);

    const vector<string> shelves = {
        "A1/Fiction", "A2/Non-Fiction", "B1/Classics", "B2/Philosophy",
        "C1/Science & Tech", "C2/Psychology", "D1/Finance & Business",
        "E1/Kids", "E2/Teens", "F1/Reference", "General"
    };
    c.shelf = prompt_choice("Shelf / Section", shelves, /*defaultIndex=*/0);

    const vector<string> conditions = {"New", "Good", "Used", "Worn"};
    c.condition = prompt_choice("Condition", conditions, /*defaultIndex=*/0);

    c.price = prompt_with_default("Price/MRP", "500");
    c.acquiredOn = util::today();

    auto it = IDX_ITEM_BY_ID.find(itemId);
    string fmt = (it != IDX_ITEM_BY_ID.end() ? ITEMS_MEM[it->second].format : string("Book"));
    c.lendable = (NON_LENDABLE_FORMATS.count(fmt) ? "0" : "1");
    c.status = "Available";

    COPIES_MEM.push_back(c);
    IDX_COPY_BY_BAR[c.barcode] = COPIES_MEM.size() - 1;
    copies.append(c);

    cout << "** Added Copy with Barcode: " << c.barcode << " **\n";
    cout << "   (" << c.branch << " / " << c.shelf << ", " << c.condition << ", Rs. " << c.price << ")\n";
}

static void op_list_items() {
    cout << "Items (" << ITEMS_MEM.size() << "):\n";
    for (const auto &x : ITEMS_MEM) {
        cout << x.itemId << " | " << x.title << " | " << x.authors
             << " | ISBN:" << x.isbn << " | " << x.format << " | " << x.status << "\n";
    }
}

static void op_list_copies() {
    cout << "Copies (" << COPIES_MEM.size() << "):\n";
    for (const auto &x : COPIES_MEM) {
        cout << x.barcode << " | item=" << x.itemId << " | " << x.branch << "/" << x.shelf
             << " | status=" << x.status << " | lendable=" << x.lendable << "\n";
    }
}

static void op_add_patron() {
    Patron p;
    p.patronId = util::make_id("PT-");
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Name: " << flush;
    getline(cin, p.name);

    const vector<string> types = {"Adult", "Student", "Senior", "Child", "Guest", "Staff"};
    p.type = prompt_choice("Type", types, /*defaultIndex=*/0);

    p.phone = prompt_with_default("Phone", "0000000000");
    p.email = prompt_with_default("Email", "unknown@example.com");

    p.status = "Active";
    PATRONS_MEM.push_back(p);
    IDX_PATRON_BY_ID[p.patronId] = PATRONS_MEM.size() - 1;
    patrons.append(p);

    cout << "** Added Patron: " << p.patronId << " **\n";
}

static void op_list_patrons() {
    cout << "Patrons (" << PATRONS_MEM.size() << "):\n";
    for (const auto &p : PATRONS_MEM) {
        cout << p.patronId << " | " << p.name << " | " << p.type << " | " << p.status << "\n";
    }
}

static void op_checkout() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string pid, bc;

    cout << "Patron ID: " << flush;
    getline(cin, pid);
    auto P = getPatron(pid);
    if (!P) {
        cout << "Patron not found.\n";
        return;
    }
    if (P->status != "Active") {
        cout << "Patron not active.\n";
        return;
    }

    cout << "Copy Barcode: " << flush;
    getline(cin, bc);
    auto itC = IDX_COPY_BY_BAR.find(bc);
    if (itC == IDX_COPY_BY_BAR.end()) {
        cout << "Copy not found.\n";
        return;
    }

    Copy &C = COPIES_MEM[itC->second];
    if (C.status != "Available") {
        cout << "Copy not available (status=" << C.status << ").\n";
        return;
    }

    auto I = getItem(C.itemId);
    if (!I) {
        cout << "Linked Item missing.\n";
        return;
    }

    int lend = (!C.lendable.empty() ? stoi(C.lendable) : 1);
    if (!lend) {
        cout << "This copy is not lendable (Reference).\n";
        return;
    }

    auto actives = getActiveLoansByPatron(pid);
    auto pol = POLICY.count(P->type) ? POLICY[P->type] : POLICY["Adult"];
    if (static_cast<int>(actives.size()) >= pol.maxLoans) {
        cout << "Loan limit reached for this patron type.\n";
        return;
    }

    int adj  = FORMAT_LEND_DAYS.count(I->format) ? FORMAT_LEND_DAYS[I->format] : 0;
    int days = max(1, pol.loanDays + adj);

    Loan L;
    L.loanId = util::make_id("LN-");
    L.barcode = bc;
    L.patronId = pid;
    L.issueDate = util::today();
    L.dueDate = util::add_days(L.issueDate, days);
    L.returnDate = "";
    L.renewals = "0";

    LOANS_MEM.push_back(L);
    loans.append(L);

    C.status = "OnLoan";
    copies.overwriteAll(COPIES_MEM);

    cout << "Checked out. Due on: " << L.dueDate << " (" << days << " days)\n";
}

static void op_return() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string bc;

    cout << "Copy Barcode (return): " << flush;
    getline(cin, bc);

    bool found = false;
    for (auto &l : LOANS_MEM) {
        if (l.barcode == bc && l.returnDate.empty()) {
            found = true;
            string td = util::today();
            int late  = max(0, util::days_between(l.dueDate, td));
            auto P    = getPatron(l.patronId);
            auto pol  = POLICY.count(P ? P->type : "Adult") ? POLICY[P->type] : POLICY["Adult"];
            int fine  = late * pol.finePerDay;
            l.returnDate = td;
            cout << "Returned. Late by " << late << " day(s). Fine: Rs. " << fine << "\n";
            break;
        }
    }

    if (!found) {
        cout << "Active loan not found for this barcode.\n";
        return;
    }

    loans.overwriteAll(LOANS_MEM);

    auto itC = IDX_COPY_BY_BAR.find(bc);
    if (itC != IDX_COPY_BY_BAR.end()) {
        COPIES_MEM[itC->second].status = "Available";
        copies.overwriteAll(COPIES_MEM);
    }

    auto itC2 = IDX_COPY_BY_BAR.find(bc);
    if (itC2 == IDX_COPY_BY_BAR.end()) {
        return;
    }

    string itemId = COPIES_MEM[itC2->second].itemId;
    auto queue = getHoldsForItem(itemId);
    if (!queue.empty()) {
        for (auto &h : HOLDS_MEM) {
            if (h.holdId == queue.front().holdId) {
                h.status   = "Ready";
                h.expiresOn = util::add_days(util::today(), 3);
                break;
            }
        }
        holds.overwriteAll(HOLDS_MEM);
        cout << "Hold ready for patron: " << queue.front().patronId
             << " (expires " << util::add_days(util::today(), 3) << ")\n";
    }
}

static void op_renew() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string bc;

    cout << "Copy Barcode (renew): " << flush;
    getline(cin, bc);

    bool ok = false;
    for (auto &l : LOANS_MEM) {
        if (l.barcode == bc && l.returnDate.empty()) {
            auto P = getPatron(l.patronId);
            auto itC = IDX_COPY_BY_BAR.find(bc);
            if (!P || itC == IDX_COPY_BY_BAR.end()) {
                cout << "Data missing.\n";
                return;
            }

            Copy &C = COPIES_MEM[itC->second];
            auto I = getItem(C.itemId);
            if (!I) {
                cout << "Data missing.\n";
                return;
            }

            auto waiting = getHoldsForItem(I->itemId);
            if (!waiting.empty()) {
                cout << "Cannot renew: holds exist for this title.\n";
                return;
            }

            auto pol = POLICY.count(P->type) ? POLICY[P->type] : POLICY["Adult"];
            int used = stoi(l.renewals);
            if (used >= pol.maxRenew) {
                cout << "No renewals left.\n";
                return;
            }

            int adj  = FORMAT_LEND_DAYS.count(I->format) ? FORMAT_LEND_DAYS[I->format] : 0;
            int days = max(1, pol.loanDays + adj);

            l.dueDate   = util::add_days(l.dueDate, days);
            l.renewals  = to_string(used + 1);
            ok = true;

            cout << "Renewed. New due date: " << l.dueDate << "\n";
            break;
        }
    }

    if (!ok) {
        cout << "Active loan not found.\n";
        return;
    }

    loans.overwriteAll(LOANS_MEM);
}

static void op_place_hold() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string pid, itemId;

    cout << "Patron ID: " << flush;
    getline(cin, pid);
    if (!getPatron(pid)) {
        cout << "Patron not found.\n";
        return;
    }

    cout << "Item ID (title-level): " << flush;
    getline(cin, itemId);
    if (!getItem(itemId)) {
        cout << "Item not found.\n";
        return;
    }

    const vector<string> branches = {
        "Main Library", "Central Library", "Community Branch", "Children's Library", "Research Library"
    };
    string branch = prompt_choice("Pickup Branch", branches, /*defaultIndex=*/0);

    int pos = 1;
    for (const auto &h : HOLDS_MEM) {
        if (h.itemId == itemId && h.status == "Waiting") {
            pos = max(pos, stoi(h.queuePos) + 1);
        }
    }

    Hold h;
    h.holdId = util::make_id("HD-");
    h.patronId = pid;
    h.itemId = itemId;
    h.pickupBranch = branch;
    h.status = "Waiting";
    h.createdOn = util::today();
    h.expiresOn = "";
    h.queuePos = to_string(pos);

    HOLDS_MEM.push_back(h);
    holds.append(h);

    cout << "** Hold placed. Position in queue: " << pos << " **\n";
}

static void op_overdue_report() {
    string td = util::today();
    cout << "Overdue Loans as of " << td << "\n";
    int count = 0;

    for (const auto &l : LOANS_MEM) {
        if (l.returnDate.empty() && util::days_between(l.dueDate, td) > 0) {
            auto P = getPatron(l.patronId);
            auto itC = IDX_COPY_BY_BAR.find(l.barcode);
            string title = "?";

            if (itC != IDX_COPY_BY_BAR.end()) {
                auto I = getItem(COPIES_MEM[itC->second].itemId);
                if (I) {
                    title = I->title;
                }
            }

            int late = util::days_between(l.dueDate, td);
            auto pol = POLICY.count(P ? P->type : "Adult") ? POLICY[P->type] : POLICY["Adult"];
            int fine = late * pol.finePerDay;

            cout << "Loan " << l.loanId << " | " << (P ? P->name : "?")
                 << " | " << title << " | Due " << l.dueDate
                 << " | Late " << late << "d | Fine Rs. " << fine << "\n";
            ++count;
        }
    }

    if (count == 0) {
        cout << "None.\n";
    }
}

// ---------- Menu ----------
static void show_menu() {
    cout << "\n=== Open-Library CLI ===\n";
    cout << "1. Add Item (title)\n";
    cout << "2. List Items\n";
    cout << "3. Add Copy (barcode)\n";
    cout << "4. List Copies\n";
    cout << "5. Add Patron\n";
    cout << "6. List Patrons\n";
    cout << "7. Checkout (Issue)\n";
    cout << "8. Return (Check-in)\n";
    cout << "9. Renew\n";
    cout << "10. Place Hold\n";
    cout << "11. Overdue Report\n";
    cout << "0. Exit\n> " << flush; // instant prompt
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Load once into memory (fast!)
    ITEMS_MEM = items.loadAll();
    COPIES_MEM = copies.loadAll();
    PATRONS_MEM = patrons.loadAll();
    LOANS_MEM = loans.loadAll();
    HOLDS_MEM = holds.loadAll();
    rebuild_indexes();

    while (true) {
        show_menu();
        int ch;
        if (!(cin >> ch)) break;

        switch (ch) {
            case 1:
                op_add_item();
                rebuild_indexes();
                break;
            case 2:
                op_list_items();
                break;
            case 3:
                op_add_copy();
                rebuild_indexes();
                break;
            case 4:
                op_list_copies();
                break;
            case 5:
                op_add_patron();
                rebuild_indexes();
                break;
            case 6:
                op_list_patrons();
                break;
            case 7:
                op_checkout();
                break;
            case 8:
                op_return();
                break;
            case 9:
                op_renew();
                break;
            case 10:
                op_place_hold();
                break;
            case 11:
                op_overdue_report();
                break;
            case 0:
                cout << "Bye!\n";
                return 0;
            default:
                cout << "Invalid choice.\n";
                break;
        }
    }

    return 0;
}