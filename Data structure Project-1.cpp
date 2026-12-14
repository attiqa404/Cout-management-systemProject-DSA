#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cctype>
#include <sstream>
#include <queue>
#include <unordered_set>
#include <cstdlib>
#include <iomanip>
#include <initializer_list>

using namespace std;

const int HEARING_MAX = 1000;
const int RESOURCE_MAX = 50;

//==============COMMON SCREEN FUNCTIONS======================


// Prints a centered title to identify the current screen.
void showHeader(const string &title) {
    cout << "\n";
    cout << "============================================================\n";

    int padding = (60 - (int)title.length()) / 2;
    cout << string(max(0, padding), ' ') << title << "\n";

    cout << "============================================================\n\n";
}

// Clears the terminal using the command supported by the current operating system.
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Waits for Enter so the user can read the current screen before continuing.
void pauseScreen() {
    cout << "\n\nPress Enter to continue...";
    cin.get();
}

// Converts every character to lowercase for case-insensitive comparisons.
string lower(string s) {
    for (auto &ch : s)
        // tolower converts one character; the unsigned-char cast makes the call safe for all char values.
        ch = (char)tolower((unsigned char)ch);

    return s;
}

// Removes leading and trailing spaces and common whitespace characters.
string trim(const string &s) {
    // find_first_not_of returns the first index that is not a space, tab, carriage return, or newline.
    size_t a = s.find_first_not_of(" \t\r\n");

    // string::npos means no matching character was found, so the input is entirely whitespace.
    if (a == string::npos)
        return "";

    // find_last_not_of locates the final character that is not whitespace.
    size_t b = s.find_last_not_of(" \t\r\n");

    // substr(start, length) keeps the text between the first and last non-whitespace characters.
    return s.substr(a, b - a + 1);
}

string nowStr() {
    time_t now = time(nullptr);
    // localtime converts the timestamp into calendar fields using the computer's local time zone.
    tm *localTime = localtime(&now);

    stringstream ss;
    // put_time applies the requested year-month-day and 24-hour time layout to the stream.
    ss << put_time(localTime, "%Y-%m-%d %H:%M");

    return ss.str();
}

// Displays a prompt and reads one complete line of user input.
string readLine(string text) {
    string s;

    cout << text;

    if (!getline(cin, s))
        exit(0);

    return trim(s);
}

// Repeats the prompt until the user enters non-empty text.
string readText(string text) {
    while (true) {
        string s = readLine(text);

        if (!s.empty())
            return s;

        cout << "Invalid input. This cannot be empty.\n";
    }
}

// Validates numeric input and accepts only values within the requested range.
int readInt(string text, int low, int high) {
    while (true) {
        string s = readLine(text);

        bool ok = !s.empty() && s.size() <= 6;

        for (char ch : s) {
            if (!isdigit((unsigned char)ch))
                ok = false;
        }

        if (ok) {
            int x = stoi(s);

            if (x >= low && x <= high)
                return x;
        }

        cout << "Invalid input. Enter a number from "
             << low << " to " << high << ".\n";
    }
}

// Validates numeric input and accepts only values within the requested range.
int readInt(string text) {
    return readInt(text, 1, 999999);
}

//==============================================
//          MODULE 1: CASE RECORD MANAGEMENT
//==============================================

// Stores the identifying details, current status, parties, and change history for one case.
struct Case {
    int id;
    string title;
    string type;
    string filingDate;
    string status;
    vector<string> parties;
    vector<string> history;
};

//===================================================
//                  AVL TREE
//===================================================

// Represents one AVL-tree node containing a case, child links, and its height.
struct Node {
    Case c;
    Node *l;
    Node *r;
    int h;

    Node(const Case &cs)
        : c(cs), l(nullptr), r(nullptr), h(1) {}
};

// Stores case records by ID in a self-balancing AVL binary search tree.
class AVLTree {

    Node *root = nullptr;
    int size_ = 0;

// Returns a node height, treating a null child as height zero.
    static int ht(Node *n) {
        return n ? n->h : 0;
    }

// Recalculates a node height from the heights of its two children.
    static void upd(Node *n) {
        if (n)
            n->h = 1 + max(ht(n->l), ht(n->r));
    }

    static Node *rotR(Node *y) {
        Node *x = y->l;

        y->l = x->r;
        x->r = y;

        upd(y);
        upd(x);

        return x;
    }

    static Node *rotL(Node *x) {
        Node *y = x->r;

        x->r = y->l;
        y->l = x;

        upd(x);
        upd(y);

        return y;
    }

    static Node *balance(Node *n) {
        if (!n)
            return nullptr;

        upd(n);

        // A positive factor means left-heavy; a negative factor means right-heavy.
        int b = ht(n->l) - ht(n->r);

        if (b > 1) {
            if (ht(n->l->l) < ht(n->l->r))
                n->l = rotL(n->l);

            return rotR(n);
        }

        if (b < -1) {
            if (ht(n->r->r) < ht(n->r->l))
                n->r = rotR(n->r);

            return rotL(n);
        }

        return n;
    }

    Node *insert(Node *n, const Case &c, bool &ok) {
        if (!n) {
            ok = true;
            return new Node(c);
        }

        if (c.id < n->c.id)
            n->l = insert(n->l, c, ok);

        else if (c.id > n->c.id)
            n->r = insert(n->r, c, ok);

        else {
            ok = false;
            return n;
        }

        return balance(n);
    }

    Node *remove(Node *n, int id, bool &ok) {
        if (!n)
            return nullptr;

        if (id < n->c.id)
            n->l = remove(n->l, id, ok);

        else if (id > n->c.id)
            n->r = remove(n->r, id, ok);

        else {
            ok = true;

            if (!n->l || !n->r) {
                Node *child = n->l ? n->l : n->r;
                delete n;
                return child;
            }

            Node *s = n->r;

            while (s->l)
                s = s->l;

            n->c = s->c;

            bool dummy = false;
            n->r = remove(n->r, s->c.id, dummy);
        }

        return balance(n);
    }

// Collects cases in ascending ID order using an inorder tree traversal.
    void inorder(Node *n, vector<Case *> &out) {
        if (!n)
            return;

        inorder(n->l, out);
        out.push_back(&n->c);
        inorder(n->r, out);
    }

// Deletes every node in the tree to release dynamically allocated memory.
    void clear(Node *n) {
        if (!n)
            return;

        clear(n->l);
        clear(n->r);
        delete n;
    }

public:

    ~AVLTree() {
        clear(root);
    }

// Adds a hearing to the min-heap and restores its ordering.
    bool insert(const Case &c) {
        bool ok = false;
        root = insert(root, c, ok);

        if (ok)
            size_++;

        return ok;
    }

// Removes a case by ID and rebalances the affected AVL subtree.
    bool remove(int id) {
        bool ok = false;
        root = remove(root, id, ok);

        if (ok)
            size_--;

        return ok;
    }

    Case *find(int id) {
        Node *n = root;

        while (n) {
            if (id == n->c.id)
                return &n->c;

            n = id < n->c.id ? n->l : n->r;
        }

        return nullptr;
    }

// Returns pointers to all cases in ascending ID order.
    vector<Case *> all() {
        vector<Case *> v;
        inorder(root, v);
        return v;
    }

    int size() const {
        return size_;
    }
};

//===================================================
//                  CASE MANAGER
//===================================================

// Provides the case-record operations shared by the other project modules.
class CaseManager {

