// CS212 - Hospital Medical Records Retrieval Desk
// LINKED LIST PART ONLY - everything in ONE file (compile and run this file only)
//
//   g++ -std=c++11 -o listtest LinkedList_All_In_One.cpp
//
// Sections: 1) shared data + input helpers  2) FileList (doubly linked list)
//           3) test program with menu
// All data is fake.

#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <cctype>
using namespace std;

// =====================================================================
// 1) SHARED DATA + SAFE INPUT HELPERS
// =====================================================================
// One medical file in the archive (fake data only, no medical content)
struct MedicalFile {
    int fileId;            // unique key
    string patientName;
    string department;
    string shelf;
    bool available;        // true = on the shelf, false = borrowed
};

// Read an integer safely: keeps asking until the input is a valid number
inline int readInt(const string& msg) {
    int x;
    cout << msg;
    while (!(cin >> x)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid number, try again: ";
    }
    return x;
}

// Read a full line of text (names can contain spaces)
inline string readText(const string& msg) {
    string s;
    cout << msg;
    getline(cin >> ws, s);
    return s;
}

// =====================================================================
// 2) FILELIST: doubly linked list that holds the file records
// =====================================================================
// ---- Small singly linked list inside every file: who borrowed it ----
struct LoanRecord {
    string requestedBy;
    LoanRecord* next;
};

// ---- Node of the doubly linked list (prev + next) ----
struct FileNode {
    MedicalFile data;
    LoanRecord* history;     // newest borrower first
    int pendingRequests;     // how many requests for this file wait in the Queue
    int timesBorrowed;       // used by the statistics
    FileNode* prev;
    FileNode* next;
};

inline void printFileHeader() {
    cout << left << setw(8) << "ID" << setw(18) << "Patient" << setw(14) << "Department"
        << setw(8) << "Shelf" << setw(11) << "Status" << "Pending\n";
}

inline void printFileRow(const FileNode* n) {
    cout << left << setw(8) << n->data.fileId << setw(18) << n->data.patientName
        << setw(14) << n->data.department << setw(8) << n->data.shelf
        << setw(11) << (n->data.available ? "Available" : "Borrowed")
        << n->pendingRequests << "\n";
}

class FileList {
private:
    FileNode* head;
    FileNode* tail;
    int count;

    FileNode* makeNode(const MedicalFile& f) {
        FileNode* n = new FileNode;
        n->data = f;
        n->history = NULL;
        n->pendingRequests = 0;
        n->timesBorrowed = 0;
        n->prev = NULL;
        n->next = NULL;
        return n;
    }

    static string lower(string s) {
        for (size_t i = 0; i < s.size(); i++)
            s[i] = (char)tolower((unsigned char)s[i]);
        return s;
    }

public:
    FileList() : head(NULL), tail(NULL), count(0) {}
    ~FileList() { while (head != NULL) removeNode(head); }
    FileList(const FileList&) = delete;
    FileList& operator=(const FileList&) = delete;

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
    FileNode* getHead() const { return head; }
    FileNode* getTail() const { return tail; }

    // NOTE: duplicate IDs are checked by the caller using the BST (O(log n))

    // O(1)
    FileNode* insertAtBegin(const MedicalFile& f) {
        FileNode* n = makeNode(f);
        if (head == NULL) { head = n; tail = n; }
        else { n->next = head; head->prev = n; head = n; }
        count++;
        return n;
    }

    // O(1) thanks to the tail pointer
    FileNode* insertAtEnd(const MedicalFile& f) {
        FileNode* n = makeNode(f);
        if (tail == NULL) { head = n; tail = n; }
        else { tail->next = n; n->prev = tail; tail = n; }
        count++;
        return n;
    }

    // O(1): p must be a node that is already in the list
    FileNode* insertAfter(FileNode* p, const MedicalFile& f) {
        FileNode* n = makeNode(f);
        n->prev = p;
        n->next = p->next;
        if (p->next != NULL) p->next->prev = n; else tail = n;
        p->next = n;
        count++;
        return n;
    }

    // O(1): unlink the node (begin / middle / end / only node) and free it
    void removeNode(FileNode* n) {
        if (n->prev != NULL) n->prev->next = n->next; else head = n->next;
        if (n->next != NULL) n->next->prev = n->prev; else tail = n->prev;
        while (n->history != NULL) {
            LoanRecord* t = n->history;
            n->history = t->next;
            delete t;
        }
        delete n;
        count--;
    }

