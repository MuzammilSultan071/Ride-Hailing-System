#include <stdio.h>
#include <stdlib.h>

/* ─────────────────────────────────────────────
   HELPER FUNCTIONS  (no library functions used)
   ───────────────────────────────────────────── */

void myStrcpy(char dest[],const char src[],int maxSize)
{
    int i=0;
    while(src[i]!='\0' && i<maxSize-1) { 
        dest[i]=src[i];
        i++;
    }
    dest[i]='\0';
}

int myStrlen(const char s[])
{
    int i=0;
    while(s[i]!='\0') i++;
    return i;
}

int isEqual(const char a[], const char b[])
{
    int i=0;
    while(a[i]!='\0' && b[i]!='\0') {
        if (a[i]!=b[i]) return 0;
        i++;
    }
    return (a[i]=='\0' && b[i]=='\0');
}

int maxInt(int a, int b) { return a > b ? a : b; }

//this helper function returns 1 if s is all digits, 0 otherwise
int isAllDigits(const char s[])
{
    int i=0;
    if (s[i]=='\0') return 0;
    while (s[i]!='\0') {
        if (s[i]<'0' || s[i]>'9') return 0;
        i++;
    }
    return 1;
}

// takes name as input(letters + spaces only)
// Returns 1 on success, 0 on failure.
int readName(char buf[], int maxSize)
{
    if (fgets(buf, maxSize, stdin) == NULL) return 0;//Only proceed if input is successfully read.
    int len=myStrlen(buf);
    if (len>0 && buf[len-1]=='\n'){ 
        buf[len-1]='\0'; 
        len--; 
    }
    if (len==0) return 0;
    for (int i=0; i<len; i++) {
        char c=buf[i];
        int isLower=(c>='a' && c<='z');
        int isUpper=(c>='A' && c<='Z');
        int isSpace=(c==' ');
        if (!isLower && !isUpper && !isSpace) return 0;
    }
    return 1;
}

//Reads exactly 10-digit mobile number.
//Returns 1 on success, 0 on failure.
int readMobile(char buf[], int maxSize)
{
    if (fgets(buf, maxSize, stdin) == NULL) return 0;
    int len = myStrlen(buf);
    if (len>0 && buf[len-1]=='\n') { buf[len-1]='\0'; len--; }
    if (len!=10) return 0;
    if (!isAllDigits(buf)) return 0;
    return 1;
}

//Reads a strictly positive integer from stdin.
//Returns 1 on success (value stored in *out), 0 on failure.
int readPositiveInt(int *out)
{
    char buf[30];
    if (fgets(buf, sizeof(buf), stdin)==NULL) return 0;
    int len=myStrlen(buf);
    if (len>0 && buf[len-1]=='\n') { buf[len-1]='\0'; len--; }
    if (len==0) return 0;
    if (!isAllDigits(buf)) return 0;
    int val=0;
    for (int i=0; i<len; i++) val=val*10+(buf[i]-'0');
    if (val<=0) return 0;
    *out=val;
    return 1;
}

//Reads a positive float from stdin.
//Returns 1 on success, 0 on failure.
int readPositiveFloat(float *out)
{
    char buf[30];
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 0;
    int len = myStrlen(buf);
    if (len>0 && buf[len-1]=='\n') {buf[len-1]='\0'; len--; }
    if (len==0) return 0;

    int dotCount=0, dotPos= -1;
    for (int i=0; i<len; i++) {
        if (buf[i]=='.') { dotCount++; dotPos = i; }
        else if (buf[i]<'0' || buf[i]>'9') return 0;
    }
    if (dotCount>1) return 0;
    if (dotPos==0 || dotPos==len-1) return 0;   /* leading / trailing dot */

    float val=0, frac=0, div=1;
    int i=0;
    while (i < len && buf[i] != '.') { val = val * 10 + (buf[i] - '0'); i++; }
    if (i < len && buf[i] == '.') {
        i++;
        while (i < len) { frac = frac * 10 + (buf[i] - '0'); div *= 10; i++; }
    }
    val += frac / div;
    if (val <= 0) return 0;
    *out = val;
    return 1;
}

/* Read an integer (may be negative) from stdin.
   Returns 1 on success, 0 on failure. */
