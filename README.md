# 📚 Library Management System (C++)

A command-line **Library Management System** written in **C++17**, designed to automate essential library operations such as **cataloging books, managing patrons, issuing and returning items, tracking holds, and generating overdue reports**.  
The system stores persistent data in **CSV files** (`items.csv`, `copies.csv`, `patrons.csv`, etc.) for easy access, backup, and analysis.

---

## 🧩 Features

- 🏷️ **Add New Items**
  - Register books, magazines, DVDs, and other materials
  - Store metadata such as Title, Author(s), ISBN, Language, and Format

- 📦 **Add Copies**
  - Create individual physical copies of an item with unique barcodes
  - Record location, condition, price, and lendability

- 👥 **Manage Patrons**
  - Maintain user profiles for Adults, Students, Seniors, Staff, etc.
  - Each patron type has its own **borrowing policies** (limits, durations, fines)

- 📖 **Circulation Management**
  - Issue (Checkout) items to patrons
  - Return (Check-in) items with automatic fine calculation
  - Renew issued items if allowed

- ⏳ **Hold & Reservation System**
  - Place holds on checked-out items
  - Queue management with priority and expiry system

- ⚠️ **Overdue Tracking**
  - Generate overdue loan reports with calculated fines

- 💾 **Persistent CSV Storage**
  - All records are saved automatically across multiple CSV files
  - Headers are auto-created if missing

---

## 🗂️ File Structure
```
library-management-system/
│
├── lms.cpp           # Main C++ source code (core logic)
├── items.csv         # Master list of all catalogued items
├── copies.csv        # Individual copies of each item
├── patrons.csv       # Registered library members
├── loans.csv         # Issued books (active + returned)
├── holds.csv         # Holds/Reservations for unavailable items
└── README.md         # Documentation (overview, usage, setup)
```
---

## ⚙️ How to Compile & Run

### 🧱 Compile
```bash
g++ -std=c++17 -O2 -o lms lms.cpp
```
---

### ▶️ Run
```bash
./lms
```
or on Windows:
```bash
lms.exe
```
---

## 🧭 Main Menu
```text
=== Open-Library CLI ===
1. Add Item (title)
2. List Items
3. Add Copy (barcode)
4. List Copies
5. Add Patron
6. List Patrons
7. Checkout (Issue)
8. Return (Check-in)
9. Renew
10. Place Hold
11. Overdue Report
0. Exit
```
---

## 📜 Data Files & Format

| File | Purpose | Key Fields |
|------|----------|------------|
| `items.csv` | Catalog of titles | `itemId,title,authors,isbn,language,format,subjects,status` |
| `copies.csv` | Physical copies | `barcode,itemId,branch,shelf,condition,price,acquiredOn,lendable,status` |
| `patrons.csv` | Library members | `patronId,name,type,phone,email,status` |
| `loans.csv` | Issued items | `loanId,barcode,patronId,issueDate,dueDate,returnDate,renewals` |
| `holds.csv` | Reservations | `holdId,patronId,itemId,pickupBranch,status,createdOn,expiresOn,queuePos` |

---

## 📊 Example Workflows

### ➕ Add New Book & Copy
```
Title: Data Structures in C++
Authors: Mark Weiss
Format: Book
** Added Item with ID: IT-1739816712193-1 **
...
** Added Copy with Barcode: BC-1739816712210-3 **
```

### 🔄 Checkout / Return
```
Patron ID: PT-1739816712201-2
Copy Barcode: BC-1739816712210-3
Checked out. Due on: 2025-11-05 (21 days)

Returned. Late by 2 day(s). Fine: Rs. 6
```

### 📅 Overdue Report
```
Loan LN-1739816713001 | John Doe | Data Structures in C++ | Due 2025-10-10 | Late 5d | Fine Rs. 15
```

---

## 🧠 Implementation Details
- Uses **OOP concepts**: Classes, Templates, Namespaces, and STL Containers
- Data persistence through **File Repositories (FileRepo<T>)**
- Auto ID generation for items, patrons, and loans using timestamps
- Supports adjustable **borrowing policies** based on patron type
- Automatically manages **hold queues** when items are returned
- Modular and maintainable structure for future expansion

---

## 🧑‍💻 Technologies Used
- **Language:** C++17  
- **Compiler:** GNU g++  
- **Libraries:** `<bits/stdc++.h>`, `<chrono>`, `<atomic>`, `<ctime>`  
- **Data Format:** CSV (Comma-Separated Values)  
- **Concepts Used:** File Handling, Templates, Namespaces, STL, Maps, Vectors, Optionals  

---

## 🚀 Future Enhancements
- Add **update/edit functionality** for items and patrons  
- Implement **authentication system (Admin login)**  
- Add **GUI or Web Interface** (using Qt / Flask / Node.js)  
- Integrate **SQL database backend** for scalability  
- Add **email/SMS notifications** for holds and overdue items  
- Generate **visual statistics and reports**

---

## 🏁 Author
- **Gayatri Shelar**  
- B.Sc. Information Technology (2022–2026)  
- Narsee Monjee College of Commerce and Economics, Mumbai  
