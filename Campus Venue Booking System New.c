#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_VENUES 50
#define MAX_BOOKINGS 200
#define VENUE_FILE "venues.dat"
#define BOOKING_FILE "bookings.dat"

/* Data Structures */
typedef struct {
    int venueID;
    char name[50];
    char location[50];
    int capacity;
} Venue;

typedef struct {
    int bookingID;
    int venueID;
    char eventName[60];
    char organizer[50];
    char date[15];     // Strictly validated format: DD-MM-YYYY
    char timeSlot[20]; // Morning, Afternoon, Evening
    int expectedAttendees;
} Booking;

/* Global Arrays, Counters & Monotonic ID Trackers */
Venue venues[MAX_VENUES];
int venueCount = 0;
int nextVenueID = 101;

Booking bookings[MAX_BOOKINGS];
int bookingCount = 0;
int nextBookingID = 1001;

/* Function Prototypes */
void loadData(void);
void initDefaultVenues(void);
void saveData(void);

void clearInputBuffer(void);
void readString(char *buffer, size_t size);
int strCaseCmp(const char *s1, const char *s2);
int isValidDate(const char *dateStr);

void addVenue(void);
void viewVenues(void);
void editVenue(void);
void deleteVenue(void);
int findVenueIndex(int venueID);
int findVenueByName(const char *name);
int selectVenue(const char *prompt);

void bookEvent(void);
void viewBookings(void);
void searchBookingsByDate(void);
void cancelBooking(void);
int isConflict(int venueID, const char *date, const char *timeSlot);

/* Main Menu */
int main(void) {
    int choice;
    loadData();

    while (1) {
        printf("\n====================================================\n");
        printf("       CAMPUS EVENT & VENUE BOOKING SYSTEM\n");
        printf("====================================================\n");
        printf(" 1. View All Venues\n");
        printf(" 2. Add New Campus Venue\n");
        printf(" 3. Edit an Existing Venue\n");
        printf(" 4. Delete a Venue\n");
        printf(" 5. Book a Venue for an Event\n");
        printf(" 6. View All Event Bookings\n");
        printf(" 7. Search Events by Date\n");
        printf(" 8. Cancel an Event Booking\n");
        printf(" 0. Exit & Save\n");
        printf("====================================================\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("\n[Error] Invalid input. Please enter a number.\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: viewVenues(); break;
            case 2: addVenue(); break;
            case 3: editVenue(); break;
            case 4: deleteVenue(); break;
            case 5: bookEvent(); break;
            case 6: viewBookings(); break;
            case 7: searchBookingsByDate(); break;
            case 8: cancelBooking(); break;
            case 0:
                saveData();
                printf("\nAll records saved successfully. Exiting...\n");
                return 0;
            default:
                printf("\n[Error] Invalid option. Choose between 0 and 8.\n");
        }
    }
    return 0;
}

/* =========================================================================
   Utility & Validation Functions
   ========================================================================= */

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* Safe string reader: strips newline OR flushes stdin if input exceeded buffer */
void readString(char *buffer, size_t size) {
    if (fgets(buffer, (int)size, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        } else {
            /* User typed more characters than buffer holds; clear leftovers */
            clearInputBuffer();
        }
    } else {
        buffer[0] = '\0';
        clearInputBuffer();
    }
}

/* Portable, standard C case-insensitive string comparison (replaces strcasecmp) */
int strCaseCmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        int c1 = tolower((unsigned char)*s1);
        int c2 = tolower((unsigned char)*s2);
        if (c1 != c2) {
            return c1 - c2;
        }
        s1++;
        s2++;
    }
    return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}

/* Strictly validates DD-MM-YYYY format and calendar rules (including leap years) */
int isValidDate(const char *dateStr) {
    if (strlen(dateStr) != 10) return 0;
    if (dateStr[2] != '-' || dateStr[5] != '-') return 0;

    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) continue;
        if (!isdigit((unsigned char)dateStr[i])) return 0;
    }

    int day   = (dateStr[0] - '0') * 10 + (dateStr[1] - '0');
    int month = (dateStr[3] - '0') * 10 + (dateStr[4] - '0');
    int year  = (dateStr[6] - '0') * 1000 + (dateStr[7] - '0') * 100 +
                (dateStr[8] - '0') * 10 + (dateStr[9] - '0');

    if (year < 2000 || year > 2100) return 0;
    if (month < 1 || month > 12) return 0;

    int daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (isLeap) {
        daysInMonth[2] = 29;
    }

    if (day < 1 || day > daysInMonth[month]) return 0;
    return 1;
}