    // O(n) linear search by key
    FileNode* search(int id) const {
        for (FileNode* t = head; t != NULL; t = t->next)
            if (t->data.fileId == id) return t;
        return NULL;
    }

    // O(n) linear search by part of the patient name (case-insensitive)
    int searchByName(const string& part) const {
        string key = lower(part);
        int found = 0;
        for (FileNode* t = head; t != NULL; t = t->next) {
            if (lower(t->data.patientName).find(key) != string::npos) {
                if (found == 0) printFileHeader();
                printFileRow(t);
                found++;
            }
        }
        return found;
    }

    // O(1): the caller has already checked that the file is available
    void borrow(FileNode* n, const string& by) {
        n->data.available = false;
        n->history = new LoanRecord{ by, n->history };
        n->timesBorrowed++;
    }

    void displayForward() const {
        if (isEmpty()) { cout << "Archive is empty.\n"; return; }
        printFileHeader();
        for (FileNode* t = head; t != NULL; t = t->next) printFileRow(t);
        cout << "Total files: " << count << "\n";
    }

    void displayBackward() const {
        if (isEmpty()) { cout << "Archive is empty.\n"; return; }
        printFileHeader();
        for (FileNode* t = tail; t != NULL; t = t->prev) printFileRow(t);
    }

    void printHistory(const FileNode* n) const {
        if (n->history == NULL) { cout << "No loan history for file " << n->data.fileId << ".\n"; return; }
        cout << "Loan history of file " << n->data.fileId << " (newest first):\n";
        for (const LoanRecord* l = n->history; l != NULL; l = l->next)
            cout << " - " << l->requestedBy << "\n";
    }

    // Shows only the files that are currently borrowed; returns how many
    int displayBorrowed() const {
        int c = 0;
        for (FileNode* t = head; t != NULL; t = t->next) {
            if (!t->data.available) {
                if (c == 0) printFileHeader();
                printFileRow(t);
                c++;
            }
        }
        return c;
    }

    int borrowedCount() const {
        int c = 0;
        for (FileNode* t = head; t != NULL; t = t->next)
            if (!t->data.available) c++;
        return c;
    }

    FileNode* mostBorrowed() const {
        FileNode* best = NULL;
        for (FileNode* t = head; t != NULL; t = t->next)
            if (t->timesBorrowed > 0 && (best == NULL || t->timesBorrowed > best->timesBorrowed))
                best = t;
        return best;
    }

    // Sorting algorithm (R6): insertion sort by file ID, O(n^2), stable.
    // Nodes are RE-LINKED, never copied, so every node keeps its address
    // and the BST pointers stay valid.
    void sortList() {
        if (head == NULL || head->next == NULL) return;
        FileNode* sHead = NULL;
        FileNode* sTail = NULL;
        FileNode* cur = head;
        while (cur != NULL) {
            FileNode* nxt = cur->next;
            cur->prev = NULL;
            cur->next = NULL;
            if (sHead == NULL) {
                sHead = cur; sTail = cur;
            }
            else if (cur->data.fileId < sHead->data.fileId) {
                cur->next = sHead; sHead->prev = cur; sHead = cur;
            }
            else {
                FileNode* p = sHead;
                while (p->next != NULL && p->next->data.fileId < cur->data.fileId)
                    p = p->next;
                cur->next = p->next;
                cur->prev = p;
                if (p->next != NULL) p->next->prev = cur; else sTail = cur;
                p->next = cur;
            }
            cur = nxt;
        }
        head = sHead;
        tail = sTail;
    }
};

// =====================================================================
// 3) TEST PROGRAM (menu)
// =====================================================================
// CS212 - Linked List part only (file storage records)
// Test program: no BST / Queue / Stack here, so duplicate IDs are checked with
// the list itself (O(n)). In the full project the BST does this check.
// All data is fake.


FileList archive;

// Delete only if the file exists, is on the shelf, and has no waiting request
void tryDelete(FileNode* n) {
    if (n == NULL) { cout << "File not found.\n"; return; }
    if (!n->data.available) {
        cout << "Cannot delete: file is borrowed by " << n->history->requestedBy << ".\n";
        return;
    }
    if (n->pendingRequests > 0) {
        cout << "Cannot delete: " << n->pendingRequests << " request(s) waiting.\n";
        return;
    }
    int id = n->data.fileId;
    archive.removeNode(n);
    cout << "File " << id << " deleted.\n";
}