int readInt(int *out)
{
    char buf[30];
    if (fgets(buf, sizeof(buf), stdin) == NULL) return 0;
    int len = myStrlen(buf);
    if (len > 0 && buf[len - 1] == '\n') { buf[len - 1] = '\0'; len--; }
    if (len == 0) return 0;

    int start = 0, sign = 1;
    if      (buf[0] == '-') { sign = -1; start = 1; }
    else if (buf[0] == '+') {            start = 1; }

    if (start >= len) return 0;
    for (int i = start; i < len; i++) {
        if (buf[i] < '0' || buf[i] > '9') return 0;
    }
    int val = 0;
    for (int i = start; i < len; i++) val = val * 10 + (buf[i] - '0');
    *out = sign * val;
    return 1;
}

typedef struct {
    int x;
    int y;
} Location;

static int bookingCount = 0;

typedef struct DriverNode {
    int d_ID;
    char     name[50];
    int      vehicle_type;       /* 0 = Cab, 1 = Bike */
    Location loc;
    int      status;             /* 0 = free, 1 = booked */
    float    total_earnings;
    int      height;
    struct DriverNode *left, *right;
} DriverNode;

typedef struct PassengerNode {
    int  p_ID;
    char name[50];
    char mobile_no[15];
    int  frequency;
    int  height;
    struct PassengerNode *left, *right;
} PassengerNode;

typedef struct BookingNode {
    int   booking_ID;
    int   d_ID;
    int   p_ID;
    int   vehicle_type;
    float distance_travelled;
    float fare;
    int   date;
    int   height;
    struct BookingNode *left, *right;
} BookingNode;

DriverNode    *dRoot = NULL;
PassengerNode *pRoot = NULL;
BookingNode   *bRoot = NULL;

int heightD(DriverNode *n)    { return n ? n->height : 0; }
int getBalanceD(DriverNode *n){ return n ? heightD(n->left) - heightD(n->right) : 0; }

DriverNode *rotateRightD(DriverNode *y)
{
    DriverNode *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    y->height = 1 + maxInt(heightD(y->left), heightD(y->right));
    x->height = 1 + maxInt(heightD(x->left), heightD(x->right));
    return x;
}

DriverNode *rotateLeftD(DriverNode *x)
{
    DriverNode *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    x->height = 1 + maxInt(heightD(x->left), heightD(x->right));
    y->height = 1 + maxInt(heightD(y->left), heightD(y->right));
    return y;
}

DriverNode *fixBalanceD(DriverNode *node)
{
    node->height = 1 + maxInt(heightD(node->left), heightD(node->right));
    int bal = getBalanceD(node);
    if (bal >  1 && getBalanceD(node->left)  >= 0) return rotateRightD(node);
    if (bal >  1 && getBalanceD(node->left)  <  0) { node->left  = rotateLeftD(node->left);  return rotateRightD(node); }
    if (bal < -1 && getBalanceD(node->right) <= 0) return rotateLeftD(node);
    if (bal < -1 && getBalanceD(node->right) >  0) { node->right = rotateRightD(node->right); return rotateLeftD(node); }
    return node;
}

/* ═══════════════════════════════════════════
   AVL — PASSENGER
   ═══════════════════════════════════════════ */

int heightP(PassengerNode *n)    { return n ? n->height : 0; }
int getBalanceP(PassengerNode *n){ return n ? heightP(n->left) - heightP(n->right) : 0; }

PassengerNode *rotateRightP(PassengerNode *y)
{
    PassengerNode *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    y->height = 1 + maxInt(heightP(y->left), heightP(y->right));
    x->height = 1 + maxInt(heightP(x->left), heightP(x->right));
    return x;
}

PassengerNode *rotateLeftP(PassengerNode *x)
{
    PassengerNode *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    x->height = 1 + maxInt(heightP(x->left), heightP(x->right));
    y->height = 1 + maxInt(heightP(y->left), heightP(y->right));
    return y;
}

PassengerNode *fixBalanceP(PassengerNode *node)
{
    node->height = 1 + maxInt(heightP(node->left), heightP(node->right));
    int bal = getBalanceP(node);
    if (bal >  1 && getBalanceP(node->left)  >= 0) return rotateRightP(node);
    if (bal >  1 && getBalanceP(node->left)  <  0) { node->left  = rotateLeftP(node->left);  return rotateRightP(node); }
    if (bal < -1 && getBalanceP(node->right) <= 0) return rotateLeftP(node);
    if (bal < -1 && getBalanceP(node->right) >  0) { node->right = rotateRightP(node->right); return rotateLeftP(node); }
    return node;
}

/* ═══════════════════════════════════════════
   AVL — BOOKING
   ═══════════════════════════════════════════ */

int heightB(BookingNode *n)    { return n ? n->height : 0; }
int getBalanceB(BookingNode *n){ return n ? heightB(n->left) - heightB(n->right) : 0; }