    AVLTree tree;

// Checks whether the supplied day, month, and year form a valid calendar date.
    static bool validDate(const string &d) {
        if (d.size() != 10 || d[4] != '-' || d[7] != '-')
            return false;

        for (int i : {0, 1, 2, 3, 5, 6, 8, 9}) {
            if (!isdigit((unsigned char)d[i]))
                return false;
        }

        int m = stoi(d.substr(5, 2));
        int dd = stoi(d.substr(8, 2));

        return m >= 1 && m <= 12 && dd >= 1 && dd <= 31;
    }

// Splits a comma-separated party list and trims whitespace from each name.
    static vector<string> splitParties(const string &s) {
        vector<string> out;
        stringstream ss(s);
        string p;

        while (getline(ss, p, ',')) {
            p = trim(p);

            if (!p.empty())
                out.push_back(p);
        }

        return out;
    }

// Combines party names into one comma-separated string for display.
    static string join(const vector<string> &v) {
        string s;

        for (size_t i = 0; i < v.size(); i++)
            s += (i ? ", " : "") + v[i];

        return s;
    }

// Reads and trims a line used by the case-management prompts.
    static string ask(const string &prompt) {
        cout << prompt;

        string s;
        getline(cin, s);

        return trim(s);
    }

// Converts input to a positive integer and rejects trailing non-numeric characters.
    static int askInt(const string &prompt) {
        while (true) {
            string s = ask(prompt);

            try {
                size_t pos;
                // stoi converts the leading digits; pos lets the code detect any unused trailing characters.
                int v = stoi(s, &pos);

                if (pos == s.size() && v > 0)
                    return v;

            } catch (...) {}

            cout << "Enter a positive whole number.\n";
        }
    }

// Repeats the date prompt until the entered date passes validation.
    static string askDate(const string &prompt) {
        while (true) {
            string s = ask(prompt);

            if (validDate(s))
                return s;

            cout << "Use format YYYY-MM-DD.\n";
        }
    }

// Shortens long table values so they fit within the selected column width.
    static string fitCell(string value, int width) {
        if ((int)value.length() > width)
            // Keep the first width-3 characters and add three dots to show that the value was shortened.
        return value.substr(0, width - 3) + "...";

        return value;
    }

// Displays case records in aligned columns, or reports when no cases exist.
    void printCaseTable(vector<Case *> cases) {
        if (cases.empty()) {
            cout << "\nNo cases available.\n";
            return;
        }

        const int W1 = 7;
        const int W2 = 28;
        const int W3 = 13;
        const int W4 = 14;
        const int W5 = 16;
        const int W6 = 25;

        string line =
            "+" + string(W1, '-') +
            "+" + string(W2, '-') +
            "+" + string(W3, '-') +
            "+" + string(W4, '-') +
            "+" + string(W5, '-') +
            "+" + string(W6, '-') + "+";

        cout << "\n" << line << "\n";

        cout << "|"
             << left << setw(W1) << "ID"
             << "|"
             << setw(W2) << "CASE TITLE"
             << "|"
             << setw(W3) << "TYPE"
             << "|"
             << setw(W4) << "FILING DATE"
             << "|"
             << setw(W5) << "STATUS"
             << "|"
             << setw(W6) << "PARTIES"
             << "|\n";

        cout << line << "\n";

        for (Case *c : cases) {
            cout << "|"
                 << setw(W1) << fitCell(to_string(c->id), W1)
                 << "|"
                 << setw(W2) << fitCell(c->title, W2)
                 << "|"
                 << setw(W3) << fitCell(c->type, W3)
                 << "|"
                 << setw(W4) << fitCell(c->filingDate, W4)
                 << "|"
                 << setw(W5) << fitCell(c->status, W5)
                 << "|"
                 << setw(W6) << fitCell(join(c->parties), W6)
                 << "|\n";
        }

        cout << line << "\n";
        cout << "\nTotal cases: " << cases.size() << "\n";
    }

    void seed(
        int id,
        const string &title,
        const string &type,
        const string &date,
        const string &status,
        const vector<string> &parties,
        const vector<string> &changes = {}
    ) {
        Case c;

        c.id = id;
        c.title = title;
        c.type = type;
        c.filingDate = date;
        c.status = status;
        c.parties = parties;

        c.history.push_back(
            date + " 09:00 - Case created with status '" + status + "'"
        );

        for (auto &h : changes)
            c.history.push_back(h);

        tree.insert(c);
    }

public:

// Loads the three demonstration cases used when the program starts.
    void loadSampleData() {
        seed(
            1,
            "State v. Ahmed Khan",
            "Criminal",
            "2026-02-10",
            "Open",
            {"State", "Ahmed Khan"}
        );

        seed(
            2,
            "Land Dispute - Plot 45",
            "Civil",
            "2026-01-15",
            "Open",
            {"Ali Hassan", "Sara Malik"}
        );

        seed(
            3,
            "Raza v. Raza (Custody)",
            "Family",
            "2025-11-20",
            "Pending",
            {"Amna Raza", "Bilal Raza"}
        );
    }

// Collects the details needed to create a new case record.
    Case readCase() {
        Case c;

        c.id = askInt("Case ID: ");
        c.title = ask("Title: ");
        c.type = ask("Type (Criminal, Civil, Family): ");
        c.filingDate = askDate("Filing date (YYYY-MM-DD): ");
        c.status = ask("Status (Open, Pending, Closed): ");
        c.parties = splitParties(
            ask("Parties involved (comma separated): ")
        );

        return c;
    }

// Adds a case after checking that its ID is not already in use.
    bool commitAdd(Case c) {
        if (tree.find(c.id))
            return false;

        c.history.push_back(
            nowStr() + " - Case created with status '" + c.status + "'"
        );

        return tree.insert(c);
    }

// Runs the user workflow for adding a case.
    void addCase() {
        showHeader("ADD NEW CASE");

        Case c = readCase();

        if (commitAdd(c))
            cout << "\nCase added successfully.\n";
        else
            cout << "\nA case with that ID already exists.\n";
    }

// Shows existing records and lets the user update selected case fields.
    void updateCase() {
        showHeader("UPDATE CASE");

        cout << "AVAILABLE CASE RECORDS\n";
        printCaseTable(tree.all());

        cout << "\n============================================================\n";
        cout << "              SELECT CASE TO UPDATE\n";
        cout << "============================================================\n";

        int id = askInt("Enter Case ID you want to update: ");
        Case *c = tree.find(id);

        if (!c) {
            cout << "\nCase ID not found.\n";
            return;
        }

        cout << "\nSelected Case: " << c->title << "\n";
        cout << "\nLeave a field blank to keep its current value.\n\n";

        string v;

        v = ask("Title [" + c->title + "]: ");

        if (!v.empty()) {
            c->history.push_back(nowStr() + " - Title changed");
            c->title = v;
        }

        v = ask("Type [" + c->type + "]: ");

        if (!v.empty()) {
            c->history.push_back(nowStr() + " - Type changed");
            c->type = v;
        }

        while (true) {
            v = ask("Filing date [" + c->filingDate + "]: ");

            if (v.empty())
                break;

            if (validDate(v)) {
                c->history.push_back(nowStr() + " - Filing date changed");
                c->filingDate = v;
                break;
            }

            cout << "Use format YYYY-MM-DD.\n";
        }

        v = ask("Status [" + c->status + "]: ");

        if (!v.empty()) {
            c->history.push_back(nowStr() + " - Status changed");
            c->status = v;
        }

        v = ask("Parties [" + join(c->parties) + "]: ");

        if (!v.empty()) {
            c->parties = splitParties(v);
            c->history.push_back(nowStr() + " - Parties updated");
        }

        cout << "\nCase updated successfully.\n";
    }

// Confirms and removes the case selected by its ID.
    void deleteCase() {
        showHeader("DELETE CASE");

        cout << "AVAILABLE CASE RECORDS\n";
        printCaseTable(tree.all());

        cout << "\n============================================================\n";
        cout << "              SELECT CASE TO DELETE\n";
        cout << "============================================================\n";

        int id = askInt("Enter Case ID you want to delete: ");
        Case *c = tree.find(id);

        if (!c) {
            cout << "\nCase ID not found.\n";
            return;
        }

        cout << "\nSelected Case: " << c->title << "\n";

        string conf = ask(
            "Are you sure you want to delete this case? (y/n): "
        );

        if (lower(conf) != "y") {
            cout << "\nDeletion cancelled.\n";
            return;
        }

        tree.remove(id);
        cout << "\nCase deleted successfully.\n";
    }

// Finds and displays one case using its unique ID.
    void searchById() {
        showHeader("SEARCH CASE BY ID");

        int id = askInt("Enter Case ID: ");
        Case *c = tree.find(id);

        if (!c) {
            cout << "\nCase not found.\n";
            return;
        }

        vector<Case *> result = {c};
        printCaseTable(result);
    }

// Sorts the case list by filing date or status before displaying it.
    void sortedView() {
        showHeader("SORT CASES");

        cout << "1. Filing Date (Oldest First)\n";
        cout << "2. Case Status (Alphabetical)\n\n";

        int choice = readInt("Select sorting method: ", 1, 2);
        vector<Case *> v = tree.all();

        if (v.empty()) {
            cout << "No cases available.\n";
            return;
        }

        if (choice == 1) {
            // stable_sort preserves the original relative order when two records have equal sort keys.
        stable_sort(
                v.begin(), v.end(),
                [](Case *a, Case *b) {
                    return a->filingDate < b->filingDate;
                }
            );
        } else {
            // stable_sort preserves the original relative order when two records have equal sort keys.
        stable_sort(
                v.begin(), v.end(),
                [](Case *a, Case *b) {
                    // Lowercase copies make the alphabetical comparison independent of letter case.
            return lower(a->status) < lower(b->status);
                }
            );
        }

        cout << "\nSORTED CASE RECORDS\n";
        printCaseTable(v);
    }

// Displays every case currently stored in the AVL tree.
    void viewAllCases() {
        showHeader("VIEW ALL CASES");
        printCaseTable(tree.all());
    }

// Reports whether a case with the supplied ID is stored.
    bool caseExists(int id) {
        return tree.find(id) != nullptr;
    }

// Returns the stored case record matching the supplied ID.
    Case* getCase(int id) {
        return tree.find(id);
    }

// Provides the case records to other modules for shared display and processing.
    vector<Case*> getAllCases() {
        return tree.all();
    }

// Changes a case status and records the change in its history.
    bool setCaseStatus(int id, const string &status) {
        Case *c = tree.find(id);

        if (!c)
            return false;

        if (c->status != status) {
            c->history.push_back(
                nowStr() + " - Status: '" +
                c->status + "' -> '" + status + "'"
            );

            c->status = status;
        }

        return true;
    }
};