void addFile() {
    cout << "1) At end  2) At beginning  3) After a file\n";
    int w = readInt("Where? ");
    if (w < 1 || w > 3) { cout << "Invalid choice.\n"; return; }

    FileNode* after = NULL;
    if (w == 3) {
        int aid = readInt("Insert after file ID: ");
        after = archive.search(aid);
        if (after == NULL) { cout << "File " << aid << " not found.\n"; return; }
    }
    int id = readInt("New file ID (positive number): ");
    if (id <= 0) { cout << "ID must be a positive number.\n"; return; }
    if (archive.search(id) != NULL) { cout << "Duplicate ID: file " << id << " already exists.\n"; return; }

    MedicalFile f;
    f.fileId = id;
    f.patientName = readText("Patient name: ");
    f.department = readText("Department: ");
    f.shelf = readText("Shelf: ");
    f.available = true;

    if (w == 1) archive.insertAtEnd(f);
    else if (w == 2) archive.insertAtBegin(f);
    else archive.insertAfter(after, f);
    cout << "File " << id << " added.\n";
}

void deleteFile() {
    if (archive.isEmpty()) { cout << "Archive is empty.\n"; return; }
    cout << "1) From beginning  2) From end  3) By ID\n";
    int w = readInt("Which? ");
    if (w == 1) tryDelete(archive.getHead());
    else if (w == 2) tryDelete(archive.getTail());
    else if (w == 3) tryDelete(archive.search(readInt("File ID: ")));
    else cout << "Invalid choice.\n";
}

void searchById() {
    FileNode* n = archive.search(readInt("File ID: "));
    if (n == NULL) { cout << "Element is not present in the list.\n"; return; }
    cout << "Element is found.\n";
    printFileHeader();
    printFileRow(n);
}

void searchByName() {
    string part = readText("Part of patient name: ");
    if (archive.searchByName(part) == 0) cout << "No file matches \"" << part << "\".\n";
}

void showFiles() {
    int w = readInt("1) Forward  2) Backward: ");
    if (w == 1) archive.displayForward();
    else if (w == 2) archive.displayBackward();
    else cout << "Invalid choice.\n";
}

void showBorrowed() {
    if (archive.displayBorrowed() == 0) cout << "No borrowed files.\n";
}

void sortFiles() {
    if (archive.isEmpty()) { cout << "Archive is empty.\n"; return; }
    archive.sortList();
    cout << "Files sorted by ID (insertion sort).\n";
    archive.displayForward();
}

void borrowFile() {
    int id = readInt("File ID: ");
    FileNode* n = archive.search(id);
    if (n == NULL) { cout << "File not found.\n"; return; }
    if (!n->data.available) {
        cout << "Already borrowed by " << n->history->requestedBy << ".\n";
        return;
    }
    string by = readText("Requested by: ");
    archive.borrow(n, by);
    cout << "File " << id << " given to " << by << ".\n";
}

void returnFile() {
    int id = readInt("File ID: ");
    FileNode* n = archive.search(id);
    if (n == NULL) { cout << "File not found.\n"; return; }
    if (n->data.available) { cout << "File is already in the archive.\n"; return; }
    n->data.available = true;
    cout << "File " << id << " returned by " << n->history->requestedBy << ".\n";
}

void showHistory() {
    FileNode* n = archive.search(readInt("File ID: "));
    if (n == NULL) { cout << "File not found.\n"; return; }
    archive.printHistory(n);
}

void moveShelf() {
    FileNode* n = archive.search(readInt("File ID: "));
    if (n == NULL) { cout << "File not found.\n"; return; }
    string old = n->data.shelf;
    n->data.shelf = readText("New shelf: ");
    cout << "File " << n->data.fileId << " moved from " << old << " to " << n->data.shelf << ".\n";
}

// Only for testing: in the full project the Queue changes this number
void fakePending() {
    FileNode* n = archive.search(readInt("File ID: "));
    if (n == NULL) { cout << "File not found.\n"; return; }
    int w = readInt("1) Add a waiting request  2) Remove one: ");
    if (w == 1) n->pendingRequests++;
    else if (w == 2 && n->pendingRequests > 0) n->pendingRequests--;
    else { cout << "Nothing changed.\n"; return; }
    cout << "Pending requests for file " << n->data.fileId << ": " << n->pendingRequests << "\n";
}

