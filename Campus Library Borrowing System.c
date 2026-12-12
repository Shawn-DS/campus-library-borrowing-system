/*
 * ============================================================================
 * Program   : Campus Library Borrowing System (CST103 Lab Report)
 * Group No. : Group 10
 * Members   : Shawn Lim Jing Han (CST2609106)
 *             Tan Zheng Hong (CST2609107)
 *             Lai Wen Hao (CST2609105)
 *             Makhmudov Mehrojbek Mansur Ugli (CST2609221)
 *             Soo Ke Zhen (CYS2602045)
 * Purpose   : Manage library books, member registrations, borrowing, returns,
 *             and fine payments using arrays of structures in memory.
 * Note      : File I/O is not required; records exist while the program runs.
 * ============================================================================
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>

/*
 * Ethics (Transparency & Fairness):
 * Use named constants instead of hidden hardcoded values for storage limits,
 * copy limits, loan period, daily fine rate, and payment validation thresholds.
 */
#define MAX_BOOKS    30
#define MAX_MEMBERS  20
#define MAX_BORROW   3
#define MIN_COPIES   1
#define MAX_COPIES   10
#define MIN_DAYS     1
#define MAX_DAYS     365
#define LOAN_DAYS    14
#define FINE_PER_DAY 0.50
#define MIN_PAYMENT  0.01
#define FINE_EPSILON 0.00001

#define ID_LEN       20
#define TITLE_LEN    60
#define NAME_LEN     50

/* Structure representing a single book record */
typedef struct {
    char id[ID_LEN];
    char title[TITLE_LEN];
    char author[NAME_LEN];
    int totalCopies;
    int availableCopies;
} Book;

/* Structure representing a registered library member */
typedef struct {
    char id[ID_LEN];
    char name[NAME_LEN];
    char borrowedBooks[MAX_BORROW][ID_LEN];
    int borrowedCount;
    double fine;
} Member;

/* Utilities function prototypes make the program more maintainable,clean and readable */
void clearLineBuffer(void);
void readString(const char *prompt, char *buffer, int size);
int readInt(const char *prompt, int min, int max);
double readDouble(const char *prompt);
int containsIgnoreCase(const char *text, const char *keyword);
int findBookById(const Book books[], int bookCount, const char *id);
int findMemberById(const Member members[], int memberCount, const char *id);
int hasBorrowedBook(const Member *member, const char *bookId);
double calculateFine(int daysKept);
void initSampleBooks(Book books[], int *bookCount);
void displayMenu(void);

/* System operation function prototypes */
void addBook(Book books[], int *bookCount);
void registerMember(Member members[], int *memberCount);
void displayAllBooks(const Book books[], int bookCount);
void searchBook(const Book books[], int bookCount);
void borrowBook(Book books[], int bookCount, Member members[], int memberCount);
void returnBook(Book books[], int bookCount, Member members[], int memberCount);
void viewMemberDetails(const Book books[], int bookCount, const Member members[], int memberCount);
void payFine(Member members[], int memberCount);

/*
 * Author: Lai Wen Hao
 * Entry point: pre-loads sample books and repeats the main menu until Exit.
 */
int main(void) {
    Book books[MAX_BOOKS];
    Member members[MAX_MEMBERS];
    int bookCount = 0;
    int memberCount = 0;
    int choice;

    initSampleBooks(books, &bookCount);

    do {
        displayMenu();
        choice = readInt("Enter your choice: ", 0, 8);
        printf("\n");

        switch (choice) {
            case 1:
                addBook(books, &bookCount);
                break;
            case 2:
                registerMember(members, &memberCount);
                break;
            case 3:
                displayAllBooks(books, bookCount);
                break;
            case 4:
                searchBook(books, bookCount);
                break;
            case 5:
                borrowBook(books, bookCount, members, memberCount);
                break;
            case 6:
                returnBook(books, bookCount, members, memberCount);
                break;
            case 7:
                viewMemberDetails(books, bookCount, members, memberCount);
                break;
            case 8:
                payFine(members, memberCount);
                break;
            case 0:
                /* Ethics (Transparency): clear closing message on exit */
                printf("Thank you for using Campus Library Borrowing System.\n");
                printf("Goodbye!\n");
                break;
        }
    } while (choice != 0);

    return 0;
}

/*
 * Author: Soo Ke Zhen
 * Drains leftover characters up to newline when input exceeds buffer size.
 */
void clearLineBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard remaining characters on the current line */
    }
}