//===================================================
//       MODULE 3: RESOURCE MANAGEMENT
//===================================================

int judgeCount = 2;
int lawyerCount = 2;
int roomCount = 3;

// Each node stores one case ID in a resource's linked assignment list.
struct AssignedCaseNode {
    int caseID;
    AssignedCaseNode *next;
};

// Checks whether a linked list already contains the specified case ID.
bool case_Exists(AssignedCaseNode *head, int caseID) {
    for (AssignedCaseNode *p = head; p; p = p->next) {
        if (p->caseID == caseID)
            return true;
    }

    return false;
}

// Adds a case ID to the end of an assignment list unless it is already present.
void insert_Case(AssignedCaseNode *&head, int caseID) {
    if (case_Exists(head, caseID))
        return;

    AssignedCaseNode *n =
        new AssignedCaseNode{caseID, nullptr};

    if (!head) {
        head = n;
        return;
    }

    AssignedCaseNode *p = head;

    while (p->next)
        p = p->next;

    p->next = n;
}

// Prints the case IDs assigned to one resource.
void display_Assigned(AssignedCaseNode *head) {
    if (!head) {
        cout << "No cases assigned.\n";
        return;
    }

    for (AssignedCaseNode *p = head; p; p = p->next)
        cout << p->caseID << " ";

    cout << "\n";
}

// Counts how many case nodes are stored in an assignment list.
int count_Cases(AssignedCaseNode *head) {
    int n = 0;

    for (AssignedCaseNode *p = head; p; p = p->next)
        n++;

    return n;
}

// Deletes every node in an assignment list and resets its head pointer.
void clear_List(AssignedCaseNode *&head) {
    while (head) {
        AssignedCaseNode *t = head;
        head = head->next;
        delete t;
    }
}

// Stores a judge's details and the linked list of cases assigned to that judge.
struct Judge {
    int J_id;
    string Name;
    string J_Speac;
    AssignedCaseNode *assign_Case = nullptr;
};

// Stores a lawyer's details and the linked list of cases assigned to that lawyer.
struct Lawyer {
    int L_id;
    string Name;
    string Con_info;
    AssignedCaseNode *assign_Case = nullptr;
};

// Stores a courtroom ID, its display number, and its availability.
struct Courtroom {
    int R_id;
    string R_num;
    string avail;
};

// Connects a case ID with its assigned judge, lawyer, courtroom, and status.
struct Case_Assign_Workflow {
    int C_id, L_id, R_id, J_id;
    string curr_status;
};

Judge judges[RESOURCE_MAX];
Lawyer lawyers[RESOURCE_MAX];
Courtroom rooms[RESOURCE_MAX];

vector<Case_Assign_Workflow> assignments;

// Resource table declarations
void printExistingCasesTable(CaseManager &manager);
void printJudgesTable();
void printLawyersTable();
void printCourtroomsTable();

//---------------- INITIALIZATION ----------------

// Loads the initial judge records and clears their assignment lists.
void initialize_judges() {
    judges[0].J_id = 1;
    judges[0].Name = "Ahmed";
    judges[0].J_Speac = "Civil";
    judges[0].assign_Case = nullptr;

    judges[1].J_id = 2;
    judges[1].Name = "Zamra";
    judges[1].J_Speac = "Criminal";
    judges[1].assign_Case = nullptr;
}

// Loads the initial lawyer records and clears their assignment lists.
void initialize_Lawyers() {
    lawyers[0].L_id = 11;
    lawyers[0].Name = "Raza";
    lawyers[0].Con_info = "+555 7845215898";
    lawyers[0].assign_Case = nullptr;

    lawyers[1].L_id = 22;
    lawyers[1].Name = "Zahra";
    lawyers[1].Con_info = "+88 26594546";
    lawyers[1].assign_Case = nullptr;
}

// Loads the initial courtroom records as available.
void initialize_Courtrooms() {
    rooms[0] = {1, "A-01", "Available"};
    rooms[1] = {11, "A-02", "Available"};
    rooms[2] = {21, "A-03", "Available"};
}

//---------------- SEARCH FUNCTIONS ----------------

// Returns the array index of a judge ID, or -1 when it is not found.
int find_judge(int id) {
    for (int i = 0; i < judgeCount; i++) {
        if (judges[i].J_id == id)
            return i;
    }

    return -1;
}

// Returns the array index of a lawyer ID, or -1 when it is not found.
int find_lawyer(int id) {
    for (int i = 0; i < lawyerCount; i++) {
        if (lawyers[i].L_id == id)
            return i;
    }

    return -1;
}

// Returns the array index of a courtroom ID, or -1 when it is not found.
int find_Courtroom(int id) {
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].R_id == id)
            return i;
    }

    return -1;
}

// Locates the resource-assignment record for a case ID.
int find_Assignment(int caseID) {
    for (int i = 0; i < (int)assignments.size(); i++) {
        if (assignments[i].C_id == caseID)
            return i;
    }

    return -1;
}

//---------------- CASE SYNCHRONIZATION ----------------

// Creates an assignment record for a case when one does not already exist.
void addAssignmentRecord(int caseID, CaseManager &manager) {
    if (find_Assignment(caseID) == -1) {
        Case *c = manager.getCase(caseID);

        if (c) {
            assignments.push_back(
                {caseID, 0, 0, 0, c->status}
            );
        }
    }
}

// Checks that a case has a judge, lawyer, and courtroom assigned.
bool hasAssignedResources(int caseID) {
    int i = find_Assignment(caseID);

    return i != -1 &&
           assignments[i].J_id != 0 &&
           assignments[i].L_id != 0 &&
           assignments[i].R_id != 0;
}

//---------------- ADD RESOURCES ----------------

// Collects and adds a judge after checking capacity and duplicate IDs.
void insert_Judge() {
    showHeader("ADD NEW JUDGE");
    printJudgesTable();

    if (judgeCount >= RESOURCE_MAX) {
        cout << "Judge limit reached!\n";
        return;
    }

    int id = readInt("Judge ID: ", 1, 999999);

    if (find_judge(id) != -1) {
        cout << "Judge ID already exists!\n";
        return;
    }

    judges[judgeCount].J_id = id;
    judges[judgeCount].Name = readText("Judge name: ");
    judges[judgeCount].J_Speac = readText("Specialization: ");
    judges[judgeCount].assign_Case = nullptr;

    judgeCount++;

    cout << "Judge added successfully.\n";
}