/* =========================================================================
   File Handling: Load & Save
   ========================================================================= */

void loadData(void) {
    int venueFileExists = 0;
    FILE *vf = fopen(VENUE_FILE, "rb");
    if (vf != NULL) {
        venueFileExists = 1;
        if (fread(&venueCount, sizeof(int), 1, vf) != 1 ||
            venueCount < 0 || venueCount > MAX_VENUES) {
            venueCount = 0;
            venueFileExists = 0;
        } else if (fread(venues, sizeof(Venue), venueCount, vf) != (size_t)venueCount) {
            venueCount = 0;
            venueFileExists = 0;
        } else {
            /* Read persistent nextVenueID if present; otherwise compute from max */
            if (fread(&nextVenueID, sizeof(int), 1, vf) != 1) {
                nextVenueID = 101;
            }
        }
        fclose(vf);
    }

    /* Ensure nextVenueID is always greater than any loaded venue ID */
    for (int i = 0; i < venueCount; i++) {
        if (venues[i].venueID >= nextVenueID) {
            nextVenueID = venues[i].venueID + 1;
        }
    }

    /* Initialize default venues only on first run (when venues.dat doesn't exist) */
    if (!venueFileExists) {
        initDefaultVenues();
    }

    FILE *bf = fopen(BOOKING_FILE, "rb");
    if (bf != NULL) {
        if (fread(&bookingCount, sizeof(int), 1, bf) != 1 ||
            bookingCount < 0 || bookingCount > MAX_BOOKINGS) {
            bookingCount = 0;
        } else if (fread(bookings, sizeof(Booking), bookingCount, bf) != (size_t)bookingCount) {
            bookingCount = 0;
        } else {
            /* Read persistent nextBookingID if present; otherwise compute from max */
            if (fread(&nextBookingID, sizeof(int), 1, bf) != 1) {
                nextBookingID = 1001;
            }
        }
        fclose(bf);
    }

    /* Ensure nextBookingID is always greater than any loaded booking ID */
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].bookingID >= nextBookingID) {
            nextBookingID = bookings[i].bookingID + 1;
        }
    }
}

void initDefaultVenues(void) {
    Venue defaults[] = {
        {101, "Auditorium", "Main Academic Block", 500},
        {102, "EE Garden", "Electrical Engineering Dept", 150},
        {103, "Badminton Court-side Garden", "Sports Complex", 100},
        {104, "Futsal Court", "Sports Complex", 200}
    };

    int count = (int)(sizeof(defaults) / sizeof(defaults[0]));
    for (int i = 0; i < count && venueCount < MAX_VENUES; i++) {
        if (findVenueByName(defaults[i].name) != -1) continue;

        Venue v = defaults[i];
        v.venueID = nextVenueID++;
        venues[venueCount++] = v;
    }
    saveData();
}

void saveData(void) {
    FILE *vf = fopen(VENUE_FILE, "wb");
    if (vf != NULL) {
        fwrite(&venueCount, sizeof(int), 1, vf);
        fwrite(venues, sizeof(Venue), venueCount, vf);
        fwrite(&nextVenueID, sizeof(int), 1, vf);
        fclose(vf);
    }

    FILE *bf = fopen(BOOKING_FILE, "wb");
    if (bf != NULL) {
        fwrite(&bookingCount, sizeof(int), 1, bf);
        fwrite(bookings, sizeof(Booking), bookingCount, bf);
        fwrite(&nextBookingID, sizeof(int), 1, bf);
        fclose(bf);
    }
}

/* =========================================================================
   Venue Management (View, Add, Edit, Delete)
   ========================================================================= */

int findVenueIndex(int venueID) {
    for (int i = 0; i < venueCount; i++) {
        if (venues[i].venueID == venueID) {
            return i;
        }
    }
    return -1;
}