BookingNode *rotateRightB(BookingNode *y)
{
    BookingNode *x = y->left, *T2 = x->right;
    x->right = y; y->left = T2;
    y->height = 1 + maxInt(heightB(y->left), heightB(y->right));
    x->height = 1 + maxInt(heightB(x->left), heightB(x->right));
    return x;
}

BookingNode *rotateLeftB(BookingNode *x)
{
    BookingNode *y = x->right, *T2 = y->left;
    y->left = x; x->right = T2;
    x->height = 1 + maxInt(heightB(x->left), heightB(x->right));
    y->height = 1 + maxInt(heightB(y->left), heightB(y->right));
    return y;
}

BookingNode *fixBalanceB(BookingNode *node)
{
    node->height = 1 + maxInt(heightB(node->left), heightB(node->right));
    int bal = getBalanceB(node);
    if (bal >  1 && getBalanceB(node->left)  >= 0) return rotateRightB(node);
    if (bal >  1 && getBalanceB(node->left)  <  0) { node->left  = rotateLeftB(node->left);  return rotateRightB(node); }
    if (bal < -1 && getBalanceB(node->right) <= 0) return rotateLeftB(node);
    if (bal < -1 && getBalanceB(node->right) >  0) { node->right = rotateRightB(node->right); return rotateLeftB(node); }
    return node;
}

/* ═══════════════════════════════════════════
   SEARCH HELPERS
   ═══════════════════════════════════════════ */

DriverNode *searchDriver(DriverNode *root, int id)
{
    if (root == NULL || root->d_ID == id) return root;
    return (id < root->d_ID) ? searchDriver(root->left, id) : searchDriver(root->right, id);
}

PassengerNode *searchPassenger(PassengerNode *root, int id)
{
    if (root == NULL || root->p_ID == id) return root;
    return (id < root->p_ID) ? searchPassenger(root->left, id) : searchPassenger(root->right, id);
}

BookingNode *searchBooking(BookingNode *root, int id)
{
    if (root == NULL || root->booking_ID == id) return root;
    return (id < root->booking_ID) ? searchBooking(root->left, id) : searchBooking(root->right, id);
}

int mobileExists(PassengerNode *root, const char mobile[])
{
    if (root == NULL) return 0;
    if (isEqual(root->mobile_no, mobile)) return 1;
    return mobileExists(root->left, mobile) || mobileExists(root->right, mobile);
}

DriverNode *insertDriver(DriverNode *root, int id, char name[], int type, Location loc)
{
    if (root == NULL) {
        DriverNode *n     = (DriverNode *)malloc(sizeof(DriverNode));
        n->d_ID           = id;
        myStrcpy(n->name, name, 50);
        n->vehicle_type   = type;
        n->loc            = loc;
        n->status         = 0;
        n->total_earnings = 0.0f;
        n->height         = 1;
        n->left = n->right = NULL;
        return n;
    }
    if      (id < root->d_ID) root->left  = insertDriver(root->left,  id, name, type, loc);
    else if (id > root->d_ID) root->right = insertDriver(root->right, id, name, type, loc);
    return fixBalanceD(root);
}

PassengerNode *insertPassenger(PassengerNode *root, int id, char name[], char mobile[])
{
    if (root == NULL) {
        PassengerNode *n = (PassengerNode *)malloc(sizeof(PassengerNode));
        n->p_ID     = id;
        myStrcpy(n->name,      name,   50);
        myStrcpy(n->mobile_no, mobile, 15);
        n->frequency = 0;
        n->height    = 1;
        n->left = n->right = NULL;
        return n;
    }
    if      (id < root->p_ID) root->left  = insertPassenger(root->left,  id, name, mobile);
    else if (id > root->p_ID) root->right = insertPassenger(root->right, id, name, mobile);
    return fixBalanceP(root);
}

BookingNode *insertBooking(BookingNode *root, BookingNode *newNode)
{
    if (root == NULL) return newNode;
    if      (newNode->booking_ID < root->booking_ID) root->left  = insertBooking(root->left,  newNode);
    else if (newNode->booking_ID > root->booking_ID) root->right = insertBooking(root->right, newNode);
    return fixBalanceB(root);
}

void addDriver(int id, char name[], int type, Location loc)
{
    if (searchDriver(dRoot, id) != NULL) { printf("Driver with this ID already exists.\n"); return; }
    dRoot = insertDriver(dRoot, id, name, type, loc);
    printf("Driver added successfully.\n");
}