// Collects and adds a lawyer after checking capacity and duplicate IDs.
void insert_Lawyer() {
    showHeader("ADD NEW LAWYER");
    printLawyersTable();

    if (lawyerCount >= RESOURCE_MAX) {
        cout << "Lawyer limit reached!\n";
        return;
    }

    int id = readInt("Lawyer ID: ", 1, 999999);

    if (find_lawyer(id) != -1) {
        cout << "Lawyer ID already exists!\n";
        return;
    }

    lawyers[lawyerCount].L_id = id;
    lawyers[lawyerCount].Name = readText("Lawyer name: ");
    lawyers[lawyerCount].Con_info =
        readText("Contact information: ");
    lawyers[lawyerCount].assign_Case = nullptr;

    lawyerCount++;

    cout << "Lawyer added successfully.\n";
}

// Collects and adds a courtroom after checking capacity and duplicate IDs.
void insert_Courtroom() {
    showHeader("ADD NEW COURTROOM");
    printCourtroomsTable();

    if (roomCount >= RESOURCE_MAX) {
        cout << "Courtroom limit reached!\n";
        return;
    }

    int id = readInt("Courtroom ID: ", 0, 999999);

    if (find_Courtroom(id) != -1) {
        cout << "Courtroom ID already exists!\n";
        return;
    }

    rooms[roomCount].R_id = id;
    rooms[roomCount].R_num = readText("Room number: ");
    rooms[roomCount].avail = "Available";

    roomCount++;

    cout << "Courtroom added successfully.\n";
}

//---------------- RESOURCE TABLE HELPERS ----------------

string resourceCell(string value, int width) {
    if ((int)value.length() > width)
        // Keep the first width-3 characters and add three dots to show that the value was shortened.
        return value.substr(0, width - 3) + "...";
    return value;
}

// Displays the current case records before resource assignment.
void printExistingCasesTable(CaseManager &manager) {
    vector<Case*> cases = manager.getAllCases();

    const int W1 = 7, W2 = 31, W3 = 14, W4 = 14, W5 = 14;
    string line = "+" + string(W1, '-') + "+" + string(W2, '-') +
                  "+" + string(W3, '-') + "+" + string(W4, '-') +
                  "+" + string(W5, '-') + "+";

    cout << "\nEXISTING CASES\n" << line << "\n";
    cout << "|" << left << setw(W1) << "ID"
         << "|" << setw(W2) << "CASE TITLE"
         << "|" << setw(W3) << "TYPE"
         << "|" << setw(W4) << "FILING DATE"
         << "|" << setw(W5) << "STATUS" << "|\n";
    cout << line << "\n";

    if (cases.empty()) {
        cout << "| " << left << setw(W1 + W2 + W3 + W4 + W5 + 4)
             << "No cases available." << "|\n";
    } else {
        for (Case *c : cases) {
            cout << "|" << left << setw(W1) << resourceCell(to_string(c->id), W1)
                 << "|" << setw(W2) << resourceCell(c->title, W2)
                 << "|" << setw(W3) << resourceCell(c->type, W3)
                 << "|" << setw(W4) << resourceCell(c->filingDate, W4)
                 << "|" << setw(W5) << resourceCell(c->status, W5) << "|\n";
        }
    }
    cout << line << "\n";
    cout << "Total existing cases: " << cases.size() << "\n\n";
}

// Displays the registered judges and their details.
void printJudgesTable() {
    const int A = 10, B = 22, C = 22;
    string line = "+" + string(A, '-') + "+" + string(B, '-') + "+" + string(C, '-') + "+";
    cout << "\nEXISTING JUDGES\n" << line << "\n";
    cout << "|" << left << setw(A) << "ID" << "|" << setw(B) << "NAME"
         << "|" << setw(C) << "SPECIALIZATION" << "|\n" << line << "\n";
    if (judgeCount == 0) cout << "|" << setw(A + B + C + 2) << "No judges available" << "|\n";
    for (int i = 0; i < judgeCount; i++)
        cout << "|" << setw(A) << judges[i].J_id << "|" << setw(B) << resourceCell(judges[i].Name, B)
             << "|" << setw(C) << resourceCell(judges[i].J_Speac, C) << "|\n";
    cout << line << "\nTotal judges: " << judgeCount << "\n\n";
}

// Displays the registered lawyers and their details.
void printLawyersTable() {
    const int A = 10, B = 22, C = 26;
    string line = "+" + string(A, '-') + "+" + string(B, '-') + "+" + string(C, '-') + "+";
    cout << "\nEXISTING LAWYERS\n" << line << "\n";
    cout << "|" << left << setw(A) << "ID" << "|" << setw(B) << "NAME"
         << "|" << setw(C) << "CONTACT" << "|\n" << line << "\n";
    if (lawyerCount == 0) cout << "|" << setw(A + B + C + 2) << "No lawyers available" << "|\n";
    for (int i = 0; i < lawyerCount; i++)
        cout << "|" << setw(A) << lawyers[i].L_id << "|" << setw(B) << resourceCell(lawyers[i].Name, B)
             << "|" << setw(C) << resourceCell(lawyers[i].Con_info, C) << "|\n";
    cout << line << "\nTotal lawyers: " << lawyerCount << "\n\n";
}

// Displays courtroom details and current availability.
void printCourtroomsTable() {
    const int A = 12, B = 20, C = 18;
    string line = "+" + string(A, '-') + "+" + string(B, '-') + "+" + string(C, '-') + "+";
    cout << "\nEXISTING COURTROOMS\n" << line << "\n";
    cout << "|" << left << setw(A) << "ID" << "|" << setw(B) << "ROOM NUMBER"
         << "|" << setw(C) << "AVAILABILITY" << "|\n" << line << "\n";
    if (roomCount == 0) cout << "|" << setw(A + B + C + 2) << "No courtrooms available" << "|\n";
    for (int i = 0; i < roomCount; i++)
        cout << "|" << setw(A) << rooms[i].R_id << "|" << setw(B) << resourceCell(rooms[i].R_num, B)
             << "|" << setw(C) << resourceCell(rooms[i].avail, C) << "|\n";
    cout << line << "\nTotal courtrooms: " << roomCount << "\n\n";
}

// Finds the display name associated with a judge ID.
string judgeNameFor(int id) {
    int i = find_judge(id);
    return i < 0 ? "Not assigned" : judges[i].Name;
}

// Finds the display name associated with a lawyer ID.
string lawyerNameFor(int id) {
    int i = find_lawyer(id);
    return i < 0 ? "Not assigned" : lawyers[i].Name;
}

// Finds the courtroom label associated with a room ID.
string roomNameFor(int id) {
    int i = find_Courtroom(id);
    return i < 0 ? "Not assigned" : rooms[i].R_num;
}

//---------------- ASSIGN RESOURCES ----------------