/*
 * Author: Soo Ke Zhen
 * Reads a non-empty string safely and trims leading/trailing whitespace.
 * Ethics: Prevents empty fields and buffer overflows from invalid user input.
 */
void readString(const char *prompt, char *buffer, int size) {
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, size, stdin) == NULL) {
            buffer[0] = '\0';
            return;
        }

        /* Flush extra characters if the line was longer than buffer size */
        if (strchr(buffer, '\n') == NULL) {
            clearLineBuffer();
        }

        /* Trim leading whitespace */
        int start = 0;
        while (buffer[start] != '\0' && isspace((unsigned char)buffer[start])) {
            start++;
        }

        /* Trim trailing whitespace */
        int len = (int)strlen(buffer + start);
        while (len > 0 && isspace((unsigned char)buffer[start + len - 1])) {
            len--;
        }

        if (len > 0) {
            memmove(buffer, buffer + start, (size_t)len);
            buffer[len] = '\0';
            return;
        } else {
            printf("Input cannot be empty. Please try again.\n");
        }
    }
}

/*
 * Author: Makhmudov Mehrojbek Mansur Ugli
 * Reads a validated integer within [min, max], rejecting non-numeric input.
 * Ethics: Input validation prevents runtime errors and corrupted records.
 */
int readInt(const char *prompt, int min, int max) {
    char line[128];
    int value;
    char extra;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            return min;
        }

        if (strchr(line, '\n') == NULL) {
            clearLineBuffer();
        }

        /* Ensure the line contains exactly one integer with no trailing text */
        if (sscanf(line, " %d %c", &value, &extra) != 1) {
            printf("Invalid input. Please enter a whole number.\n");
        } else if (value < min || value > max) {
            printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
        } else {
            return value;
        }
    }
}

/*
 * Author: Soo Ke Zhen
 * Reads a validated floating-point number, rejecting letters and junk text.
 */
double readDouble(const char *prompt) {
    char line[128];
    double value;
    char extra;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            return 0.0;
        }

        if (strchr(line, '\n') == NULL) {
            clearLineBuffer();
        }

        if (sscanf(line, " %lf %c", &value, &extra) != 1) {
            printf("Invalid input. Please enter a valid number.\n");
        } else {
            return value;
        }
    }
}

/*
 * Author: Tan Zheng Hong
 * Checks whether keyword appears in text (case-insensitive partial match).
 */
int containsIgnoreCase(const char *text, const char *keyword) {
    char lowerText[TITLE_LEN];
    char lowerKey[TITLE_LEN];
    size_t i;

    for (i = 0; i < sizeof(lowerText) - 1 && text[i] != '\0'; i++) {
        lowerText[i] = (char)tolower((unsigned char)text[i]);
    }
    lowerText[i] = '\0';

    for (i = 0; i < sizeof(lowerKey) - 1 && keyword[i] != '\0'; i++) {
        lowerKey[i] = (char)tolower((unsigned char)keyword[i]);
    }
    lowerKey[i] = '\0';

    return strstr(lowerText, lowerKey) != NULL;
}

/*
 * Author: Tan Zheng Hong
 * Searches books by exact Book ID and returns its index, or -1 if not found.
 */
