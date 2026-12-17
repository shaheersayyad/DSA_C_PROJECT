/* CampusAssist - Campus Management System (DSA Group Project, done individually)
   Modules : Students, Library, Reservation waiting list, Complaints, Reports
   Data structures used:
     Students   -> array kept sorted by ID  (binary search)
     Books      -> array (linear search)
     Issues     -> array of (student, book) pairs
     Waiting    -> linked-list queue (one queue for every book)
     Complaints -> array + max-heap (priority queue)
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_STUDENTS   1000
#define MAX_BOOKS      500
#define MAX_ISSUES     2000
#define MAX_COMPLAINTS 1000

/* ---------------- structures ---------------- */
typedef struct {
    int id;
    char name[50];
    char dept[20];
    float cgpa;
} Student;

typedef struct ResNode {          /* one waiting-list entry */
    int studentId;
    struct ResNode *next;
} ResNode;

typedef struct {
    int id;
    char title[60];
    char author[40];
    int total;
    int available;
    ResNode *front;               /* queue of reservations */
    ResNode *rear;
} Book;

typedef struct {                  /* a book currently borrowed */
    int studentId;
    int bookId;
} Issue;

typedef struct {
    int id;                       /* complaint ID = position + 1 = submission order */
    int studentId;
    char category[20];
    char text[100];
    int priority;                 /* 1 low, 2 medium, 3 high, 4 critical */
    int status;                   /* 0 pending, 1 in progress, 2 resolved */
    int inHeap;                   /* 1 if its ID is stored in the heap */
} Complaint;

/* ---------------- global data ---------------- */
Student students[MAX_STUDENTS];
int studentCount = 0;

Book books[MAX_BOOKS];
int bookCount = 0;

Issue issues[MAX_ISSUES];
int issueCount = 0;

Complaint complaints[MAX_COMPLAINTS];
int complaintCount = 0;

int heap[MAX_COMPLAINTS];         /* max-heap of complaint IDs */
int heapSize = 0;

char *categories[6] = {"", "Classroom", "Electrical", "Water supply", "Laboratory", "Library"};
char *statusNames[3] = {"Pending", "In Progress", "Resolved"};
char *priorityNames[5] = {"", "Low", "Medium", "High", "Critical"};

/* ---------------- input helpers ---------------- */
void readLine(char *buf, int size)
{
    int i;
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\n")] = '\0';
    for (i = 0; buf[i] != '\0'; i++)      /* '|' is used in data files */
        if (buf[i] == '|') buf[i] = '-';
}

int readInt()
{
    char line[50];
    readLine(line, 50);
    return atoi(line);
}

float readFloat()
{
    char line[50];
    readLine(line, 50);
    return (float)atof(line);
}

void readText(char *dest, int size)       /* reads a line, keeps at most size-1 chars */
{
    char line[200];
    readLine(line, 200);
    strncpy(dest, line, size - 1);
    dest[size - 1] = '\0';
}

int sameText(char *a, char *b)            /* case-insensitive comparison */
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
        i++;
    }
    return a[i] == b[i];
}

/* ================= STUDENT MODULE ================= */