// Assigns a judge, lawyer, and available courtroom to a selected case.
void assign_Resources(CaseManager &manager) {
    showHeader("ASSIGN CASE RESOURCES");

    printExistingCasesTable(manager);

    cout << "AVAILABLE JUDGES\n";
    cout << "+----------+----------------------+----------------------+\n";
    cout << "| ID       | NAME                 | SPECIALIZATION       |\n";
    cout << "+----------+----------------------+----------------------+\n";
    for (int i = 0; i < judgeCount; i++)
        cout << "|" << left << setw(10) << judges[i].J_id
             << "|" << setw(22) << resourceCell(judges[i].Name, 22)
             << "|" << setw(22) << resourceCell(judges[i].J_Speac, 22)
             << "|\n";
    cout << "+----------+----------------------+----------------------+\n\n";

    cout << "AVAILABLE LAWYERS\n";
    cout << "+----------+----------------------+----------------------+\n";
    cout << "| ID       | NAME                 | CONTACT              |\n";
    cout << "+----------+----------------------+----------------------+\n";
    for (int i = 0; i < lawyerCount; i++)
        cout << "|" << left << setw(10) << lawyers[i].L_id
             << "|" << setw(22) << resourceCell(lawyers[i].Name, 22)
             << "|" << setw(22) << resourceCell(lawyers[i].Con_info, 22)
             << "|\n";
    cout << "+----------+----------------------+----------------------+\n\n";

    cout << "COURTROOMS\n";
    cout << "+----------+----------------------+----------------------+\n";
    cout << "| ID       | ROOM NUMBER          | AVAILABILITY         |\n";
    cout << "+----------+----------------------+----------------------+\n";
    for (int i = 0; i < roomCount; i++)
        cout << "|" << left << setw(10) << rooms[i].R_id
             << "|" << setw(22) << rooms[i].R_num
             << "|" << setw(22) << rooms[i].avail << "|\n";
    cout << "+----------+----------------------+----------------------+\n\n";

    if (manager.getAllCases().empty()) {
        cout << "There are no cases to assign resources to.\n";
        return;
    }

    int caseID = readInt("Enter an existing Case ID from the table: ", 1, 999999);

    if (!manager.caseExists(caseID)) {
        cout << "Case not found in Case Records.\n";
        return;
    }

    addAssignmentRecord(caseID, manager);

    int judgeID = readInt("Enter Judge ID: ", 1, 999999);
    int lawyerID = readInt("Enter Lawyer ID: ", 1, 999999);
    int roomID = readInt("Enter Courtroom ID: ", 0, 999999);

    int j = find_judge(judgeID);
    int l = find_lawyer(lawyerID);
    int r = find_Courtroom(roomID);
    int c = find_Assignment(caseID);

    if (j < 0) {
        cout << "Judge not found!\n";
        return;
    }
    if (l < 0) {
        cout << "Lawyer not found!\n";
        return;
    }
    if (r < 0) {
        cout << "Courtroom not found!\n";
        return;
    }
    if (assignments[c].J_id || assignments[c].L_id || assignments[c].R_id) {
        cout << "Case already has assigned resources!\n";
        return;
    }
    if (rooms[r].avail != "Available") {
        cout << "Courtroom is occupied!\n";
        return;
    }

    assignments[c].J_id = judgeID;
    assignments[c].L_id = lawyerID;
    assignments[c].R_id = roomID;
    assignments[c].curr_status = manager.getCase(caseID)->status;

    insert_Case(judges[j].assign_Case, caseID);
    insert_Case(lawyers[l].assign_Case, caseID);
    rooms[r].avail = "Occupied";

    cout << "\nAll resources assigned successfully!\n";
}
//---------------- DISPLAY RESOURCE DETAILS ----------------

// Displays the resource assignments linked to the stored cases.
void display_Case_Assignment(CaseManager &manager) {
    showHeader("CASE RESOURCE DETAILS");

    vector<Case*> cases = manager.getAllCases();
    const int W1 = 7, W2 = 28, W3 = 18, W4 = 18, W5 = 14, W6 = 14;
    string line = "+" + string(W1, '-') + "+" + string(W2, '-') +
                  "+" + string(W3, '-') + "+" + string(W4, '-') +
                  "+" + string(W5, '-') + "+" + string(W6, '-') + "+";

    cout << line << "\n";
    cout << "|" << left << setw(W1) << "ID"
         << "|" << setw(W2) << "CASE TITLE"
         << "|" << setw(W3) << "JUDGE"
         << "|" << setw(W4) << "LAWYER"
         << "|" << setw(W5) << "COURTROOM"
         << "|" << setw(W6) << "STATUS" << "|\n";
    cout << line << "\n";

    if (cases.empty()) {
        cout << "No cases available.\n";
    } else {
        for (Case *c : cases) {
            int a = find_Assignment(c->id);
            int jID = a < 0 ? 0 : assignments[a].J_id;
            int lID = a < 0 ? 0 : assignments[a].L_id;
            int rID = a < 0 ? 0 : assignments[a].R_id;

            cout << "|" << left << setw(W1) << c->id
                 << "|" << setw(W2) << resourceCell(c->title, W2)
                 << "|" << setw(W3) << resourceCell(judgeNameFor(jID), W3)
                 << "|" << setw(W4) << resourceCell(lawyerNameFor(lID), W4)
                 << "|" << setw(W5) << resourceCell(roomNameFor(rID), W5)
                 << "|" << setw(W6) << resourceCell(c->status, W6) << "|\n";
        }
    }
    cout << line << "\n";
    cout << "Total cases: " << cases.size() << "\n";
}

// Summarizes the number of cases assigned to each judge.
void judge_Workload() {
    showHeader("JUDGE WORKLOAD");

    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";
    cout << "| JUDGE ID | NAME                 | SPECIALIZATION       | CASE COUNT   | ASSIGNED CASES  |\n";
    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";

    for (int i = 0; i < judgeCount; i++) {
        string ids;
        for (AssignedCaseNode *p = judges[i].assign_Case; p; p = p->next) {
            if (!ids.empty()) ids += ", ";
            ids += to_string(p->caseID);
        }
        if (ids.empty()) ids = "None";

        cout << "|" << left << setw(10) << judges[i].J_id
             << "|" << setw(22) << resourceCell(judges[i].Name, 22)
             << "|" << setw(22) << resourceCell(judges[i].J_Speac, 22)
             << "|" << setw(14) << count_Cases(judges[i].assign_Case)
             << "|" << setw(16) << resourceCell(ids, 16) << "|\n";
    }
    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";
}

// Summarizes the number of cases assigned to each lawyer.
void lawyer_Workload() {
    showHeader("LAWYER WORKLOAD");

    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";
    cout << "| LAWYER ID| NAME                 | CONTACT              | CASE COUNT   | ASSIGNED CASES  |\n";
    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";

    for (int i = 0; i < lawyerCount; i++) {
        string ids;
        for (AssignedCaseNode *p = lawyers[i].assign_Case; p; p = p->next) {
            if (!ids.empty()) ids += ", ";
            ids += to_string(p->caseID);
        }
        if (ids.empty()) ids = "None";

        cout << "|" << left << setw(10) << lawyers[i].L_id
             << "|" << setw(22) << resourceCell(lawyers[i].Name, 22)
             << "|" << setw(22) << resourceCell(lawyers[i].Con_info, 22)
             << "|" << setw(14) << count_Cases(lawyers[i].assign_Case)
             << "|" << setw(16) << resourceCell(ids, 16) << "|\n";
    }
    cout << "+----------+----------------------+----------------------+--------------+----------------+\n";
}

// Lists the cases assigned to each lawyer.
void lawyer_Cases() {
    showHeader("LAWYER ASSIGNED CASES");

    cout << "+----------+----------------------+----------------+\n";
    cout << "| LAWYER ID| LAWYER NAME          | ASSIGNED CASES  |\n";
    cout << "+----------+----------------------+----------------+\n";
    for (int i = 0; i < lawyerCount; i++) {
        string ids;
        for (AssignedCaseNode *p = lawyers[i].assign_Case; p; p = p->next) {
            if (!ids.empty()) ids += ", ";
            ids += to_string(p->caseID);
        }
        if (ids.empty()) ids = "None";
        cout << "|" << left << setw(10) << lawyers[i].L_id
             << "|" << setw(22) << resourceCell(lawyers[i].Name, 22)
             << "|" << setw(16) << resourceCell(ids, 16) << "|\n";
    }
    cout << "+----------+----------------------+----------------+\n";
}

// Lists the cases assigned to each judge.
void judge_Cases() {
    showHeader("JUDGE ASSIGNED CASES");

    cout << "+----------+----------------------+----------------+\n";
    cout << "| JUDGE ID | JUDGE NAME           | ASSIGNED CASES  |\n";
    cout << "+----------+----------------------+----------------+\n";
    for (int i = 0; i < judgeCount; i++) {
        string ids;
        for (AssignedCaseNode *p = judges[i].assign_Case; p; p = p->next) {
            if (!ids.empty()) ids += ", ";
            ids += to_string(p->caseID);
        }
        if (ids.empty()) ids = "None";
        cout << "|" << left << setw(10) << judges[i].J_id
             << "|" << setw(22) << resourceCell(judges[i].Name, 22)
             << "|" << setw(16) << resourceCell(ids, 16) << "|\n";
    }
    cout << "+----------+----------------------+----------------+\n";
}

// Displays courtroom availability and assignment information.
void display_Rooms() {
    showHeader("COURTROOM AVAILABILITY");

    cout << "+------------+----------------------+----------------------+\n";
    cout << "| ROOM ID    | ROOM NUMBER          | AVAILABILITY         |\n";
    cout << "+------------+----------------------+----------------------+\n";
    for (int i = 0; i < roomCount; i++) {
        cout << "|" << left << setw(12) << rooms[i].R_id
             << "|" << setw(22) << rooms[i].R_num
             << "|" << setw(22) << rooms[i].avail << "|\n";
    }
    cout << "+------------+----------------------+----------------------+\n";
}