int findBookById(const Book books[], int bookCount, const char *id) {
    for (int i = 0; i < bookCount; i++) {
        if (strcmp(books[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Author: Lai Wen Hao
 * Searches members by exact Member ID and returns index, or -1 if not found.
 */
int findMemberById(const Member members[], int memberCount, const char *id) {
    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Author: Shawn Lim Jing Han
 * Checks via pointer whether the member already has a specific book on loan.
 */
int hasBorrowedBook(const Member *member, const char *bookId) {
    for (int i = 0; i < member->borrowedCount; i++) {
        if (strcmp(member->borrowedBooks[i], bookId) == 0) {
            return 1;
        }
    }
    return 0;
}

/*
 * Author: Makhmudov Mehrojbek Mansur Ugli
 * Calculates late return fine based on days kept.
 * Ethics (Fairness): No fine if returned within LOAN_DAYS; never negative.
 */
double calculateFine(int daysKept) {
    if (daysKept <= LOAN_DAYS) {
        return 0.0;
    }
    return (daysKept - LOAN_DAYS) * FINE_PER_DAY;
}

/*
 * Author: Shawn Lim Jing Han
 * Pre-loads 5 sample books at startup to make testing easier.
 */
void initSampleBooks(Book books[], int *bookCount) {
    const Book samples[] = {
        {"B1001", "Thomas Calculus",                  "Thomas",    3, 3},
        {"B1002", "Discrete Math",                    "Rosen",     1, 1},
        {"B1003", "C Programming Language",           "Kernighan", 4, 4},
        {"B1004", "Information System",               "Laudon",    2, 2},
        {"B1005", "Introduction to Computer Science", "Forouzan",  5, 5}
    };
    int count = (int)(sizeof(samples) / sizeof(samples[0]));

    for (int i = 0; i < count && *bookCount < MAX_BOOKS; i++) {
        books[*bookCount] = samples[i];
        (*bookCount)++;
    }
}

/*
 * Author: Lai Wen Hao
 * Prints the main menu options clearly for the user.
 */
void displayMenu(void) {
    printf("\n======================================\n");
    printf("   CAMPUS LIBRARY BORROWING SYSTEM\n");
    printf("======================================\n");
    printf("1. Add New Book\n");
    printf("2. Register New Member\n");
    printf("3. Display All Books\n");
    printf("4. Search Book\n");
    printf("5. Borrow Book\n");
    printf("6. Return Book\n");
    printf("7. View Member Details\n");
    printf("8. Pay Fine\n");
    printf("0. Exit\n");
    printf("--------------------------------------\n");
}

/*
 * Author: Shawn Lim Jing Han
 * Operation 1: Adds a new book after checking capacity, duplicate ID, and copies.
 * Ethics: Prevents duplicate records and enforces valid positive copy counts.
 */
void addBook(Book books[], int *bookCount) {
    char id[ID_LEN];

    if (*bookCount >= MAX_BOOKS) {
        printf("Book storage is full. Cannot add more books.\n");
        return;
    }

    readString("Enter Book ID: ", id, sizeof(id));
    if (findBookById(books, *bookCount, id) != -1) {
        printf("Error: Book ID already exists.\n");
        return;
    }

    Book *newBook = &books[*bookCount];
    strcpy(newBook->id, id);
    readString("Enter Title: ", newBook->title, sizeof(newBook->title));
    readString("Enter Author: ", newBook->author, sizeof(newBook->author));

    int copies = readInt("Enter Number of Copies (1-10): ", MIN_COPIES, MAX_COPIES);
    newBook->totalCopies = copies;
    newBook->availableCopies = copies;
    (*bookCount)++;

    printf("\nBook successfully added!\n");
}

/*
 * Author: Lai Wen Hao
 * Operation 2: Registers a new member while blocking duplicate IDs and overflow.
 */
void registerMember(Member members[], int *memberCount) {
    char id[ID_LEN];

    if (*memberCount >= MAX_MEMBERS) {
        printf("Member storage is full. Cannot register more members.\n");
        return;
    }

    readString("Enter Member ID: ", id, sizeof(id));
    if (findMemberById(members, *memberCount, id) != -1) {
        printf("Error: Member ID already exists.\n");
        return;
    }

    Member *newMember = &members[*memberCount];
    strcpy(newMember->id, id);
    readString("Enter Member Name: ", newMember->name, sizeof(newMember->name));
    newMember->borrowedCount = 0;
    newMember->fine = 0.0;
    (*memberCount)++;

    printf("\nMember successfully registered!\n");
}

/*
 * Author: Tan Zheng Hong
 * Operation 3: Displays all books in an aligned table with availability counts.
 */
void displayAllBooks(const Book books[], int bookCount) {
    if (bookCount == 0) {
        printf("No books available in the library.\n");
        return;
    }

    printf("======================================================================\n");
    printf("                          LIST OF ALL BOOKS\n");
    printf("======================================================================\n");
    printf("%-8s %-34s %-20s %s\n", "ID", "Title", "Author", "Avail");
    printf("----------------------------------------------------------------------\n");

    for (int i = 0; i < bookCount; i++) {
        printf("%-8s %-34s %-20s %d/%d\n",
               books[i].id,
               books[i].title,
               books[i].author,
               books[i].availableCopies,
               books[i].totalCopies);
    }

    printf("----------------------------------------------------------------------\n");
    printf("Total Books: %d\n", bookCount);
}

/*
 * Author: Tan Zheng Hong
 * Operation 4: Searches books by exact Book ID or case-insensitive title keyword.
 */
void searchBook(const Book books[], int bookCount) {
    if (bookCount == 0) {
        printf("No books available to search.\n");
        return;
    }

    printf("Search by: 1. Book ID  2. Title keyword\n");
    int option = readInt("Enter choice: ", 1, 2);

    char query[TITLE_LEN];
    if (option == 1) {
        readString("Enter Book ID: ", query, sizeof(query));
    } else {
        readString("Enter keyword: ", query, sizeof(query));
    }

    int found = 0;
    for (int i = 0; i < bookCount; i++) {
        int matched = 0;
        if (option == 1) {
            matched = (strcmp(books[i].id, query) == 0);
        } else {
            matched = containsIgnoreCase(books[i].title, query);
        }

        if (matched) {
            printf("%-8s %-34s %-20s %d/%d\n",
                   books[i].id,
                   books[i].title,
                   books[i].author,
                   books[i].availableCopies,
                   books[i].totalCopies);
            found++;
        }
    }

    if (found == 0) {
        printf("No matching book found.\n");
    } else {
        printf("%d book(s) found.\n", found);
    }
}

/*
 * Author: Shawn Lim Jing Han
 * Operation 5: Validates member & book eligibility and records a book loan.
 * Ethics (Privacy & Fairness): Shows only needed borrowing status and enforces fair rules.
 */
void borrowBook(Book books[], int bookCount, Member members[], int memberCount) {
    char memberId[ID_LEN];
    char bookId[ID_LEN];

    readString("Enter Member ID: ", memberId, sizeof(memberId));
    int memberIdx = findMemberById(members, memberCount, memberId);
    if (memberIdx == -1) {
        printf("Error: Member ID not found.\n");
        return;
    }

    Member *member = &members[memberIdx];
    /* Ethics (Privacy): Display only name and current loan count needed here */
    printf("Member Name: %s\n", member->name);
    printf("Books borrowed: %d of %d\n", member->borrowedCount, MAX_BORROW);

    if (member->fine > 0.0) {
        printf("Borrowing denied: Member has an outstanding fine of RM %.2f.\n", member->fine);
        return;
    }

    if (member->borrowedCount >= MAX_BORROW) {
        printf("Borrowing denied: Member has reached the limit of %d books.\n", MAX_BORROW);
        return;
    }

    readString("\nEnter Book ID to borrow: ", bookId, sizeof(bookId));
    int bookIdx = findBookById(books, bookCount, bookId);
    if (bookIdx == -1) {
        printf("Error: Book ID not found.\n");
        return;
    }

    Book *book = &books[bookIdx];
    if (book->availableCopies <= 0) {
        printf("Sorry, no copies of \"%s\" are available.\n", book->title);
        return;
    }

    if (hasBorrowedBook(member, book->id)) {
        printf("Borrowing denied: Member has already borrowed \"%s\".\n", book->title);
        return;
    }

    /* Update member loan list and decrement available copies */
    strcpy(member->borrowedBooks[member->borrowedCount], book->id);
    member->borrowedCount++;
    book->availableCopies--;

    /* Ethics (Transparency): Inform user clearly of successful loan and period */
    printf("\"%s\" successfully borrowed.\n", book->title);
    printf("Loan period: %d days.\n", LOAN_DAYS);
}

/*
 * Author: Makhmudov Mehrojbek Mansur Ugli
 * Operation 6: Processes a book return, calculates any late fine, and updates copies.
 * Ethics (Transparency & Fairness): Shows late days and exact fine charged.
 */
void returnBook(Book books[], int bookCount, Member members[], int memberCount) {
    char memberId[ID_LEN];

    readString("Enter Member ID: ", memberId, sizeof(memberId));
    int memberIdx = findMemberById(members, memberCount, memberId);
    if (memberIdx == -1) {
        printf("Error: Member ID not found.\n");
        return;
    }

    Member *member = &members[memberIdx];
    printf("Member Name: %s\n", member->name);

    if (member->borrowedCount == 0) {
        printf("No borrowed books to return.\n");
        return;
    }

    printf("Borrowed Books:\n");
    for (int i = 0; i < member->borrowedCount; i++) {
        int bookIdx = findBookById(books, bookCount, member->borrowedBooks[i]);
        const char *title = (bookIdx != -1) ? books[bookIdx].title : "Unknown Title";
        printf("%d. %s %s\n", i + 1, member->borrowedBooks[i], title);
    }

    int bookChoice = readInt("Select book number to return: ", 1, member->borrowedCount);
    int daysKept = readInt("Enter number of days kept (1-365): ", MIN_DAYS, MAX_DAYS);

    double fine = calculateFine(daysKept);
    member->fine += fine;

    if (daysKept > LOAN_DAYS) {
        printf("\nBook returned %d day(s) late.\n", daysKept - LOAN_DAYS);
        printf("Fine charged: RM %.2f\n", fine);
    } else {
        printf("\nBook returned on time. No fine charged.\n");
    }
    printf("Outstanding fine: RM %.2f\n", member->fine);

    /* Restore available copy for the returned book */
    int returnIdx = bookChoice - 1;
    int bookIdx = findBookById(books, bookCount, member->borrowedBooks[returnIdx]);
    if (bookIdx != -1 && books[bookIdx].availableCopies < books[bookIdx].totalCopies) {
        books[bookIdx].availableCopies++;
    }

    /* Remove returned book from the member's list by shifting remaining entries left */
    for (int i = returnIdx; i < member->borrowedCount - 1; i++) {
        strcpy(member->borrowedBooks[i], member->borrowedBooks[i + 1]);
    }
    member->borrowedCount--;
    member->borrowedBooks[member->borrowedCount][0] = '\0';
}

/*
 * Author: Makhmudov Mehrojbek Mansur Ugli
 * Operation 7: Displays a member's borrowed books, loan count, and fine status.
 * Ethics (Privacy): Displays only member records relevant to library status.
 */
void viewMemberDetails(const Book books[], int bookCount, const Member members[], int memberCount) {
    char memberId[ID_LEN];

    readString("Enter Member ID: ", memberId, sizeof(memberId));
    int memberIdx = findMemberById(members, memberCount, memberId);
    if (memberIdx == -1) {
        printf("Error: Member ID not found.\n");
        return;
    }

    const Member *member = &members[memberIdx];
    printf("Member Name: %s\n", member->name);
    printf("Borrowed Books:\n");

    if (member->borrowedCount == 0) {
        printf("None\n");
    } else {
        for (int i = 0; i < member->borrowedCount; i++) {
            int bookIdx = findBookById(books, bookCount, member->borrowedBooks[i]);
            const char *title = (bookIdx != -1) ? books[bookIdx].title : "Unknown Title";
            printf("%d. %s %s\n", i + 1, member->borrowedBooks[i], title);
        }
    }

    printf("Total Borrowed: %d of %d\n", member->borrowedCount, MAX_BORROW);
    printf("Outstanding Fine: RM %.2f\n", member->fine);

    if (member->fine > 0.0) {
        printf("\nNote: Borrowing is blocked until the fine is fully paid.\n");
    }
}

/*
 * Author: Soo Ke Zhen
 * Operation 8: Accepts validated fine payment without exceeding outstanding fine.
 * Ethics (Privacy & Fairness): Shows only fine amount; blocks overpayment or <= 0.
 */
void payFine(Member members[], int memberCount) {
    char memberId[ID_LEN];

    readString("Enter Member ID: ", memberId, sizeof(memberId));
    int memberIdx = findMemberById(members, memberCount, memberId);
    if (memberIdx == -1) {
        printf("Error: Member ID not found.\n");
        return;
    }

    Member *member = &members[memberIdx];
    printf("Outstanding fine: RM %.2f\n", member->fine);

    if (member->fine <= 0.0) {
        printf("No outstanding fine to pay.\n");
        return;
    }

    double payment;
    while (1) {
        payment = readDouble("Enter payment amount (RM): ");
        if (payment <= 0.0) {
            printf("Invalid amount. Payment must be greater than RM 0.00.\n");
        } else if (payment < MIN_PAYMENT) {
            printf("Invalid amount. Minimum payment is RM %.2f.\n", MIN_PAYMENT);
        } else if (payment > member->fine + FINE_EPSILON) {
            printf("Invalid amount. Payment cannot exceed RM %.2f.\n", member->fine);
        } else {
            /* Ensure payment has at most 2 decimal places (whole cents) */
            double cents = payment * 100.0;
            long long wholeCents = (long long)(cents + 0.5);
            double diff = cents - (double)wholeCents;
            if (diff < 0.0) {
                diff = -diff;
            }

            if (diff > FINE_EPSILON) {
                printf("Invalid amount. Please enter up to 2 decimal places.\n");
            } else {
                break;
            }
        }
    }

    member->fine -= payment;
    /* Clamp tiny floating-point residue so RM 0.00 never shows as -0.00 or blocks loans */
    if (member->fine < FINE_EPSILON) {
        member->fine = 0.0;
    }

    printf("\nPayment received.\n");
    printf("Outstanding fine: RM %.2f\n", member->fine);
}