/* binary search on the ID-sorted array; returns index or -1 */
int findStudent(int id)
{
    int low = 0, high = studentCount - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (students[mid].id == id) return mid;
        else if (students[mid].id < id) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

int hasBorrowedBooks(int sid)
{
    int i;
    for (i = 0; i < issueCount; i++)
        if (issues[i].studentId == sid) return 1;
    return 0;
}

void printStudentHeader()
{
    printf("%-6s %-20s %-8s %s\n", "ID", "Name", "Dept", "CGPA");
}

void printStudent(Student s)
{
    printf("%-6d %-20s %-8s %.2f\n", s.id, s.name, s.dept, s.cgpa);
}

void addStudent()
{
    Student s;
    int i;
    if (studentCount == MAX_STUDENTS) {
        printf("Student list is full.\n");
        return;
    }
    printf("Enter student ID: ");
    s.id = readInt();
    if (s.id <= 0) {
        printf("Invalid ID.\n");
        return;
    }
    if (findStudent(s.id) != -1) {
        printf("A student with this ID already exists.\n");
        return;
    }
    printf("Enter name: ");
    readText(s.name, 50);
    printf("Enter department: ");
    readText(s.dept, 20);
    printf("Enter CGPA (0-10): ");
    s.cgpa = readFloat();
    if (strlen(s.name) == 0 || s.cgpa < 0 || s.cgpa > 10) {
        printf("Invalid details. Student not added.\n");
        return;
    }
    /* insert at the correct place so that the array stays sorted by ID */
    i = studentCount - 1;
    while (i >= 0 && students[i].id > s.id) {
        students[i + 1] = students[i];
        i--;
    }
    students[i + 1] = s;
    studentCount++;
    printf("Student registered.\n");
}

void updateStudent()
{
    int pos;
    char name[50], dept[20];
    float c;
    printf("Enter student ID to update: ");
    pos = findStudent(readInt());
    if (pos == -1) {
        printf("Student not found.\n");
        return;
    }
    printf("New name (press Enter to keep '%s'): ", students[pos].name);
    readText(name, 50);
    if (strlen(name) > 0) strcpy(students[pos].name, name);
    printf("New department (press Enter to keep '%s'): ", students[pos].dept);
    readText(dept, 20);
    if (strlen(dept) > 0) strcpy(students[pos].dept, dept);
    printf("New CGPA (-1 to keep %.2f): ", students[pos].cgpa);
    c = readFloat();
    if (c >= 0 && c <= 10) students[pos].cgpa = c;
    printf("Student updated.\n");
}

void removeStudent()
{
    int pos, i;
    printf("Enter student ID to remove: ");
    pos = findStudent(readInt());
    if (pos == -1) {
        printf("Student not found.\n");
        return;
    }
    if (hasBorrowedBooks(students[pos].id)) {
        printf("Cannot remove: student has not returned all books.\n");
        return;
    }
    for (i = pos; i < studentCount - 1; i++)
        students[i] = students[i + 1];
    studentCount--;
    printf("Student removed.\n");
}

void searchStudent()
{
    int pos;
    printf("Enter student ID: ");
    pos = findStudent(readInt());
    if (pos == -1) {
        printf("Student not found.\n");
        return;
    }
    printStudentHeader();
    printStudent(students[pos]);
}

/* ---- merge sort (used for sorted student reports) ---- */
Student temp[MAX_STUDENTS];

/* returns 1 if a must come after b.  field: 1 name, 2 department, 3 CGPA (high first) */
int comesAfter(Student a, Student b, int field)
{
    if (field == 1) return strcmp(a.name, b.name) > 0;
    if (field == 2) {
        int c = strcmp(a.dept, b.dept);
        if (c != 0) return c > 0;
        return strcmp(a.name, b.name) > 0;
    }
    return a.cgpa < b.cgpa;
}

void mergeSort(Student a[], int low, int high, int field)
{
    int mid, i, j, k;
    if (low >= high) return;
    mid = (low + high) / 2;
    mergeSort(a, low, mid, field);
    mergeSort(a, mid + 1, high, field);
    i = low; j = mid + 1; k = low;
    while (i <= mid && j <= high) {
        if (comesAfter(a[i], a[j], field)) temp[k++] = a[j++];
        else temp[k++] = a[i++];
    }
    while (i <= mid) temp[k++] = a[i++];
    while (j <= high) temp[k++] = a[j++];
    for (k = low; k <= high; k++) a[k] = temp[k];
}

void displayStudents(int field)           /* field 0 = by ID (already sorted) */
{
    static Student copy[MAX_STUDENTS];
    int i;
    if (studentCount == 0) {
        printf("No students registered.\n");
        return;
    }
    for (i = 0; i < studentCount; i++) copy[i] = students[i];
    if (field != 0) mergeSort(copy, 0, studentCount - 1, field);
    printStudentHeader();
    for (i = 0; i < studentCount; i++) printStudent(copy[i]);
}

void studentMenu()
{
    int ch;
    do {
        printf("\n--- STUDENT RECORDS ---\n");
        printf("1. Register student\n2. Update student\n3. Remove student\n");
        printf("4. Search student by ID\n5. Display (by ID)\n6. Display sorted by name\n");
        printf("7. Display sorted by department\n8. Display sorted by CGPA\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) addStudent();
        else if (ch == 2) updateStudent();
        else if (ch == 3) removeStudent();
        else if (ch == 4) searchStudent();
        else if (ch == 5) displayStudents(0);
        else if (ch == 6) displayStudents(1);
        else if (ch == 7) displayStudents(2);
        else if (ch == 8) displayStudents(3);
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

/* ================= LIBRARY MODULE ================= */

int findBookById(int id)
{
    int i;
    for (i = 0; i < bookCount; i++)
        if (books[i].id == id) return i;
    return -1;
}

int findBookByTitle(char *title)
{
    int i;
    for (i = 0; i < bookCount; i++)
        if (sameText(books[i].title, title)) return i;
    return -1;
}

int isBorrowed(int sid, int bid)          /* has this student borrowed this book? */
{
    int i;
    for (i = 0; i < issueCount; i++)
        if (issues[i].studentId == sid && issues[i].bookId == bid) return 1;
    return 0;
}

/* ---- waiting list (linked-list queue) ---- */
void enqueue(int b, int sid)
{
    ResNode *n = (ResNode *)malloc(sizeof(ResNode));
    n->studentId = sid;
    n->next = NULL;
    if (books[b].rear == NULL) books[b].front = books[b].rear = n;
    else {
        books[b].rear->next = n;
        books[b].rear = n;
    }
}

int dequeue(int b)
{
    ResNode *n = books[b].front;
    int sid = n->studentId;
    books[b].front = n->next;
    if (books[b].front == NULL) books[b].rear = NULL;
    free(n);
    return sid;
}

int inWaitingList(int b, int sid)
{
    ResNode *p;
    for (p = books[b].front; p != NULL; p = p->next)
        if (p->studentId == sid) return 1;
    return 0;
}

int waitingCount(int b)
{
    int count = 0;
    ResNode *p;
    for (p = books[b].front; p != NULL; p = p->next) count++;
    return count;
}

void freeWaitingList(int b)
{
    while (books[b].front != NULL) dequeue(b);
}

/* ---- issue and return ---- */
int issueBook(int sid, int bid)           /* returns 1 if issued */
{
    int b;
    if (findStudent(sid) == -1) {
        printf("Student %d is not registered.\n", sid);
        return 0;
    }
    b = findBookById(bid);
    if (b == -1) {
        printf("Book not found.\n");
        return 0;
    }
    if (books[b].available <= 0) {
        printf("No copy of '%s' is available.\n", books[b].title);
        return 0;
    }
    if (isBorrowed(sid, bid)) {
        printf("Student already has a copy of this book.\n");
        return 0;
    }
    if (issueCount == MAX_ISSUES) {
        printf("Issue list is full.\n");
        return 0;
    }
    books[b].available--;
    issues[issueCount].studentId = sid;
    issues[issueCount].bookId = bid;
    issueCount++;
    printf("Book '%s' issued to student %d.\n", books[b].title, sid);
    return 1;
}

/* give free copies to the students waiting, in the order they reserved */
void serveWaitingList(int b)
{
    while (books[b].available > 0 && books[b].front != NULL) {
        int sid = dequeue(b);
        if (findStudent(sid) == -1) {
            printf("Reservation of student %d skipped (not registered).\n", sid);
            continue;
        }
        if (isBorrowed(sid, books[b].id)) {
            printf("Reservation of student %d skipped (already has the book).\n", sid);
            continue;
        }
        if (issueBook(sid, books[b].id))
            printf("  (copy given from the waiting list)\n");
    }
}

void returnBook(int sid, int bid)
{
    int i, b;
    for (i = 0; i < issueCount; i++)
        if (issues[i].studentId == sid && issues[i].bookId == bid) break;
    if (i == issueCount) {
        printf("No such issued book found for this student.\n");
        return;
    }
    for (; i < issueCount - 1; i++)       /* delete the issue record */
        issues[i] = issues[i + 1];
    issueCount--;
    b = findBookById(bid);
    books[b].available++;
    printf("Book '%s' returned by student %d.\n", books[b].title, sid);
    serveWaitingList(b);
}

void reserveBook(int sid, int bid)
{
    int b;
    if (findStudent(sid) == -1) {
        printf("Student %d is not registered.\n", sid);
        return;
    }
    b = findBookById(bid);
    if (b == -1) {
        printf("Book not found.\n");
        return;
    }
    if (books[b].available > 0) {
        printf("Copies are available, no reservation needed.\n");
        return;
    }
    if (isBorrowed(sid, bid)) {
        printf("Student already has a copy of this book.\n");
        return;
    }
    if (inWaitingList(b, sid)) {
        printf("Student is already in the waiting list.\n");
        return;
    }
    enqueue(b, sid);
    printf("Reservation placed. Position in waiting list: %d\n", waitingCount(b));
}

void cancelReservation()
{
    int b, sid;
    ResNode *cur, *prev = NULL;
    printf("Enter book ID: ");
    b = findBookById(readInt());
    if (b == -1) {
        printf("Book not found.\n");
        return;
    }
    printf("Enter student ID to remove from the waiting list: ");
    sid = readInt();
    for (cur = books[b].front; cur != NULL; prev = cur, cur = cur->next)
        if (cur->studentId == sid) break;
    if (cur == NULL) {
        printf("This student is not in the waiting list.\n");
        return;
    }
    if (prev == NULL) books[b].front = cur->next;
    else prev->next = cur->next;
    if (cur == books[b].rear) books[b].rear = prev;
    free(cur);
    printf("Reservation cancelled.\n");
}

void showWaitingList(int b)
{
    ResNode *p;
    int pos = 1;
    printf("Waiting list for '%s':\n", books[b].title);
    if (books[b].front == NULL) {
        printf("  (empty)\n");
        return;
    }
    for (p = books[b].front; p != NULL; p = p->next) {
        int s = findStudent(p->studentId);
        if (s == -1) printf("  %d. Student %d (NOT REGISTERED - invalid)\n", pos, p->studentId);
        else printf("  %d. Student %d - %s\n", pos, p->studentId, students[s].name);
        pos++;
    }
}

void viewWaitingList()
{
    int b;
    printf("Enter book ID: ");
    b = findBookById(readInt());
    if (b == -1) printf("Book not found.\n");
    else showWaitingList(b);
}

/* ---- book records ---- */
void printBook(int b)
{
    printf("%-5d %-28s %-18s %5d %5d %5d\n", books[b].id, books[b].title,
           books[b].author, books[b].total, books[b].available, waitingCount(b));
}

void printBookHeader()
{
    printf("%-5s %-28s %-18s %5s %5s %5s\n", "ID", "Title", "Author", "Total", "Avail", "Wait");
}

void addBook()
{
    Book bk;
    if (bookCount == MAX_BOOKS) {
        printf("Catalog is full.\n");
        return;
    }
    printf("Enter book ID: ");
    bk.id = readInt();
    if (bk.id <= 0 || findBookById(bk.id) != -1) {
        printf("Invalid or duplicate book ID.\n");
        return;
    }
    printf("Enter title: ");
    readText(bk.title, 60);
    printf("Enter author: ");
    readText(bk.author, 40);
    printf("Enter number of copies: ");
    bk.total = readInt();
    if (strlen(bk.title) == 0 || bk.total <= 0) {
        printf("Invalid details. Book not added.\n");
        return;
    }
    bk.available = bk.total;
    bk.front = bk.rear = NULL;
    books[bookCount++] = bk;
    printf("Book added.\n");
}

void updateBook()
{
    int b, n, issued;
    char title[60], author[40];
    printf("Enter book ID to update: ");
    b = findBookById(readInt());
    if (b == -1) {
        printf("Book not found.\n");
        return;
    }
    printf("New title (press Enter to keep): ");
    readText(title, 60);
    if (strlen(title) > 0) strcpy(books[b].title, title);
    printf("New author (press Enter to keep): ");
    readText(author, 40);
    if (strlen(author) > 0) strcpy(books[b].author, author);
    printf("New total copies (-1 to keep %d): ", books[b].total);
    n = readInt();
    if (n >= 0) {
        issued = books[b].total - books[b].available;
        if (n < issued) printf("Cannot reduce: %d copies are currently issued.\n", issued);
        else {
            books[b].total = n;
            books[b].available = n - issued;
        }
    }
    printf("Book updated.\n");
    serveWaitingList(b);                  /* new copies may satisfy waiting students */
}

void removeBook()
{
    int b, i;
    printf("Enter book ID to remove: ");
    b = findBookById(readInt());
    if (b == -1) {
        printf("Book not found.\n");
        return;
    }
    if (books[b].available != books[b].total) {
        printf("Cannot remove: some copies are issued.\n");
        return;
    }
    freeWaitingList(b);
    for (i = b; i < bookCount - 1; i++)
        books[i] = books[i + 1];
    bookCount--;
    printf("Book removed.\n");
}

void displayCatalog()
{
    int i;
    if (bookCount == 0) {
        printf("Catalog is empty.\n");
        return;
    }
    printBookHeader();
    for (i = 0; i < bookCount; i++) printBook(i);
}

void searchBook()
{
    int ch, b;
    char title[60];
    printf("Search by 1. ID  2. Title : ");
    ch = readInt();
    if (ch == 1) {
        printf("Enter book ID: ");
        b = findBookById(readInt());
    } else if (ch == 2) {
        printf("Enter exact title: ");
        readText(title, 60);
        b = findBookByTitle(title);
    } else {
        printf("Invalid choice.\n");
        return;
    }
    if (b == -1) {
        printf("Book not found.\n");
        return;
    }
    printBookHeader();
    printBook(b);
}

/* insertion sort on an array of book positions, by title */
void displayBooksByTitle()
{
    int order[MAX_BOOKS], i, j, key;
    if (bookCount == 0) {
        printf("Catalog is empty.\n");
        return;
    }
    for (i = 0; i < bookCount; i++) order[i] = i;
    for (i = 1; i < bookCount; i++) {
        key = order[i];
        j = i - 1;
        while (j >= 0 && strcmp(books[order[j]].title, books[key].title) > 0) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
    printBookHeader();
    for (i = 0; i < bookCount; i++) printBook(order[i]);
}

void showIssuedBooks()
{
    int i;
    if (issueCount == 0) {
        printf("No books are currently issued.\n");
        return;
    }
    printf("%-10s %-20s %-8s %s\n", "StudentID", "Student", "BookID", "Title");
    for (i = 0; i < issueCount; i++) {
        int s = findStudent(issues[i].studentId);
        int b = findBookById(issues[i].bookId);
        printf("%-10d %-20s %-8d %s\n", issues[i].studentId, students[s].name,
               issues[i].bookId, books[b].title);
    }
}

void showMyBooks(int sid)
{
    int i, found = 0;
    for (i = 0; i < issueCount; i++)
        if (issues[i].studentId == sid) {
            int b = findBookById(issues[i].bookId);
            printf("  Book %d - %s\n", books[b].id, books[b].title);
            found = 1;
        }
    if (!found) printf("  You have no borrowed books.\n");
}

void libraryMenu()
{
    int ch, sid, bid;
    do {
        printf("\n--- LIBRARY ---\n");
        printf("1. Add book\n2. Update book\n3. Remove book\n4. Display catalog\n");
        printf("5. Search book\n6. Issue book\n7. Return book\n");
        printf("8. View waiting list of a book\n9. Cancel a reservation\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) addBook();
        else if (ch == 2) updateBook();
        else if (ch == 3) removeBook();
        else if (ch == 4) displayCatalog();
        else if (ch == 5) searchBook();
        else if (ch == 6 || ch == 7) {
            printf("Enter student ID: ");
            sid = readInt();
            printf("Enter book ID: ");
            bid = readInt();
            if (ch == 6) issueBook(sid, bid);
            else returnBook(sid, bid);
        }
        else if (ch == 8) viewWaitingList();
        else if (ch == 9) cancelReservation();
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

/* ================= COMPLAINT MODULE ================= */

/* does complaint a have higher priority than complaint b?  (equal -> earlier first) */
int higher(int a, int b)
{
    Complaint *x = &complaints[a - 1];
    Complaint *y = &complaints[b - 1];
    if (x->priority != y->priority) return x->priority > y->priority;
    return x->id < y->id;
}

void heapPush(int id)
{
    int i = heapSize++, t;
    heap[i] = id;
    while (i > 0 && higher(heap[i], heap[(i - 1) / 2])) {
        t = heap[i]; heap[i] = heap[(i - 1) / 2]; heap[(i - 1) / 2] = t;
        i = (i - 1) / 2;
    }
}

int heapPop()
{
    int top = heap[0], i = 0, t;
    heap[0] = heap[--heapSize];
    while (1) {
        int l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < heapSize && higher(heap[l], heap[best])) best = l;
        if (r < heapSize && higher(heap[r], heap[best])) best = r;
        if (best == i) break;
        t = heap[i]; heap[i] = heap[best]; heap[best] = t;
        i = best;
    }
    return top;
}

void printComplaint(Complaint c)
{
    printf("#%-3d Student %-5d %-13s %-9s %-12s %s\n", c.id, c.studentId,
           c.category, priorityNames[c.priority], statusNames[c.status], c.text);
}

void submitComplaint(int sid)
{
    Complaint c;
    int cat;
    if (findStudent(sid) == -1) {
        printf("Student %d is not registered.\n", sid);
        return;
    }
    if (complaintCount == MAX_COMPLAINTS) {
        printf("Complaint list is full.\n");
        return;
    }
    printf("Category: 1.Classroom 2.Electrical 3.Water supply 4.Laboratory 5.Library : ");
    cat = readInt();
    if (cat < 1 || cat > 5) {
        printf("Invalid category.\n");
        return;
    }
    printf("Describe the problem: ");
    readText(c.text, 100);
    if (strlen(c.text) == 0) strcpy(c.text, "No description");
    printf("Priority: 1.Low 2.Medium 3.High 4.Critical : ");
    c.priority = readInt();
    if (c.priority < 1 || c.priority > 4) {
        printf("Invalid priority.\n");
        return;
    }
    c.id = complaintCount + 1;
    c.studentId = sid;
    strcpy(c.category, categories[cat]);
    c.status = 0;
    c.inHeap = 1;
    complaints[complaintCount++] = c;
    heapPush(c.id);
    printf("Complaint registered with ID %d.\n", c.id);
}

void showMyComplaints(int sid)
{
    int i, found = 0;
    for (i = 0; i < complaintCount; i++)
        if (complaints[i].studentId == sid) {
            printComplaint(complaints[i]);
            found = 1;
        }
    if (!found) printf("  You have not submitted any complaints.\n");
}

void processNextComplaint()
{
    while (heapSize > 0) {
        int id = heapPop();
        complaints[id - 1].inHeap = 0;
        if (complaints[id - 1].status == 0) {   /* skip ones already changed by admin */
            complaints[id - 1].status = 1;
            printf("Next complaint selected and marked In Progress:\n");
            printComplaint(complaints[id - 1]);
            return;
        }
    }
    printf("No pending complaints.\n");
}

void updateComplaintStatus()
{
    int id, st;
    printf("Enter complaint ID: ");
    id = readInt();
    if (id < 1 || id > complaintCount) {
        printf("Complaint not found.\n");
        return;
    }
    printf("New status: 0.Pending 1.In Progress 2.Resolved : ");
    st = readInt();
    if (st < 0 || st > 2) {
        printf("Invalid status.\n");
        return;
    }
    complaints[id - 1].status = st;
    if (st == 0 && complaints[id - 1].inHeap == 0) {   /* back to pending: queue it again */
        heapPush(id);
        complaints[id - 1].inHeap = 1;
    }
    printf("Complaint status updated.\n");
}

/* pending complaints, highest priority first, equal priority in submission order */
void showPendingByPriority()
{
    int p, i, found = 0;
    for (p = 4; p >= 1; p--)
        for (i = 0; i < complaintCount; i++)
            if (complaints[i].priority == p && complaints[i].status == 0) {
                printComplaint(complaints[i]);
                found = 1;
            }
    if (!found) printf("No pending complaints.\n");
}

void showComplaintsByStatus()
{
    int st, i;
    for (st = 0; st <= 2; st++) {
        printf("%s:\n", statusNames[st]);
        for (i = 0; i < complaintCount; i++)
            if (complaints[i].status == st) printComplaint(complaints[i]);
    }
}

void complaintMenu()
{
    int ch;
    do {
        printf("\n--- COMPLAINTS ---\n");
        printf("1. Display pending complaints (by priority)\n");
        printf("2. Select next complaint for action\n");
        printf("3. Update complaint status\n4. Display complaints by status\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) showPendingByPriority();
        else if (ch == 2) processNextComplaint();
        else if (ch == 3) updateComplaintStatus();
        else if (ch == 4) showComplaintsByStatus();
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

/* ================= REPORTS ================= */

void summaryReport()
{
    int i, totalCopies = 0, availCopies = 0, waiting = 0, c[3] = {0, 0, 0};
    for (i = 0; i < bookCount; i++) {
        totalCopies += books[i].total;
        availCopies += books[i].available;
        waiting += waitingCount(i);
    }
    for (i = 0; i < complaintCount; i++) c[complaints[i].status]++;
    printf("Registered students : %d\n", studentCount);
    printf("Book titles         : %d\n", bookCount);
    printf("Total copies        : %d\n", totalCopies);
    printf("Available copies    : %d\n", availCopies);
    printf("Issued copies       : %d\n", issueCount);
    printf("Reservations waiting: %d\n", waiting);
    printf("Complaints          : %d pending, %d in progress, %d resolved\n", c[0], c[1], c[2]);
}

void showAvailableBooks()
{
    int i, found = 0;
    for (i = 0; i < bookCount; i++)
        if (books[i].available > 0) {
            if (!found) printBookHeader();
            printBook(i);
            found = 1;
        }
    if (!found) printf("No book is available right now.\n");
}

void showAllWaitingLists()
{
    int i, found = 0;
    for (i = 0; i < bookCount; i++)
        if (books[i].front != NULL) {
            showWaitingList(i);
            found = 1;
        }
    if (!found) printf("No reservations.\n");
}

void reportMenu()
{
    int ch;
    do {
        printf("\n--- REPORTS ---\n");
        printf("1. Summary\n2. Available books\n3. Issued books\n4. All waiting lists\n");
        printf("5. Books sorted by title\n6. Students sorted by name\n");
        printf("7. Students sorted by CGPA\n8. Pending complaints by priority\n");
        printf("9. Complaints by status\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) summaryReport();
        else if (ch == 2) showAvailableBooks();
        else if (ch == 3) showIssuedBooks();
        else if (ch == 4) showAllWaitingLists();
        else if (ch == 5) displayBooksByTitle();
        else if (ch == 6) displayStudents(1);
        else if (ch == 7) displayStudents(3);
        else if (ch == 8) showPendingByPriority();
        else if (ch == 9) showComplaintsByStatus();
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

/* ================= FILE HANDLING ================= */

void saveData()
{
    FILE *f;
    int i;
    ResNode *p;

    f = fopen("students.txt", "w");
    if (f != NULL) {
        for (i = 0; i < studentCount; i++)
            fprintf(f, "%d|%s|%s|%.2f\n", students[i].id, students[i].name,
                    students[i].dept, students[i].cgpa);
        fclose(f);
    }
    f = fopen("books.txt", "w");
    if (f != NULL) {
        for (i = 0; i < bookCount; i++)
            fprintf(f, "%d|%s|%s|%d|%d\n", books[i].id, books[i].title,
                    books[i].author, books[i].total, books[i].available);
        fclose(f);
    }
    f = fopen("issues.txt", "w");
    if (f != NULL) {
        for (i = 0; i < issueCount; i++)
            fprintf(f, "%d %d\n", issues[i].studentId, issues[i].bookId);
        fclose(f);
    }
    f = fopen("reservations.txt", "w");
    if (f != NULL) {
        for (i = 0; i < bookCount; i++)
            for (p = books[i].front; p != NULL; p = p->next)
                fprintf(f, "%d %d\n", books[i].id, p->studentId);
        fclose(f);
    }
    f = fopen("complaints.txt", "w");
    if (f != NULL) {
        for (i = 0; i < complaintCount; i++)
            fprintf(f, "%d|%d|%s|%s|%d|%d\n", complaints[i].id, complaints[i].studentId,
                    complaints[i].category, complaints[i].text,
                    complaints[i].priority, complaints[i].status);
        fclose(f);
    }
    printf("Data saved.\n");
}

void loadData()
{
    FILE *f;
    char line[300];
    int a, b;

    f = fopen("students.txt", "r");
    if (f != NULL) {
        while (fgets(line, 300, f) != NULL && studentCount < MAX_STUDENTS) {
            Student s;
            if (sscanf(line, "%d|%49[^|]|%19[^|]|%f", &s.id, s.name, s.dept, &s.cgpa) == 4)
                students[studentCount++] = s;
        }
        fclose(f);
    }
    f = fopen("books.txt", "r");
    if (f != NULL) {
        while (fgets(line, 300, f) != NULL && bookCount < MAX_BOOKS) {
            Book bk;
            if (sscanf(line, "%d|%59[^|]|%39[^|]|%d|%d", &bk.id, bk.title, bk.author,
                       &bk.total, &bk.available) == 5) {
                bk.front = bk.rear = NULL;
                books[bookCount++] = bk;
            }
        }
        fclose(f);
    }
    f = fopen("issues.txt", "r");
    if (f != NULL) {
        while (fscanf(f, "%d %d", &a, &b) == 2 && issueCount < MAX_ISSUES) {
            issues[issueCount].studentId = a;
            issues[issueCount].bookId = b;
            issueCount++;
        }
        fclose(f);
    }
    f = fopen("reservations.txt", "r");
    if (f != NULL) {
        while (fscanf(f, "%d %d", &a, &b) == 2) {   /* a = book ID, b = student ID */
            int pos = findBookById(a);
            if (pos != -1) enqueue(pos, b);
        }
        fclose(f);
    }
    f = fopen("complaints.txt", "r");
    if (f != NULL) {
        while (fgets(line, 300, f) != NULL && complaintCount < MAX_COMPLAINTS) {
            Complaint c;
            if (sscanf(line, "%d|%d|%19[^|]|%99[^|]|%d|%d", &c.id, &c.studentId, c.category,
                       c.text, &c.priority, &c.status) == 6) {
                c.inHeap = 0;
                complaints[complaintCount++] = c;
                if (c.status == 0) {                /* rebuild the priority queue */
                    complaints[complaintCount - 1].inHeap = 1;
                    heapPush(c.id);
                }
            }
        }
        fclose(f);
    }
}

/* ================= MAIN MENUS ================= */

void adminMenu()
{
    int ch;
    do {
        printf("\n===== ADMIN MENU =====\n");
        printf("1. Student records\n2. Library\n3. Complaints\n4. Reports\n");
        printf("5. Save data\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) studentMenu();
        else if (ch == 2) libraryMenu();
        else if (ch == 3) complaintMenu();
        else if (ch == 4) reportMenu();
        else if (ch == 5) saveData();
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

void studentPortal()
{
    int sid, pos, ch;
    printf("Enter your student ID: ");
    sid = readInt();
    pos = findStudent(sid);
    if (pos == -1) {
        printf("Student not found. Please contact the administrator.\n");
        return;
    }
    printf("Welcome, %s!\n", students[pos].name);
    do {
        printf("\n===== STUDENT MENU =====\n");
        printf("1. View book catalog\n2. Search a book\n3. Request a book\n");
        printf("4. My borrowed books\n5. Submit complaint\n6. Check my complaints\n0. Back\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) displayCatalog();
        else if (ch == 2) searchBook();
        else if (ch == 3) {
            int bid, b;
            printf("Enter book ID: ");
            bid = readInt();
            b = findBookById(bid);
            if (b == -1) printf("Book not found.\n");
            else if (books[b].available > 0) issueBook(sid, bid);
            else {
                printf("No copy available. Join the waiting list? (1 = yes, 0 = no): ");
                if (readInt() == 1) reserveBook(sid, bid);
            }
        }
        else if (ch == 4) showMyBooks(sid);
        else if (ch == 5) submitComplaint(sid);
        else if (ch == 6) showMyComplaints(sid);
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
}

int main()
{
    int ch;
    loadData();
    do {
        printf("\n========== CAMPUSASSIST ==========\n");
        printf("1. Administrator\n2. Student\n0. Save and Exit\n");
        printf("Choice: ");
        ch = readInt();
        if (ch == 1) adminMenu();
        else if (ch == 2) studentPortal();
        else if (ch != 0) printf("Invalid choice.\n");
    } while (ch != 0);
    saveData();
    printf("Goodbye!\n");
    return 0;
    
getchar();
getchar();    
}