void addPassenger(int id, char name[], char mobile[])
{
    if (searchPassenger(pRoot, id) != NULL)  { printf("Passenger with this ID already exists.\n"); return; }
    if (mobileExists(pRoot, mobile))          { printf("Mobile number already registered.\n"); return; }
    pRoot = insertPassenger(pRoot, id, name, mobile);
    printf("Passenger added successfully.\n");
}

/* Nearest free driver within 5-unit radius */
void nearestHelper(DriverNode *root, Location pLoc, int prefType, DriverNode **best, int *bestDistSq)
{
    if (root == NULL) return;
    if (root->status == 0 && (prefType == -1 || prefType == root->vehicle_type)) {
        int dx = pLoc.x - root->loc.x;
        int dy = pLoc.y - root->loc.y;
        int distSq = dx*dx + dy*dy;
        if (distSq <= 25 && distSq < *bestDistSq) {
            *bestDistSq = distSq;
            *best       = root;
        }
    }
    nearestHelper(root->left,  pLoc, prefType, best, bestDistSq);
    nearestHelper(root->right, pLoc, prefType, best, bestDistSq);
}

DriverNode *findNearestVehicle(Location pLoc, int prefType)
{
    DriverNode *best = NULL;
    int bestDistSq   = 999999;
    nearestHelper(dRoot, pLoc, prefType, &best, &bestDistSq);
    return best;
}

int requestRide(int p_id, Location pLoc, int prefType)
{
    if (searchPassenger(pRoot, p_id) == NULL) { printf("Passenger not found.\n"); return -1; }

    DriverNode *freeDriver = findNearestVehicle(pLoc, prefType);
    if (freeDriver == NULL) { printf("No drivers nearby.\n"); return -1; }

    BookingNode *nb   = (BookingNode *)malloc(sizeof(BookingNode));
    bookingCount++;
    nb->booking_ID         = bookingCount;
    nb->d_ID               = freeDriver->d_ID;
    nb->p_ID               = p_id;
    nb->vehicle_type       = freeDriver->vehicle_type;
    nb->distance_travelled = 0;
    nb->fare               = 0;
    nb->date               = 0;
    nb->height             = 1;
    nb->left = nb->right   = NULL;

    bRoot = insertBooking(bRoot, nb);
    freeDriver->status = 1;

    printf("Ride booked successfully! Booking ID: %d\n", bookingCount);
    return bookingCount;
}

void completeRide(int booking_id, float distance)
{
    BookingNode *bTemp = searchBooking(bRoot, booking_id);
    if (bTemp == NULL)                { printf("Booking not found.\n"); return; }
    if (bTemp->distance_travelled > 0){ printf("Ride already completed.\n"); return; }

    bTemp->distance_travelled = distance;
    bTemp->fare = (bTemp->vehicle_type == 0) ? distance * 10.0f : distance * 5.0f;

    DriverNode *dTemp = searchDriver(dRoot, bTemp->d_ID);
    if (dTemp) { dTemp->total_earnings += bTemp->fare; dTemp->status = 0; }

    PassengerNode *pTemp = searchPassenger(pRoot, bTemp->p_ID);
    if (pTemp) pTemp->frequency++;

    printf("Ride completed. Fare: Rs. %.2f\n", bTemp->fare);
}

float sumEarnings(BookingNode *root, int d_id)
{
    if (root == NULL) return 0;
    float here = (root->d_ID == d_id && root->distance_travelled > 0) ? root->fare : 0;
    return here + sumEarnings(root->left, d_id) + sumEarnings(root->right, d_id);
}

float calculateDriverEarnings(int d_id)
{
    DriverNode *d = searchDriver(dRoot, d_id);
    if (d == NULL) { printf("Driver not found.\n"); return -1; }
    float earnings = sumEarnings(bRoot, d_id);
    printf("Driver %s total earnings: Rs. %.2f\n", d->name, earnings);
    return earnings;
}

/* ─── Top Drivers ─── */

typedef struct { int d_ID; char name[50]; float earnings; } DriverEarning;
DriverEarning earningArr[1000];
int           earningCount = 0;

void collectEarnings(DriverNode *root)
{
    if (root == NULL) return;
    collectEarnings(root->left);
    earningArr[earningCount].d_ID     = root->d_ID;
    earningArr[earningCount].earnings = sumEarnings(bRoot, root->d_ID);
    myStrcpy(earningArr[earningCount].name, root->name, 50);
    earningCount++;
    collectEarnings(root->right);
}