//===================================================
//             STATUS MANAGEMENT - STACK
//===================================================

struct HistoryNode {
    int caseID;
    string oldStatus;
    HistoryNode *next;
};

HistoryNode *statusTop = nullptr;

// Pushes the previous case status onto the stack for possible undo.
void pushStatus(int id, const string &s) {
    statusTop = new HistoryNode{id, s, statusTop};
}

// Checks whether there is a previous status change available to undo.
bool statusStackEmpty() {
    return statusTop == nullptr;
}

// Restores the previous status and updates related resource information.
void undo_Status(CaseManager &manager) {
    showHeader("UNDO STATUS CHANGE");

    if (statusStackEmpty()) {
        cout << "No status history available.\n";
        return;
    }

    HistoryNode *t = statusTop;
    statusTop = t->next;

    Case *c = manager.getCase(t->caseID);

    if (c) {
        manager.setCaseStatus(t->caseID, t->oldStatus);

        int a = find_Assignment(t->caseID);

        if (a != -1 && assignments[a].R_id) {
            int r = find_Courtroom(assignments[a].R_id);

            if (r != -1) {
                rooms[r].avail =
                    (t->oldStatus == "Closed"
                     ? "Available" : "Occupied");
            }

            assignments[a].curr_status = t->oldStatus;
        }

        cout << "Status restored to: " << t->oldStatus << "\n";
    } else {
        cout << "Case no longer exists.\n";
    }

    delete t;
}

// Changes a case status using the available status workflow.
void update_Status(CaseManager &manager) {
    showHeader("UPDATE CASE STATUS");
    printExistingCasesTable(manager);

    int id = readInt("Enter Case ID to update: ");
    Case *c = manager.getCase(id);

    if (!c) {
        cout << "Case not found.\n";
        return;
    }

    string next;

    if (c->status == "Filed" || c->status == "Open")
        next = "Under Review";
    else if (c->status == "Under Review" || c->status == "Pending")
        next = "Hearing";
    else if (c->status == "Hearing")
        next = "Judgment";
    else if (c->status == "Judgment")
        next = "Closed";
    else {
        cout << "Case is already closed or has an unsupported status.\n";
        return;
    }

    pushStatus(id, c->status);
    manager.setCaseStatus(id, next);

    int a = find_Assignment(id);

    if (a != -1) {
        assignments[a].curr_status = next;

        if (next == "Closed" && assignments[a].R_id) {
            int r = find_Courtroom(assignments[a].R_id);

            if (r != -1)
                rooms[r].avail = "Available";
        }
    }

    cout << "Status updated successfully. New status: "
         << next << "\n";
}

// Deletes all status-history stack nodes and resets the stack.
void clear_StatusStack() {
    while (statusTop) {
        HistoryNode *t = statusTop;
        statusTop = statusTop->next;
        delete t;
    }
}

// Synchronizes resource assignment records with the cases in the case manager.
void syncResourceCases(CaseManager &manager) {
    for (Case *c : manager.getAllCases())
        addAssignmentRecord(c->id, manager);
}

//===================================================
//          MODULE 2: HEARING SCHEDULING
//                 NIMRA QAISER
//===================================================

// Stores the case ID and the date, time, judge, and room for one hearing.
struct Hearing {
    int id;
    string judge;
    int room;
    int urgency;
    int date;
    int time;
};

// Compares two hearings by their scheduled date and time for min-heap ordering.
bool comesFirst(Hearing a, Hearing b) {
    if (a.urgency != b.urgency)
        return a.urgency < b.urgency;

    if (a.date != b.date)
        return a.date < b.date;

    return a.time < b.time;
}

// Swaps two hearing records while rearranging the heap.
void swapHearing(Hearing &a, Hearing &b) {
    Hearing temp = a;
    a = b;
    b = temp;
}

//---------------- MIN HEAP ----------------

struct MinHeap {
    Hearing data[HEARING_MAX];
    int size;

// Creates an empty min-heap for hearings.
    MinHeap() {
        size = 0;
    }

// Moves a newly inserted hearing upward until the heap order is restored.
    void moveUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;

            if (!comesFirst(data[i], data[parent]))
                break;

            swapHearing(data[i], data[parent]);
            i = parent;
        }
    }

// Moves a replacement hearing downward until the heap order is restored.
    void moveDown(int i) {
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int first = i;

            if (left < size &&
                comesFirst(data[left], data[first]))
                first = left;

            if (right < size &&
                comesFirst(data[right], data[first]))
                first = right;

            if (first == i)
                break;

            swapHearing(data[i], data[first]);
            i = first;
        }
    }

// Adds a hearing to the min-heap and restores its ordering.
    void insert(Hearing h) {
        if (size >= HEARING_MAX) {
            cout << "Hearing limit reached!\n";
            return;
        }

        data[size] = h;
        size++;
        moveUp(size - 1);
    }

// Removes the hearing at an array index and repairs the heap.
    void removeAt(int i) {
        if (i < 0 || i >= size)
            return;

        size--;

        if (i == size)
            return;

        data[i] = data[size];

        if (i > 0 &&
            comesFirst(data[i], data[(i - 1) / 2]))
            moveUp(i);
        else
            moveDown(i);
    }

// Removes and returns the earliest hearing at the root of the min-heap.
    Hearing removeFirst() {
        Hearing top = data[0];
        removeAt(0);
        return top;
    }

// Searches the heap for a hearing associated with a case ID.
    int find(int id) {
        for (int i = 0; i < size; i++) {
            if (data[i].id == id)
                return i;
        }

        return -1;
    }
};

MinHeap heap;
queue<Hearing> waiting;
unordered_set<string> busy;

//---------------- DATE AND TIME INPUT ----------------

// Checks whether the supplied day, month, and year form a valid calendar date.
bool validDate(int day, int month, int year) {
    int days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    bool leap =
        (year % 4 == 0 && year % 100 != 0) ||
        (year % 400 == 0);

    if (leap)
        days[1] = 29;

    return day <= days[month - 1];
}

// Reads a date from the user and repeats until it is valid.
int readDate() {
    while (true) {
        int day = readInt("  Day: ", 1, 31);
        int month = readInt("  Month: ", 1, 12);
        int year = readInt("  Year: ", 2000, 2100);

        if (validDate(day, month, year))
            return year * 10000 + month * 100 + day;

        cout << "Invalid date. Enter the date again.\n";
    }
}

// Reads and validates a time value in the program's accepted format.
int readTime() {
    int hour = readInt("  Hour (1-12): ", 1, 12);
    int minute = readInt("  Minute: ", 0, 59);

    string ampm;

    while (true) {
        ampm = lower(readText("  AM or PM: "));

        if (ampm == "am" || ampm == "pm")
            break;

        cout << "Invalid input. Type AM or PM.\n";
    }

    bool isPM = (ampm == "pm");

    if (isPM && hour != 12)
        hour += 12;

    if (!isPM && hour == 12)
        hour = 0;

    return hour * 100 + minute;
}

//---------------- OUTPUT HELPERS ----------------

// Formats a number with a leading zero when it is a single digit.
string two(int x) {
    return x < 10
        ? "0" + to_string(x)
        : to_string(x);
}

// Converts the stored date value into display format.
string showDate(int d) {
    return two(d % 100) + "-" +
           two((d / 100) % 100) + "-" +
           to_string(d / 10000);
}

// Converts the stored time value into display format.
string showTime(int t) {
    int hour = t / 100;
    string ampm = hour >= 12 ? "PM" : "AM";

    hour %= 12;

    if (hour == 0)
        hour = 12;

    return two(hour) + ":" +
           two(t % 100) + " " + ampm;
}

//---------------- HASH TABLE CLASH DETECTION ----------------

// Builds the key used to identify a judge and time slot.
string judgeKey(Hearing h) {
    return "J " + to_string(h.date) + " " +
           to_string(h.time) + " " + lower(h.judge);
}

// Builds the key used to identify a courtroom and time slot.
string roomKey(Hearing h) {
    return "R " + to_string(h.date) + " " +
           to_string(h.time) + " " + to_string(h.room);
}

// Checks whether the requested hearing conflicts with an existing booking.
bool hasClash(Hearing h) {
    return busy.count(judgeKey(h)) > 0 ||
           busy.count(roomKey(h)) > 0;
}