int findVenueByName(const char *name) {
    for (int i = 0; i < venueCount; i++) {
        if (strCaseCmp(venues[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Allows selecting a venue by either its ID or its Name */
int selectVenue(const char *prompt) {
    char input[50];
    printf("%s", prompt);
    readString(input, sizeof(input));

    if (strlen(input) == 0) return -1;

    /* Check if user entered a numeric Venue ID */
    char *endptr;
    long id = strtol(input, &endptr, 10);
    if (*endptr == '\0') {
        int idx = findVenueIndex((int)id);
        if (idx != -1) return idx;
    }

    /* Otherwise search by Venue Name */
    return findVenueByName(input);
}

void viewVenues(void) {
    if (venueCount == 0) {
        printf("\n[Info] No venues registered yet. Add a venue first.\n");
        return;
    }

    printf("\n--------------------------------------------------------------------------------\n");
    printf("%-6s | %-30s | %-26s | %-8s\n", "V-ID", "Venue Name", "Location", "Capacity");
    printf("--------------------------------------------------------------------------------\n");
    for (int i = 0; i < venueCount; i++) {
        printf("%-6d | %-30s | %-26s | %-8d\n",
               venues[i].venueID, venues[i].name, venues[i].location, venues[i].capacity);
    }
    printf("--------------------------------------------------------------------------------\n");
}

void addVenue(void) {
    if (venueCount >= MAX_VENUES) {
        printf("\n[Error] Maximum venue limit reached!\n");
        return;
    }

    Venue v;
    printf("\n--- Add New Venue ---\n");
    printf("Enter Venue Name (e.g., Seminar Hall): ");
    readString(v.name, sizeof(v.name));

    if (strlen(v.name) == 0) {
        printf("[Error] Venue name cannot be empty.\n");
        return;
    }

    /* Prevent duplicate venue names */
    if (findVenueByName(v.name) != -1) {
        printf("[Error] A venue named '%s' already exists!\n", v.name);
        return;
    }

    printf("Enter Building/Location (e.g., CS Block): ");
    readString(v.location, sizeof(v.location));
    if (strlen(v.location) == 0) {
        printf("[Error] Location cannot be empty.\n");
        return;
    }

    printf("Enter Seating Capacity: ");
    while (scanf("%d", &v.capacity) != 1 || v.capacity <= 0) {
        printf("Invalid capacity. Enter a positive number: ");
        clearInputBuffer();
    }
    clearInputBuffer();

    v.venueID = nextVenueID++;
    venues[venueCount++] = v;
    saveData();
    printf("\n[Success] Venue '%s' added with ID %d!\n", v.name, v.venueID);
}

void editVenue(void) {
    if (venueCount == 0) {
        printf("\n[Info] No venues available to edit.\n");
        return;
    }

    viewVenues();
    int vIdx = selectVenue("\nEnter Venue ID or Venue Name to edit: ");
    if (vIdx == -1) {
        printf("[Error] Venue not found.\n");
        return;
    }

    Venue *v = &venues[vIdx];
    char buffer[50];

    printf("\n--- Editing Venue '%s' (ID: %d) ---\n", v->name, v->venueID);
    printf("Enter New Venue Name (or press Enter to keep '%s'): ", v->name);
    readString(buffer, sizeof(buffer));
    if (strlen(buffer) > 0) {
        int existingIdx = findVenueByName(buffer);
        if (existingIdx != -1 && existingIdx != vIdx) {
            printf("[Error] Another venue named '%s' already exists. Aborting edit.\n", buffer);
            return;
        }
        strcpy(v->name, buffer);
    }

    printf("Enter New Location (or press Enter to keep '%s'): ", v->location);
    readString(buffer, sizeof(buffer));
    if (strlen(buffer) > 0) {
        strcpy(v->location, buffer);
    }

    printf("Enter New Capacity (or press Enter to keep %d): ", v->capacity);
    readString(buffer, sizeof(buffer));
    if (strlen(buffer) > 0) {
        char *endptr;
        long newCap = strtol(buffer, &endptr, 10);
        if (*endptr != '\0' || newCap <= 0) {
            printf("[Error] Invalid capacity entered. Aborting edit.\n");
            return;
        }

        /* Ensure new capacity accommodates already-booked events for this venue */
        for (int i = 0; i < bookingCount; i++) {
            if (bookings[i].venueID == v->venueID && bookings[i].expectedAttendees > (int)newCap) {
                printf("[Error] Cannot reduce capacity to %ld; Booking ID %d ('%s') expects %d attendees.\n",
                       newCap, bookings[i].bookingID, bookings[i].eventName, bookings[i].expectedAttendees);
                return;
            }
        }
        v->capacity = (int)newCap;
    }

    saveData();
    printf("\n[Success] Venue ID %d updated successfully!\n", v->venueID);
}

void deleteVenue(void) {
    if (venueCount == 0) {
        printf("\n[Info] No venues available to delete.\n");
        return;
    }

    viewVenues();
    int vIdx = selectVenue("\nEnter Venue ID or Venue Name to delete: ");
    if (vIdx == -1) {
        printf("[Error] Venue not found.\n");
        return;
    }

    int targetVenueID = venues[vIdx].venueID;
    int associatedBookings = 0;
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].venueID == targetVenueID) {
            associatedBookings++;
        }
    }

    if (associatedBookings > 0) {
        char confirm[10];
        printf("[Warning] Venue '%s' has %d active booking(s).\n", venues[vIdx].name, associatedBookings);
        printf("Deleting this venue will also cancel its bookings. Proceed? (y/n): ");
        readString(confirm, sizeof(confirm));
        if (confirm[0] != 'y' && confirm[0] != 'Y') {
            printf("[Info] Venue deletion cancelled.\n");
            return;
        }

        /* Remove all bookings linked to this venue */
        int writeIdx = 0;
        for (int i = 0; i < bookingCount; i++) {
            if (bookings[i].venueID != targetVenueID) {
                bookings[writeIdx++] = bookings[i];
            }
        }
        bookingCount = writeIdx;
    }

    printf("\n[Success] Venue '%s' (ID: %d) deleted.\n", venues[vIdx].name, targetVenueID);

    for (int i = vIdx; i < venueCount - 1; i++) {
        venues[i] = venues[i + 1];
    }
    venueCount--;
    saveData();
}

/* =========================================================================
   Event Booking & Validation
   ========================================================================= */

int isConflict(int venueID, const char *date, const char *timeSlot) {
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].venueID == venueID &&
            strcmp(bookings[i].date, date) == 0 &&
            strCaseCmp(bookings[i].timeSlot, timeSlot) == 0) {
            return 1; // Conflict found
        }
    }
    return 0; // Available
}