void displayTopDrivers()
{
    if (dRoot == NULL) { printf("No drivers available.\n"); return; }
    earningCount = 0;
    collectEarnings(dRoot);
    for (int i = 0; i < earningCount - 1; i++) {
        for (int j = 0; j < earningCount - i - 1; j++) {
            if (earningArr[j].earnings < earningArr[j+1].earnings) {
                DriverEarning tmp = earningArr[j]; earningArr[j] = earningArr[j+1]; earningArr[j+1] = tmp;
            }
        }
    }
    printf("Top 3 Drivers:\n");
    int top = earningCount < 3 ? earningCount : 3;
    for (int i = 0; i < top; i++)
        printf("%d. Name: %-20s | Earnings: Rs. %.2f\n", i+1, earningArr[i].name, earningArr[i].earnings);
}

/* ─── Frequent Pair ─── */

typedef struct { int d_ID, p_ID, count; } Pair;
Pair pairArr[1000];
int  pairCount = 0;

void collectPairs(BookingNode *root)
{
    if (root == NULL) return;
    collectPairs(root->left);
    if (root->distance_travelled > 0) {
        int found = 0, i = 0;
        while (i < pairCount && !found) {
            if (pairArr[i].d_ID == root->d_ID && pairArr[i].p_ID == root->p_ID) {
                pairArr[i].count++;
                found = 1;
            }
            i++;
        }
        if (!found) {
            pairArr[pairCount].d_ID  = root->d_ID;
            pairArr[pairCount].p_ID  = root->p_ID;
            pairArr[pairCount].count = 1;
            pairCount++;
        }
    }
    collectPairs(root->right);
}

void displayFrequentPairs()
{
    pairCount = 0;
    collectPairs(bRoot);
    if (pairCount == 0) { printf("No completed rides yet.\n"); return; }

    int maxIdx = 0;
    for (int i = 1; i < pairCount; i++)
        if (pairArr[i].count > pairArr[maxIdx].count) maxIdx = i;

    DriverNode    *d = searchDriver(dRoot,    pairArr[maxIdx].d_ID);
    PassengerNode *p = searchPassenger(pRoot, pairArr[maxIdx].p_ID);
    printf("Most frequent pair:\n");
    printf("Driver   : %s (ID:%d)\n", d ? d->name : "Unknown", pairArr[maxIdx].d_ID);
    printf("Passenger: %s (ID:%d)\n", p ? p->name : "Unknown", pairArr[maxIdx].p_ID);
    printf("Rides together: %d\n", pairArr[maxIdx].count);
}

/* ─── Available Vehicles ─── */

void printFreeDrivers(DriverNode *root)
{
    if (root == NULL) return;
    printFreeDrivers(root->left);
    if (root->status == 0)
        printf("ID:%-4d  Name:%-20s  Type:%-4s  Location:(%d,%d)\n",
               root->d_ID, root->name,
               root->vehicle_type == 0 ? "Cab" : "Bike",
               root->loc.x, root->loc.y);
    printFreeDrivers(root->right);
}

void displayAvailableVehicles()
{
    if (dRoot == NULL) { printf("No drivers available.\n"); return; }
    printFreeDrivers(dRoot);
}

/* ─── Update Location ─── */

void updateDriverLocation(int d_id, Location newLoc)
{
    DriverNode *d = searchDriver(dRoot, d_id);
    if (d == NULL) { printf("Driver not found.\n"); return; }
    d->loc = newLoc;
    printf("Location updated.\n");
}

/* ─── Delete Driver ─── */

DriverNode *minDriverNode(DriverNode *root)
{
    while (root->left != NULL) root = root->left;
    return root;
}

DriverNode *deleteDriverNode(DriverNode *root, int id)
{
    if (root == NULL) return NULL;
    if      (id < root->d_ID) root->left  = deleteDriverNode(root->left,  id);
    else if (id > root->d_ID) root->right = deleteDriverNode(root->right, id);
    else {
        if (root->left == NULL || root->right == NULL) {
            DriverNode *child = root->left ? root->left : root->right;
            if (child == NULL) { free(root); return NULL; }
            *root = *child;
            free(child);
        } else {
            DriverNode *succ     = minDriverNode(root->right);
            root->d_ID           = succ->d_ID;
            root->vehicle_type   = succ->vehicle_type;
            root->loc            = succ->loc;
            root->status         = succ->status;
            root->total_earnings = succ->total_earnings;
            myStrcpy(root->name, succ->name, 50);
            root->right = deleteDriverNode(root->right, succ->d_ID);
        }
    }
    return fixBalanceD(root);
}