// Marks the judge and courtroom time slots as occupied.
void bookSlot(Hearing h) {
    busy.insert(judgeKey(h));
    busy.insert(roomKey(h));
}

// Releases the judge and courtroom time slots for reuse.
void freeSlot(Hearing h) {
    busy.erase(judgeKey(h));
    busy.erase(roomKey(h));
}

//---------------- HEARING SEARCH ----------------

// Finds and removes a case hearing from the scheduled-hearing heap.
bool removeFromHeap(int id, Hearing &found) {
    int i = heap.find(id);

    if (i == -1)
        return false;

    found = heap.data[i];
    heap.removeAt(i);

    return true;
}

// Checks whether the case currently has a hearing in the min-heap.
bool isScheduled(int id) {
    return heap.find(id) != -1;
}

// Checks scheduled and waiting records for an existing hearing for the case.
bool idExists(int id) {
    if (isScheduled(id))
        return true;

    queue<Hearing> copy = waiting;

    // Work on a copy so checking the queue does not remove items from the real waiting list.
    while (!copy.empty()) {
        if (copy.front().id == id)
            return true;

        copy.pop();
    }

    return false;
}

//---------------- SCHEDULE HEARING ----------------

// Schedules a hearing after checking resource assignments and time conflicts.
void scheduleHearing(Hearing h) {
    if (hasClash(h)) {
        cout << "Clash! Choose another time.\n";
        return;
    }

    if (heap.size >= HEARING_MAX) {
        cout << "Hearing limit reached!\n";
        return;
    }

    bookSlot(h);
    heap.insert(h);

    cout << "Hearing scheduled.\n";
}

//---------------- RESCHEDULE HEARING ----------------

void rescheduleHearing(
    int id,
    int date,
    int time,
    string judge,
    int room
) {
    Hearing h;

    if (!removeFromHeap(id, h)) {
        cout << "Case not found.\n";
        return;
    }

    Hearing old = h;
    freeSlot(old);

    h.date = date;
    h.time = time;
    h.judge = judge;
    h.room = room;

    if (hasClash(h)) {
        bookSlot(old);
        heap.insert(old);

        cout << "Clash! Choose another time.\n";
        return;
    }

    bookSlot(h);
    heap.insert(h);

    cout << "Hearing rescheduled.\n";
}

//---------------- ADJOURN HEARING ----------------

// Moves a scheduled hearing into the adjourned waiting queue.
void adjournHearing(int id) {
    Hearing h;

    if (!removeFromHeap(id, h)) {
        cout << "Case not found.\n";
        return;
    }

    freeSlot(h);
    waiting.push(h);

    cout << "Case moved to waiting queue.\n";
}

//---------------- SCHEDULE WAITING CASE ----------------

void scheduleWaitingCase(
    int date,
    int time,
    string judge,
    int room
) {
    if (waiting.empty()) {
        cout << "Waiting queue is empty.\n";
        return;
    }

    Hearing h = waiting.front();

    h.date = date;
    h.time = time;
    h.judge = judge;
    h.room = room;

    if (hasClash(h)) {
        cout << "Clash! Choose another time.\n";
        return;
    }

    if (heap.size >= HEARING_MAX) {
        cout << "Hearing limit reached!\n";
        return;
    }

    waiting.pop();
    bookSlot(h);
    heap.insert(h);

    cout << "Case " << h.id << " scheduled again.\n";
}


//---------------- HEARING STATUS TABLE ----------------

// Searches a copy of the waiting queue without changing the original queue.
bool findWaitingHearing(int id, Hearing &found) {
    queue<Hearing> copy = waiting;
    // Work on a copy so checking the queue does not remove items from the real waiting list.
    while (!copy.empty()) {
        Hearing h = copy.front();
        copy.pop();
        if (h.id == id) {
            found = h;
            return true;
        }
    }
    return false;
}

// Shows each case with its current hearing state and any known schedule details.
void printHearingStatusTable(CaseManager &manager) {
    vector<Case*> cases = manager.getAllCases();

    const int W1 = 7, W2 = 25, W3 = 13, W4 = 11;
    const int W5 = 16, W6 = 10, W7 = 15;
    string line = "+" + string(W1, '-') + "+" + string(W2, '-') +
                  "+" + string(W3, '-') + "+" + string(W4, '-') +
                  "+" + string(W5, '-') + "+" + string(W6, '-') +
                  "+" + string(W7, '-') + "+";

    cout << "\nCASE HEARING STATUS\n" << line << "\n";
    cout << "|" << left << setw(W1) << "CASE ID"
         << "|" << setw(W2) << "CASE TITLE"
         << "|" << setw(W3) << "DATE"
         << "|" << setw(W4) << "TIME"
         << "|" << setw(W5) << "JUDGE"
         << "|" << setw(W6) << "ROOM"
         << "|" << setw(W7) << "HEARING STATUS" << "|\n";
    cout << line << "\n";

    if (cases.empty()) {
        cout << "No cases available.\n";
        return;
    }

    int notScheduled = 0;
    for (Case *c : cases) {
        Hearing h{};
        string date = "-", time = "-", judge = "-", room = "-";
        string status = "Not Scheduled";

        int heapIndex = heap.find(c->id);
        if (heapIndex != -1) {
            h = heap.data[heapIndex];
            date = showDate(h.date);
            time = showTime(h.time);
            judge = h.judge;
            room = to_string(h.room);
            status = "Scheduled";
        } else if (findWaitingHearing(c->id, h)) {
            date = showDate(h.date);
            time = showTime(h.time);
            judge = h.judge;
            room = to_string(h.room);
            status = "Adjourned";
        } else {
            notScheduled++;
        }

        cout << "|" << left << setw(W1) << c->id
             << "|" << setw(W2) << resourceCell(c->title, W2)
             << "|" << setw(W3) << date
             << "|" << setw(W4) << time
             << "|" << setw(W5) << resourceCell(judge, W5)
             << "|" << setw(W6) << room
             << "|" << setw(W7) << status << "|\n";
    }

    cout << line << "\n";
    cout << "Scheduled: " << heap.size
         << " | Adjourned / Waiting: " << waiting.size()
         << " | Not scheduled: " << notScheduled << "\n\n";
}

//---------------- VIEW ALL HEARINGS ----------------

// Displays the scheduled and adjourned hearing records.
void showAllHearings(CaseManager &manager) {
    showHeader("ALL HEARINGS");
    printHearingStatusTable(manager);
}

//===================================================
//          SHARED SAMPLE CASES
//===================================================

void preloadSharedCase(
    CaseManager &manager,
    int caseID,
    int judgeID,
    int lawyerID,
    int roomID,
    int urgency,
    int date,
    int time
) {
    if (!manager.caseExists(caseID))
        return;

    addAssignmentRecord(caseID, manager);

    int a = find_Assignment(caseID);
    int j = find_judge(judgeID);
    int l = find_lawyer(lawyerID);
    int r = find_Courtroom(roomID);

    if (a < 0 || j < 0 || l < 0 || r < 0)
        return;

    assignments[a].J_id = judgeID;
    assignments[a].L_id = lawyerID;
    assignments[a].R_id = roomID;

    assignments[a].curr_status =
        manager.getCase(caseID)->status;

    insert_Case(judges[j].assign_Case, caseID);
    insert_Case(lawyers[l].assign_Case, caseID);

    rooms[r].avail = "Occupied";

    Hearing h{};

    h.id = caseID;
    h.judge = judges[j].Name;
    h.room = roomID;
    h.urgency = urgency;
    h.date = date;
    h.time = time;

    bookSlot(h);
    heap.insert(h);
}

// Adds sample case records only when the shared case manager is empty.
void loadSharedSampleCases(CaseManager &manager) {
    preloadSharedCase(
        manager,
        1, 2, 11, 1,
        1, 20261203, 900
    );

    preloadSharedCase(
        manager,
        2, 1, 22, 11,
        2, 20261207, 1100
    );

    preloadSharedCase(
        manager,
        3, 1, 11, 21,
        2, 20261210, 1400
    );
}

//===================================================
//                  HEARING MENU
//===================================================