void bookEvent(void) {
    if (venueCount == 0) {
        printf("\n[Error] No venues available. Please add a venue first.\n");
        return;
    }
    if (bookingCount >= MAX_BOOKINGS) {
        printf("\n[Error] Booking database is full!\n");
        return;
    }

    viewVenues();

    Booking b;
    int vIndex = selectVenue("\nEnter Venue ID or Venue Name to book: ");
    if (vIndex == -1) {
        printf("[Error] Specified venue does not exist.\n");
        return;
    }
    b.venueID = venues[vIndex].venueID;

    printf("Enter Event Name: ");
    readString(b.eventName, sizeof(b.eventName));
    if (strlen(b.eventName) == 0) {
        printf("[Error] Event name cannot be empty.\n");
        return;
    }

    printf("Enter Organizer / Society Name: ");
    readString(b.organizer, sizeof(b.organizer));
    if (strlen(b.organizer) == 0) {
        printf("[Error] Organizer name cannot be empty.\n");
        return;
    }

    while (1) {
        printf("Enter Event Date (DD-MM-YYYY): ");
        readString(b.date, sizeof(b.date));
        if (isValidDate(b.date)) {
            break;
        }
        printf("[Error] Invalid date! Use strict DD-MM-YYYY format (e.g., 25-10-2025) with a valid calendar date.\n");
    }

    int slotChoice;
    printf("Select Time Slot:\n 1. Morning (09:00 - 12:00)\n 2. Afternoon (13:00 - 16:00)\n 3. Evening (17:00 - 20:00)\nChoice: ");
    if (scanf("%d", &slotChoice) != 1 || slotChoice < 1 || slotChoice > 3) {
        printf("[Error] Invalid time slot selected.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    if (slotChoice == 1) strcpy(b.timeSlot, "Morning");
    else if (slotChoice == 2) strcpy(b.timeSlot, "Afternoon");
    else strcpy(b.timeSlot, "Evening");

    /* Check Double-Booking Conflict */
    if (isConflict(b.venueID, b.date, b.timeSlot)) {
        printf("\n[CONFLICT] '%s' is already booked on %s during the %s slot!\n",
               venues[vIndex].name, b.date, b.timeSlot);
        return;
    }

    printf("Enter Expected Attendees (Max Capacity: %d): ", venues[vIndex].capacity);
    if (scanf("%d", &b.expectedAttendees) != 1 || b.expectedAttendees <= 0) {
        printf("[Error] Invalid attendee count.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    if (b.expectedAttendees > venues[vIndex].capacity) {
        printf("\n[Error] Expected attendees (%d) exceed venue capacity (%d)!\n",
               b.expectedAttendees, venues[vIndex].capacity);
        return;
    }

    b.bookingID = nextBookingID++;
    bookings[bookingCount++] = b;
    saveData();

    printf("\n[Success] Event '%s' booked! Booking ID: %d\n", b.eventName, b.bookingID);
}

void viewBookings(void) {
    if (bookingCount == 0) {
        printf("\n[Info] No event bookings found.\n");
        return;
    }

    printf("\n---------------------------------------------------------------------------------------------------------------\n");
    printf("%-6s | %-22s | %-28s | %-12s | %-10s | %-15s\n",
           "B-ID", "Event Name", "Venue", "Date", "Slot", "Organizer");
    printf("---------------------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < bookingCount; i++) {
        int vIdx = findVenueIndex(bookings[i].venueID);
        const char *vName = (vIdx != -1) ? venues[vIdx].name : "Unknown Venue";

        printf("%-6d | %-22s | %-28s | %-12s | %-10s | %-15s\n",
               bookings[i].bookingID,
               bookings[i].eventName,
               vName,
               bookings[i].date,
               bookings[i].timeSlot,
               bookings[i].organizer);
    }
    printf("---------------------------------------------------------------------------------------------------------------\n");
}

void searchBookingsByDate(void) {
    if (bookingCount == 0) {
        printf("\n[Info] No bookings available to search.\n");
        return;
    }

    char targetDate[15];
    printf("\nEnter Date to search (DD-MM-YYYY): ");
    readString(targetDate, sizeof(targetDate));

    if (!isValidDate(targetDate)) {
        printf("[Error] Invalid date format or calendar date. Please use DD-MM-YYYY.\n");
        return;
    }

    int found = 0;
    printf("\nEvents scheduled on %s:\n", targetDate);
    printf("---------------------------------------------------------------------------\n");
    for (int i = 0; i < bookingCount; i++) {
        if (strcmp(bookings[i].date, targetDate) == 0) {
            int vIdx = findVenueIndex(bookings[i].venueID);
            const char *vName = (vIdx != -1) ? venues[vIdx].name : "Unknown";
            printf("ID: %d | Event: %s | Venue: %s | Slot: %s | Organizer: %s\n",
                   bookings[i].bookingID, bookings[i].eventName, vName,
                   bookings[i].timeSlot, bookings[i].organizer);
            found = 1;
        }
    }
    if (!found) {
        printf("No events found on %s.\n", targetDate);
    }
    printf("---------------------------------------------------------------------------\n");
}

void cancelBooking(void) {
    if (bookingCount == 0) {
        printf("\n[Info] No bookings to cancel.\n");
        return;
    }

    viewBookings();

    int id, index = -1;
    printf("\nEnter Booking ID to cancel: ");
    if (scanf("%d", &id) != 1) {
        printf("[Error] Invalid ID.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].bookingID == id) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("[Error] Booking ID %d not found.\n", id);
        return;
    }

    /* Shift remaining elements left */
    for (int i = index; i < bookingCount - 1; i++) {
        bookings[i] = bookings[i + 1];
    }
    bookingCount--;
    saveData();

    printf("[Success] Booking ID %d has been cancelled.\n", id);
}