void deleteDriver(int d_id)
{
    DriverNode *d = searchDriver(dRoot, d_id);
    if (d == NULL)      { printf("Driver not found.\n"); return; }
    if (d->status == 1) { printf("Driver is currently booked. Cannot delete.\n"); return; }
    dRoot = deleteDriverNode(dRoot, d_id);
    printf("Driver deleted.\n");
}

/* ─── Booking History ─── */

void printBookings(BookingNode *root)
{
    if (root == NULL) return;
    printBookings(root->left);
    printf("BookingID:%-4d  Driver:%-4d  Passenger:%-4d  Type:%-4s  Dist:%-6.2f  Fare:%.2f\n",
           root->booking_ID, root->d_ID, root->p_ID,
           root->vehicle_type == 0 ? "Cab" : "Bike",
           root->distance_travelled, root->fare);
    printBookings(root->right);
}

void displayBookingHistory()
{
    if (bRoot == NULL) { printf("No bookings yet.\n"); return; }
    printBookings(bRoot);
}

/* ─── Range Search ─── */

void rangeSearchPassengers(PassengerNode *root, int id1, int id2)
{
    if (root == NULL) return;
    if (root->p_ID > id1) rangeSearchPassengers(root->left,  id1, id2);
    if (root->p_ID >= id1 && root->p_ID <= id2)
        printf("ID:%-4d  Name:%-20s  Mobile:%-12s  Rides:%d\n",
               root->p_ID, root->name, root->mobile_no, root->frequency);
    if (root->p_ID < id2) rangeSearchPassengers(root->right, id1, id2);
}

/* ═══════════════════════════════════════════
   SAVE / LOAD
   ═══════════════════════════════════════════ */

void saveDrivers(DriverNode *root, FILE *fp)
{
    if (root == NULL) return;
    saveDrivers(root->left, fp);
    fprintf(fp, "D %d %s %d %d %d %d %.2f\n",
            root->d_ID, root->name, root->vehicle_type,
            root->loc.x, root->loc.y, root->status, root->total_earnings);
    saveDrivers(root->right, fp);
}

void savePassengers(PassengerNode *root, FILE *fp)
{
    if (root == NULL) return;
    savePassengers(root->left, fp);
    fprintf(fp, "P %d %s %s %d\n", root->p_ID, root->name, root->mobile_no, root->frequency);
    savePassengers(root->right, fp);
}

void saveBookings(BookingNode *root, FILE *fp)
{
    if (root == NULL) return;
    saveBookings(root->left, fp);
    fprintf(fp, "B %d %d %d %d %.2f %.2f\n",
            root->booking_ID, root->d_ID, root->p_ID,
            root->vehicle_type, root->distance_travelled, root->fare);
    saveBookings(root->right, fp);
}

void saveData()
{
    FILE *fp = fopen("data.txt", "w");
    if (fp == NULL) { printf("Error saving file.\n"); return; }
    fprintf(fp, "COUNT %d\n", bookingCount);
    saveDrivers(dRoot, fp);
    savePassengers(pRoot, fp);
    saveBookings(bRoot, fp);
    fclose(fp);
    printf("Data saved successfully.\n");
}

void loadData()
{
    FILE *fp = fopen("data.txt", "r");
    if (fp == NULL) { printf("No saved data found.\n"); return; }
    char type[10];
    while (fscanf(fp, "%s", type) != EOF) {
        if (isEqual(type, "COUNT")) {
            fscanf(fp, "%d", &bookingCount);
        } else if (type[0] == 'D') {
            int id, vtype, x, y, status; float earnings; char name[50];
            fscanf(fp, "%d %s %d %d %d %d %f", &id, name, &vtype, &x, &y, &status, &earnings);
            Location loc = { x, y };
            dRoot = insertDriver(dRoot, id, name, vtype, loc);
            DriverNode *d = searchDriver(dRoot, id);
            if (d) { d->status = status; d->total_earnings = earnings; }
        } else if (type[0] == 'P') {
            int id, freq; char name[50], mobile[15];
            fscanf(fp, "%d %s %s %d", &id, name, mobile, &freq);
            pRoot = insertPassenger(pRoot, id, name, mobile);
            PassengerNode *p = searchPassenger(pRoot, id);
            if (p) p->frequency = freq;
        } else if (type[0] == 'B') {
            int bid, did, pid, vtype; float dist, fare;
            fscanf(fp, "%d %d %d %d %f %f", &bid, &did, &pid, &vtype, &dist, &fare);
            BookingNode *n = (BookingNode *)malloc(sizeof(BookingNode));
            n->booking_ID = bid; n->d_ID = did; n->p_ID = pid;
            n->vehicle_type = vtype; n->distance_travelled = dist;
            n->fare = fare; n->date = 0; n->height = 1;
            n->left = n->right = NULL;
            bRoot = insertBooking(bRoot, n);
        }
    }
    fclose(fp);
    printf("Data loaded successfully.\n");
}