// Runs the hearing-scheduling menu and its selected operations.
void hearingMenu(CaseManager &manager) {
    while (true) {
        clearScreen();

        cout << "\n==================================\n"
             << "       HEARING SCHEDULING\n"
             << "==================================\n"
             << "1. Schedule hearing\n"
             << "2. Reschedule hearing\n"
             << "3. Adjourn hearing\n"
             << "4. Schedule next waiting case\n"
             << "5. Show all hearings\n"
             << "0. Back\n";

        int choice = readInt("Choice: ", 0, 5);

        if (choice == 0)
            return;

        if (choice == 1) {
            clearScreen();
            showHeader("SCHEDULE NEW HEARING");

            printExistingCasesTable(manager);
            int id = readInt("Existing Case ID from the table: ", 1, 999999);

            if (!manager.caseExists(id)) {
                cout << "Case ID does not exist in Case Records.\n";
                pauseScreen();
                continue;
            }

            if (!hasAssignedResources(id)) {
                cout << "Assign a judge, lawyer and courtroom "
                     << "in Resource Management first.\n";
                pauseScreen();
                continue;
            }

            if (idExists(id)) {
                cout << "A hearing is already scheduled or "
                     << "waiting for this case.\n";
                pauseScreen();
                continue;
            }

            Hearing h{};
            h.id = id;

            h.urgency = readInt(
                "Urgency (1 = urgent, 2 = normal): ", 1, 2
            );

            cout << "Date:\n";
            h.date = readDate();

            cout << "Time:\n";
            h.time = readTime();

            int a = find_Assignment(id);
            int j = find_judge(assignments[a].J_id);

            if (j < 0) {
                cout << "Assigned judge could not be found.\n";
                pauseScreen();
                continue;
            }

            h.judge = judges[j].Name;
            h.room = assignments[a].R_id;

            scheduleHearing(h);
        }

        else if (choice == 2) {
            clearScreen();
            showHeader("RESCHEDULE HEARING");
            printHearingStatusTable(manager);

            if (heap.size == 0) {
                cout << "There are no scheduled hearings to reschedule.\n";
                pauseScreen();
                continue;
            }

            int id = readInt("Enter a Case ID with status Scheduled: ", 1, 999999);

            if (!isScheduled(id)) {
                cout << "Scheduled case not found.\n";
                pauseScreen();
                continue;
            }

            if (!hasAssignedResources(id)) {
                cout << "This case has no assigned resources.\n";
                pauseScreen();
                continue;
            }

            cout << "New date:\n";
            int d = readDate();

            cout << "New time:\n";
            int t = readTime();

            int a = find_Assignment(id);
            int j = find_judge(assignments[a].J_id);

            if (j < 0) {
                cout << "Assigned judge could not be found.\n";
                pauseScreen();
                continue;
            }

            rescheduleHearing(
                id, d, t,
                judges[j].Name,
                assignments[a].R_id
            );
        }

        else if (choice == 3) {
            clearScreen();
            showHeader("ADJOURN HEARING");
            printHearingStatusTable(manager);

            if (heap.size == 0) {
                cout << "There are no scheduled hearings available to adjourn.\n";
                pauseScreen();
                continue;
            }

            int id = readInt("Enter a Case ID with status Scheduled to adjourn: ", 1, 999999);
            if (!isScheduled(id)) {
                cout << "This case cannot be adjourned because it is not currently scheduled.\n";
            } else {
                adjournHearing(id);
            }
        }

        else if (choice == 4) {
            clearScreen();
            showHeader("SCHEDULE WAITING CASE");

            if (waiting.empty()) {
                cout << "Waiting queue is empty.\n";
                pauseScreen();
                continue;
            }

            int id = waiting.front().id;

            if (!hasAssignedResources(id)) {
                cout << "The waiting case needs resource "
                     << "assignment first.\n";
                pauseScreen();
                continue;
            }

            cout << "Scheduling waiting Case ID "
                 << id << "\nDate:\n";

            int d = readDate();

            cout << "Time:\n";
            int t = readTime();

            int a = find_Assignment(id);
            int j = find_judge(assignments[a].J_id);

            if (j < 0) {
                cout << "Assigned judge could not be found.\n";
                pauseScreen();
                continue;
            }

            scheduleWaitingCase(
                d, t,
                judges[j].Name,
                assignments[a].R_id
            );
        }

        else if (choice == 5) {
            clearScreen();
            showAllHearings(manager);
        }

        pauseScreen();
    }
}

//===================================================
//                  RESOURCE MENU
//===================================================

// Runs the resource-management menu and its selected operations.
void resourceMenu(CaseManager &manager) {
    while (true) {
        clearScreen();

        cout << "\n================================================\n"
             << "               RESOURCE MANAGEMENT\n"
             << "================================================\n"
             << "                 DISPLAY / MANAGE\n"
             << "------------------------------------------------\n"
             << "1.  Assign resources to existing case\n"
             << "2.  Display case resources\n"
             << "3.  Judge workload\n"
             << "4.  Display judge assigned cases\n"
             << "5.  Lawyer workload\n"
             << "6.  Display lawyer assigned cases\n"
             << "7.  Courtroom availability\n"
             << "8.  Update case status\n"
             << "9.  Undo status change\n"
             << "------------------------------------------------\n"
             << "                  INSERT RESOURCES\n"
             << "------------------------------------------------\n"
             << "10. Add judge\n"
             << "11. Add lawyer\n"
             << "12. Add courtroom\n"
             << "------------------------------------------------\n"
             << "0.  Back\n"
             << "================================================\n";

        int c = readInt("Choice: ", 0, 12);

        if (c == 0)
            return;

        clearScreen();

        if (c == 1)
            assign_Resources(manager);
        else if (c == 2)
            display_Case_Assignment(manager);
        else if (c == 3)
            judge_Workload();
        else if (c == 4)
            judge_Cases();
        else if (c == 5)
            lawyer_Workload();
        else if (c == 6)
            lawyer_Cases();
        else if (c == 7)
            display_Rooms();
        else if (c == 8)
            update_Status(manager);
        else if (c == 9)
            undo_Status(manager);
        else if (c == 10)
            insert_Judge();
        else if (c == 11)
            insert_Lawyer();
        else if (c == 12)
            insert_Courtroom();

        pauseScreen();
    }
}
//===================================================
//                  MAIN FUNCTION
//===================================================

// Initializes shared project data and controls the main module menu.
int main() {
    CaseManager manager;

    manager.loadSampleData();

    initialize_judges();
    initialize_Lawyers();
    initialize_Courtrooms();

    syncResourceCases(manager);

    while (true) {
        clearScreen();

        cout << "\n==============================================\n"
             << "       COURT CASE MANAGEMENT SYSTEM\n"
             << "==============================================\n"
             << "1. Case Records Management\n"
             << "2. Resource Management\n"
             << "3. Hearing Scheduling\n"
             << "0. Exit\n";

        int choice = readInt("Enter choice: ", 0, 3);

        if (choice == 0)
            break;

        if (choice == 1) {
            while (true) {
                clearScreen();

                cout << "\n========================================\n"
                     << "       CASE RECORDS MANAGEMENT\n"
                     << "========================================\n"
                     << "1. Add case\n"
                     << "2. Update case\n"
                     << "3. Delete case\n"
                     << "4. Search by Case ID\n"
                     << "5. Sort cases\n"
                     << "6. View all cases\n"
                     << "0. Back\n";

                int c = readInt("Choice: ", 0, 6);

                if (c == 0)
                    break;

                if (c == 1) {
                    clearScreen();
                    manager.addCase();
                    syncResourceCases(manager);
                }
                else if (c == 2) {
                    clearScreen();
                    manager.updateCase();
                }
                else if (c == 3) {
                    clearScreen();
                    manager.deleteCase();
                }
                else if (c == 4) {
                    clearScreen();
                    manager.searchById();
                }
                else if (c == 5) {
                    clearScreen();
                    manager.sortedView();
                }
                else if (c == 6) {
                    clearScreen();
                    manager.viewAllCases();
                }

                pauseScreen();
            }
        }

        else if (choice == 2) {
            resourceMenu(manager);
        }

        else if (choice == 3) {
            hearingMenu(manager);
        }
    }

    for (int i = 0; i < judgeCount; i++)
        clear_List(judges[i].assign_Case);

    for (int i = 0; i < lawyerCount; i++)
        clear_List(lawyers[i].assign_Case);

    clear_StatusStack();

    cout << "\nProgram closed.\n";

    return 0;
}