void showStats() {
    cout << "Total files    : " << archive.size() << "\n"
        << "Borrowed files : " << archive.borrowedCount() << "\n";
    FileNode* m = archive.mostBorrowed();
    if (m == NULL) cout << "Most borrowed  : (none yet)\n";
    else cout << "Most borrowed  : file " << m->data.fileId << " (" << m->timesBorrowed << " times)\n";
}

void loadSample() {
    struct Row { int id; const char* name; const char* dept; const char* shelf; };
    Row rows[] = {
        { 205, "Patient B", "Cardiology", "S2" },{ 101, "Patient A", "Orthopedics", "S1" },
        { 310, "Patient C", "Eye", "S3" },{ 150, "Patient D", "Neurology", "S4" },
        { 400, "Patient E", "ENT", "S5" }
    };
    int added = 0;
    for (int i = 0; i < 5; i++) {
        if (archive.search(rows[i].id) != NULL) continue;
        MedicalFile f = { rows[i].id, rows[i].name, rows[i].dept, rows[i].shelf, true };
        archive.insertAtEnd(f);
        added++;
    }
    cout << added << " sample file(s) loaded (fake data).\n";
}

void showMenu() {
    cout << "\n===== Linked List Test: Medical Files Archive =====\n"
        << " 1) Add a file                 8) Borrow a file\n"
        << " 2) Delete a file              9) Return a file\n"
        << " 3) Search by ID              10) Loan history of a file\n"
        << " 4) Search by patient name    11) Move file to another shelf\n"
        << " 5) Display all files         12) Fake a waiting request (test)\n"
        << " 6) Display borrowed only     13) Statistics\n"
        << " 7) Sort files by ID          14) Load sample data\n"
        << " 0) Exit\n";
}


int main() {

    // Example 1: Load sample data
    cout << "\n--- Example 1: Load Sample Data ---\n";
    loadSample();

    // Example 2: Display all files
    cout << "\n--- Example 2: Display All Files ---\n";
    archive.displayForward();

    // Example 3: Search for a file by ID
    cout << "\n--- Example 3: Search By ID ---\n";
    FileNode* n = archive.search(205);

    if (n != NULL)
        printFileRow(n);
    else
        cout << "File not found\n";

    // Example 4: Borrow a file
    cout << "\n--- Example 4: Borrow File ---\n";
    FileNode* b = archive.search(101);

    if (b != NULL && b->data.available) {
        archive.borrow(b, "Ahmed");
        cout << "File borrowed successfully\n";
    }

    // Example 5: Display borrowed files
    cout << "\n--- Example 5: Display Borrowed Files ---\n";
    archive.displayBorrowed();

    // Example 6: Display loan history
    cout << "\n--- Example 6: Loan History ---\n";
    archive.printHistory(b);

    // Example 7: Return a file
    cout << "\n--- Example 7: Return File ---\n";

    if (b != NULL && !b->data.available) {
        b->data.available = true;
        cout << "File returned successfully\n";
    }

    // Example 8: Sort files
    cout << "\n--- Example 8: Sort Files ---\n";
    archive.sortList();
    archive.displayForward();

    // Example 9: Statistics
    cout << "\n--- Example 9: Statistics ---\n";
    showStats();

    // Original Menu
    int ch;

    do {
        showMenu();
        ch = readInt("Enter choice: ");

        switch (ch) {
        case 1:  addFile(); break;
        case 2:  deleteFile(); break;
        case 3:  searchById(); break;
        case 4:  searchByName(); break;
        case 5:  showFiles(); break;
        case 6:  showBorrowed(); break;
        case 7:  sortFiles(); break;
        case 8:  borrowFile(); break;
        case 9:  returnFile(); break;
        case 10: showHistory(); break;
        case 11: moveShelf(); break;
        case 12: fakePending(); break;
        case 13: showStats(); break;
        case 14: loadSample(); break;
        case 0:  cout << "Goodbye.\n"; break;
        default: cout << "Invalid choice.\n";
        }

    } while (ch != 0);

    return 0;
}