/* ═══════════════════════════════════════════
   MENU INPUT BLOCKS
   (ALL validation lives here, not in functions)
   ═══════════════════════════════════════════ */

void menuAddDriver()
{
    int id, type;
    char name[50];
    Location loc;

    /* Driver ID */
    int validID = 0;
    while (!validID) {
        printf("  Driver ID (positive integer): ");
        if (!readPositiveInt(&id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }

    /* Name */
    int validName = 0;
    while (!validName) {
        printf("  Driver Name (letters and spaces only): ");
        if (!readName(name, 50))
            printf("    ! Name must contain only letters and spaces. Try again.\n");
        else
            validName = 1;
    }

    /* Vehicle type */
    int validType = 0;
    while (!validType) {
        printf("  Vehicle Type  [0 = Cab | 1 = Bike]: ");
        char buf[10];
        if (fgets(buf, sizeof(buf), stdin) == NULL) continue;
        int len = myStrlen(buf);
        if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
        if ((buf[0] == '0' || buf[0] == '1') && buf[1] == '\0') {
            type = buf[0] - '0';
            validType = 1;
        } else {
            printf("    ! Enter 0 for Cab or 1 for Bike.\n");
        }
    }

    /* X coordinate */
    int validX = 0;
    while (!validX) {
        printf("  Location X (any integer): ");
        if (!readInt(&loc.x))
            printf("    ! Must be an integer (e.g. -3, 0, 7). Try again.\n");
        else
            validX = 1;
    }

    /* Y coordinate */
    int validY = 0;
    while (!validY) {
        printf("  Location Y (any integer): ");
        if (!readInt(&loc.y))
            printf("    ! Must be an integer. Try again.\n");
        else
            validY = 1;
    }

    addDriver(id, name, type, loc);
    saveData();
}

void menuAddPassenger()
{
    int  id;
    char name[50], mobile[15];

    /* Passenger ID */
    int validID = 0;
    while (!validID) {
        printf("  Passenger ID (positive integer): ");
        if (!readPositiveInt(&id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }

    /* Name */
    int validName = 0;
    while (!validName) {
        printf("  Passenger Name (letters and spaces only): ");
        if (!readName(name, 50))
            printf("    ! Name must contain only letters and spaces. Try again.\n");
        else
            validName = 1;
    }

    /* Mobile — only mobile is re-asked on failure, not ID/Name */
    int validMobile = 0;
    while (!validMobile) {
        printf("  Mobile Number (exactly 10 digits, no spaces/dashes): ");
        if (!readMobile(mobile, 15))
            printf("    ! Must be exactly 10 numeric digits. Try again.\n");
        else
            validMobile = 1;
    }

    addPassenger(id, name, mobile);
    saveData();
}

void menuRequestRide()
{
    int      p_id, prefType;
    Location pLoc;

    int validID = 0;
    while (!validID) {
        printf("  Passenger ID (positive integer): ");
        if (!readPositiveInt(&p_id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }

    int validX = 0;
    while (!validX) {
        printf("  Pickup Location X (integer): ");
        if (!readInt(&pLoc.x))
            printf("    ! Must be an integer. Try again.\n");
        else
            validX = 1;
    }

    int validY = 0;
    while (!validY) {
        printf("  Pickup Location Y (integer): ");
        if (!readInt(&pLoc.y))
            printf("    ! Must be an integer. Try again.\n");
        else
            validY = 1;
    }

    int validType = 0;
    while (!validType) {
        printf("  Preferred Type  [-1 = Any | 0 = Cab | 1 = Bike]: ");
        char buf[10];
        if (fgets(buf, sizeof(buf), stdin) == NULL) continue;
        int len = myStrlen(buf);
        if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
        if      (buf[0] == '-' && buf[1] == '1' && buf[2] == '\0') { prefType = -1; validType = 1; }
        else if (buf[0] == '0' && buf[1] == '\0')                   { prefType =  0; validType = 1; }
        else if (buf[0] == '1' && buf[1] == '\0')                   { prefType =  1; validType = 1; }
        else printf("    ! Enter -1, 0, or 1.\n");
    }

    requestRide(p_id, pLoc, prefType);
    saveData();
}

void menuCompleteRide()
{
    int   booking_id;
    float distance;

    int validID = 0;
    while (!validID) {
        printf("  Booking ID (positive integer): ");
        if (!readPositiveInt(&booking_id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }

    int validDist = 0;
    while (!validDist) {
        printf("  Distance Travelled in km (positive number, e.g. 3.5): ");
        if (!readPositiveFloat(&distance))
            printf("    ! Must be a positive number. Try again.\n");
        else
            validDist = 1;
    }

    completeRide(booking_id, distance);
    saveData();
}

void menuUpdateLocation()
{
    int      d_id;
    Location newLoc;

    int validID = 0;
    while (!validID) {
        printf("  Driver ID (positive integer): ");
        if (!readPositiveInt(&d_id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }

    int validX = 0;
    while (!validX) {
        printf("  New Location X (integer): ");
        if (!readInt(&newLoc.x))
            printf("    ! Must be an integer. Try again.\n");
        else
            validX = 1;
    }

    int validY = 0;
    while (!validY) {
        printf("  New Location Y (integer): ");
        if (!readInt(&newLoc.y))
            printf("    ! Must be an integer. Try again.\n");
        else
            validY = 1;
    }

    updateDriverLocation(d_id, newLoc);
    saveData();
}

void menuDeleteDriver()
{
    int d_id;
    int validID = 0;
    while (!validID) {
        printf("  Driver ID to delete (positive integer): ");
        if (!readPositiveInt(&d_id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }
    deleteDriver(d_id);
    saveData();
}

void menuDriverEarnings()
{
    int d_id;
    int validID = 0;
    while (!validID) {
        printf("  Driver ID (positive integer): ");
        if (!readPositiveInt(&d_id))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID = 1;
    }
    calculateDriverEarnings(d_id);
}

void menuRangeSearch()
{
    int id1, id2;

    int validID1 = 0;
    while (!validID1) {
        printf("  Start Passenger ID (positive integer): ");
        if (!readPositiveInt(&id1))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID1 = 1;
    }

    int validID2 = 0;
    while (!validID2) {
        printf("  End Passenger ID (positive integer): ");
        if (!readPositiveInt(&id2))
            printf("    ! Must be a positive integer. Try again.\n");
        else
            validID2 = 1;
    }

    if (id1 > id2) { int t = id1; id1 = id2; id2 = t; }
    rangeSearchPassengers(pRoot, id1, id2);
}

/* ═══════════════════════════════════════════
   MAIN
   ═══════════════════════════════════════════ */

int main()
{
    loadData();

    int running = 1;
    while (running) {
        printf("\n+================================+\n");
        printf("|      RIDE BOOKING SYSTEM       |\n");
        printf("+================================+\n");
        printf("|  1.  Add Driver                |\n");
        printf("|  2.  Add Passenger             |\n");
        printf("|  3.  Request Ride              |\n");
        printf("|  4.  Complete Ride             |\n");
        printf("|  5.  Top 3 Drivers             |\n");
        printf("|  6.  Available Vehicles        |\n");
        printf("|  7.  Update Driver Location    |\n");
        printf("|  8.  Delete Driver             |\n");
        printf("|  9.  Booking History           |\n");
        printf("| 10.  Driver Earnings           |\n");
        printf("| 11.  Frequent Pair             |\n");
        printf("| 12.  Range Search Passengers   |\n");
        printf("| 13.  Save Data                 |\n");
        printf("| 14.  Exit                      |\n");
        printf("+================================+\n");
        printf("Choice: ");

        int choice;
        if (!readPositiveInt(&choice)) {
            printf("  ! Invalid choice. Enter a number from 1 to 14.\n");
            continue;
        }

        if      (choice ==  1) menuAddDriver();
        else if (choice ==  2) menuAddPassenger();
        else if (choice ==  3) menuRequestRide();
        else if (choice ==  4) menuCompleteRide();
        else if (choice ==  5) displayTopDrivers();
        else if (choice ==  6) displayAvailableVehicles();
        else if (choice ==  7) menuUpdateLocation();
        else if (choice ==  8) menuDeleteDriver();
        else if (choice ==  9) displayBookingHistory();
        else if (choice == 10) menuDriverEarnings();
        else if (choice == 11) displayFrequentPairs();
        else if (choice == 12) menuRangeSearch();
        else if (choice == 13) saveData();
        else if (choice == 14) running = 0;
        else printf("  ! Invalid choice. Enter 1 to 14.\n");
    }

    printf("Goodbye!\n");
    return 0;
}
