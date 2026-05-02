#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <conio.h>
#include <windows.h>

#define MAX_USERS       100
#define MAX_STR         100
#define MAX_MOOD        50
#define USERS_FILE      "users.txt"
#define SONGS_FILE      "songs.txt"
#define HISTORY_FILE    "history.txt"
#define PENDING_FILE    "pending_songs.txt"

void setColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}
void resetColor() { setColor(7); }

typedef struct Song {
    int          id;
    char         title[MAX_STR];
    char         artist[MAX_STR];
    char         mood[MAX_MOOD];
    int          playCount;
    struct Song* next;
} Song;

typedef struct HistoryNode {
    char              songTitle[MAX_STR];
    char              artist[MAX_STR];
    char              mood[MAX_MOOD];
    struct HistoryNode* next;
} HistoryNode;

typedef struct {
    HistoryNode* top;
    int          count;
} HistoryStack;

typedef struct PendingNode {
    char              submittedBy[MAX_STR];
    char              songTitle[MAX_STR];
    char              artist[MAX_STR];
    char              mood[MAX_MOOD];
    struct PendingNode* next;
} PendingNode;

typedef struct {
    PendingNode* top;
    int          count;
} PendingStack;

typedef struct PlaylistNode {
    int                songId;
    char               songTitle[MAX_STR];
    char               artist[MAX_STR];
    struct PlaylistNode* next;
} PlaylistNode;

typedef struct {
    PlaylistNode* front;
    PlaylistNode* rear;
    int           count;
} PlaylistQueue;

typedef struct {
    char username[MAX_STR];
    char password[MAX_STR];
} User;

typedef struct {
    Song* head;
    int   size;
    int   nextId;
} MusicLibrary;

/* ─────────────────────────────────────────
   FORWARD DECLARATIONS
───────────────────────────────────────── */
void pendingPush(const char* by, const char* title,
                 const char* artist, const char* mood);
void loadPendingStack(void);
void savePendingStack(void);
void moodTransitionMenu(void);

/* ─────────────────────────────────────────
   GLOBALS
───────────────────────────────────────── */
User         users[MAX_USERS];
int          userCount    = 0;
MusicLibrary library      = {NULL, 0, 1};
HistoryStack history      = {NULL, 0};
PlaylistQueue playlist    = {NULL, NULL, 0};
PendingStack pendingStack = {NULL, 0};
char         currentUser[MAX_STR] = "";

/* ─────────────────────────────────────────
   UTILITY HELPERS
───────────────────────────────────────── */
void clearScreen() { system("cls"); }

void pressEnter() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    setColor(8);
    printf("\n  Press Enter to continue...");
    resetColor();
    fflush(stdout);
    while ((c = getchar()) != '\n' && c != EOF);
}


void pressEnterAnimated() {
    int i;
    for (i = 2; i >= 1; i--) {
        setColor(14);
        printf("\r  Continuing in %d second%s... ", i, i == 1 ? "" : "s");
        resetColor();
        fflush(stdout);
        Sleep(1000);
    }
    printf("\r                                  \r");
    fflush(stdout);
}

void printLine(char c, int len) {
    int i;
    setColor(8);
    for (i = 0; i < len; i++) putchar(c);
    putchar('\n');
    resetColor();
}

#define BOX_W        77
#define LEFT_OUTER   25
#define LEFT_INNER   23
#define RIGHT_OUTER  45
#define RIGHT_INNER  43


static void drawStatusBar() {
    time_t t = time(NULL);
    struct tm* tm_info = localtime(&t);
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", tm_info);

    int dayOfYear = tm_info->tm_yday;
    const char* sotdSongs[] = {
        "Blinding Lights",  "Anti-Hero",        "Levitating",
        "As It Was",        "Stay",              "Peaches",
        "Good 4 U",         "Montero",           "Drivers License",
        "Save Your Tears",  "Industry Baby",     "Happier Than Ever",
        "Heat Waves",       "Shivers",           "Easy On Me"
    };
    const char* sotdArtists[] = {
        "The Weeknd",       "Taylor Swift",      "Dua Lipa",
        "Harry Styles",     "The Kid LAROI",     "Justin Bieber",
        "Olivia Rodrigo",   "Lil Nas X",         "Olivia Rodrigo",
        "The Weeknd",       "Lil Nas X",         "Billie Eilish",
        "Glass Animals",    "Ed Sheeran",        "Adele"
    };
    int sotdCount = 15;
    int sotdIdx   = dayOfYear % sotdCount;
    char sotdLabel[80];
    snprintf(sotdLabel, sizeof(sotdLabel), "  * SONG OF THE DAY:  %s  -  %s",
             sotdSongs[sotdIdx], sotdArtists[sotdIdx]);

    
    char centre[] = "EMOTUNE SYSTEM v1.1";
    char userSeg[40];
    snprintf(userSeg, sizeof(userSeg), " USER: %-14s", currentUser);
    
    char dateSeg[20];
    snprintf(dateSeg, sizeof(dateSeg), "DATE: %s ", dateStr);

    int inner = BOX_W - 2;

    setColor(11);
    printf("\xC9"); 
    int i; for (i = 0; i < inner; i++) printf("\xCD"); 
    printf("\xBB\n"); 

    printf("\xBA"); 
    setColor(14); printf("%s", userSeg);
    int used = (int)strlen(userSeg) + (int)strlen(dateSeg);
    int gap  = inner - used;
    int lpad = (gap - (int)strlen(centre)) / 2;
    int rpad = gap - (int)strlen(centre) - lpad;
    setColor(10);
    for (i = 0; i < lpad; i++) putchar(' ');
    printf("%s", centre);
    for (i = 0; i < rpad; i++) putchar(' ');
    setColor(9); printf("%s", dateSeg);
    setColor(11); printf("\xBA\n"); /* ║ */

    setColor(8);
    printf("\xCC"); for (i = 0; i < inner; i++) printf("\xC4"); printf("\xB9\n");

    setColor(8); printf("\xBA");
    setColor(13); 
    int sotdLen = (int)strlen(sotdLabel);
    printf("%s", sotdLabel);
    for (i = sotdLen; i < inner; i++) putchar(' ');
    setColor(8); printf("\xBA\n");

    setColor(11);
    printf("\xC8"); for (i = 0; i < inner; i++) printf("\xCD"); printf("\xBC\n");
    resetColor();
}

/* ══ Two-panel header row ═══════════════════════════════════
   ╔═══════════════════════════╗   ╔══════════════════════════════════════════════╗
   ║      NAVIGATION           ║   ║          SYSTEM ACTIVITY / LIST VIEW         ║
   ╠═══════════════════════════╣   ╠══════════════════════════════════════════════╣  */
static void drawPanelHeader(const char* leftTitle, const char* rightTitle) {
    int i;
    setColor(11);
    printf("\xC9"); for (i=0;i<LEFT_INNER+2;i++) printf("\xCD"); printf("\xBB");
    printf("   ");
    printf("\xC9"); for (i=0;i<RIGHT_INNER+2;i++) printf("\xCD"); printf("\xBB\n");

    int llen = (int)strlen(leftTitle);
    int llpad = (LEFT_INNER - llen) / 2;
    int lrpad = LEFT_INNER - llen - llpad;
    printf("\xBA "); setColor(14);
    for (i=0;i<llpad;i++) putchar(' ');
    printf("%s", leftTitle);
    for (i=0;i<lrpad;i++) putchar(' ');
    setColor(11); printf(" \xBA");

    printf("   ");

    int rlen = (int)strlen(rightTitle);
    int rlpad = (RIGHT_INNER - rlen) / 2;
    int rrpad = RIGHT_INNER - rlen - rlpad;
    printf("\xBA "); setColor(14);
    for (i=0;i<rlpad;i++) putchar(' ');
    printf("%s", rightTitle);
    for (i=0;i<rrpad;i++) putchar(' ');
    setColor(11); printf(" \xBA\n");

    printf("\xCC"); for (i=0;i<LEFT_INNER+2;i++) printf("\xCD"); printf("\xB9");
    printf("   ");
    printf("\xCC"); for (i=0;i<RIGHT_INNER+2;i++) printf("\xCD"); printf("\xB9\n");
    resetColor();
}

static void drawRow(int leftColor,  const char* leftText,
                    int rightColor, const char* rightText) {
    int i;
    setColor(11); printf("\xBA "); 
    setColor(leftColor);
    int llen = (int)strlen(leftText);
    printf("%s", leftText);
    for (i = llen; i < LEFT_INNER; i++) putchar(' ');
    setColor(11); printf(" \xBA   \xBA "); 
    setColor(rightColor);
    int rlen = (int)strlen(rightText);
    printf("%s", rightText);
    for (i = rlen; i < RIGHT_INNER; i++) putchar(' ');
    setColor(11); printf(" \xBA\n"); 
    resetColor();
}

static void drawEmptyRow() { drawRow(7,"",7,""); }

static void drawPanelFooter() {
    int i;
    setColor(11);
    printf("\xC8"); for (i=0;i<LEFT_INNER+2;i++) printf("\xCD"); printf("\xBC");
    printf("   ");
    printf("\xC8"); for (i=0;i<RIGHT_INNER+2;i++) printf("\xCD"); printf("\xBC\n");
    resetColor();
}

char nowPlayingTitle[MAX_STR]  = "";
char nowPlayingArtist[MAX_STR] = "";
int  nowPlayingActive          = 0;

static void drawNowPlayingBar() {
    int inner = BOX_W - 2;
    int i;
    setColor(8);
    printf("\xC9"); for (i=0;i<inner;i++) printf("\xCD"); printf("\xBB\n");
    printf("\xBA ");

    if (nowPlayingActive) {
        char label[MAX_STR * 2];
        snprintf(label, sizeof(label), "%s - %s", nowPlayingTitle, nowPlayingArtist);
        if ((int)strlen(label) > 40) label[40] = '\0';

        setColor(14); printf("NOW PLAYING: ");
        setColor(10); printf("%-40s", label);
        setColor(11); printf("  ");
        const char* bars = "\xDF\xDC\xDB\xDB\xDB\xDB\xDB";
        setColor(10); printf("%s", bars);
        setColor(14); printf(" 100%%");
        int used = 13 + 40 + 2 + 7 + 5;
        for (i = used; i < inner - 1; i++) putchar(' ');
    } else {
        setColor(8); printf("%-*s", inner - 1, "  No song playing yet. Select a mood to begin!");
    }

    setColor(8); printf("\xBA\n");
    printf("\xC8"); for (i=0;i<inner;i++) printf("\xCD"); printf("\xBC\n");
    resetColor();
}

void strToLower(char* dest, const char* src) {
    int i;
    for (i = 0; src[i]; i++) dest[i] = tolower((unsigned char)src[i]);
    dest[i] = '\0';
}

/* ─────────────────────────────────────────
   ANIMATIONS
───────────────────────────────────────── */

void typeWrite(const char* str, int delayMs) {
    int i;
    for (i = 0; str[i]; i++) {
        putchar(str[i]);
        fflush(stdout);
        Sleep(delayMs);
    }
}

void spinnerAnim(int durationMs, const char* label) {
    const char frames[] = {'|', '/', '-', '\\'};
    int ticks = durationMs / 80;
    int i;
    for (i = 0; i < ticks; i++) {
        setColor(10);
        printf("\r  %c  %s", frames[i % 4], label);
        fflush(stdout);
        Sleep(80);
    }
    printf("\r                                        \r");
    fflush(stdout);
    resetColor();
}

void matrixIntro() {
    const char* chars = "EMOTUNE#@%&*~+-=";
    int cols = 68, row, col;
    setColor(10);
    for (row = 0; row < 3; row++) {
        for (col = 0; col < cols; col++) {
            if (rand() % 3 == 0)
                putchar(chars[rand() % 16]);
            else
                putchar(' ');
        }
        putchar('\n');
        Sleep(120);
    }
    resetColor();
}

static void printLogoRow(int row) {
    int colors[7] = {12, 9, 10, 14, 11, 13, 5};

    const char* rows[6] = {
        "  ______  __  __   ____  ______  _  _  _  _  ______ ",
        " |  ____||  \\/  | / __ \\|__  __|| || || || ||  ____|",
        " | |__   | |\\/| || |  | |  | |  | || || || || |__   ",
        " |  __|  | |  | || |  | |  | |  | || || || ||  __|  ",
        " | |____ | |  | || |__| |  | |  | ||_|| ||_|| |____ ",
        " |______||_|  |_| \\____/   |_|  |_|(_/ \\_/(_||______|"
    };
    
    int splits[7] = {10, 18, 27, 35, 40, 51, 9999};
    const char* line = rows[row];
    int len = (int)strlen(line);
    int col = 0, seg = 0;
    for (col = 0; col < len; col++) {
        if (col >= splits[seg] && seg < 6) seg++;
        setColor(colors[seg]);
        putchar(line[col]);
    }
    putchar('\n');
    resetColor();
}

void printColoredLogo() {
    int i;
    printf("\n");
    for (i = 0; i < 6; i++) printLogoRow(i);
    setColor(14);
    printf("              ~  Tune out your Emotions  ~\n");
    resetColor();
}

void printHeader(const char* title) {
    clearScreen();
    printColoredLogo(); 
    {
        time_t t2 = time(NULL);
        struct tm* tm2 = localtime(&t2);
        char ds[20]; strftime(ds, sizeof(ds), "%Y-%m-%d", tm2);
        int inner = BOX_W - 2, i;

        
        setColor(11);
        printf("\xC9"); for(i=0;i<inner;i++) printf("\xCD"); printf("\xBB\n");

        printf("\xBA ");
        setColor(14); printf("USER: %-14s", currentUser);

        char userSeg[20]; snprintf(userSeg, sizeof(userSeg), "USER: %-14s", currentUser);
        char dateSeg[20]; snprintf(dateSeg, sizeof(dateSeg), "DATE: %s ", ds);
        int usedW = (int)strlen(userSeg) + (int)strlen(dateSeg);
        int gap2  = inner - 1 - usedW;
        int lp    = (gap2 - (int)strlen(title)) / 2;
        int rp    = gap2 - (int)strlen(title) - lp;
        int j;
        for(j=0;j<lp;j++) putchar(' ');
        setColor(11); printf("%s", title);
        for(j=0;j<rp;j++) putchar(' ');
        setColor(9);  printf("%s", dateSeg);
        setColor(11); printf("\xBA\n");

        printf("\xC8"); for(i=0;i<inner;i++) printf("\xCD"); printf("\xBC\n");
        resetColor();
    }
    printf("\n");
}

void maskInput(char* buf, int maxLen) {
    int i = 0;
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == '\b') {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (i < maxLen - 1) {
            buf[i++] = ch;
            putchar('*');
        }
    }
    buf[i] = '\0';
    printf("\n");
}

/* ─────────────────────────────────────────
   MUSIC LIBRARY 
───────────────────────────────────────── */
void addSong(const char* title, const char* artist,
             const char* mood, int playCount, int id) {
    Song* newSong = (Song*)malloc(sizeof(Song));
    if (!newSong) return;

    newSong->id = (id == -1) ? library.nextId : id;
    if (id != -1 && id >= library.nextId) library.nextId = id + 1;
    else if (id == -1) library.nextId++;

    strncpy(newSong->title,  title,  MAX_STR - 1);
    strncpy(newSong->artist, artist, MAX_STR - 1);
    strncpy(newSong->mood,   mood,   MAX_MOOD - 1);
    newSong->title[MAX_STR-1]  = '\0';
    newSong->artist[MAX_STR-1] = '\0';
    newSong->mood[MAX_MOOD-1]  = '\0';
    newSong->playCount = playCount;
    newSong->next = NULL;

    if (!library.head) {
        library.head = newSong;
    } else {
        Song* cur = library.head;
        while (cur->next) cur = cur->next;
        cur->next = newSong;
    }
    library.size++;
}

Song* getSongById(int id) {
    Song* cur = library.head;
    while (cur) {
        if (cur->id == id) return cur;
        cur = cur->next;
    }
    return NULL;
}

Song* searchByTitle(const char* query) {
    char qLow[MAX_STR], tLow[MAX_STR];
    strToLower(qLow, query);
    Song* cur = library.head;
    while (cur) {
        strToLower(tLow, cur->title);
        if (strstr(tLow, qLow)) return cur;
        cur = cur->next;
    }
    return NULL;
}

void sortByPlayCount() {
    if (!library.head || !library.head->next) return;
    int swapped;
    do {
        swapped = 0;
        Song* cur = library.head;
        while (cur->next) {
            if (cur->playCount < cur->next->playCount) {
               
                int   tmpId  = cur->id;         cur->id        = cur->next->id;        cur->next->id        = tmpId;
                int   tmpPc  = cur->playCount;  cur->playCount = cur->next->playCount; cur->next->playCount = tmpPc;
                char  tmpT[MAX_STR], tmpA[MAX_STR], tmpM[MAX_MOOD];
                strcpy(tmpT, cur->title);  strcpy(cur->title,  cur->next->title);  strcpy(cur->next->title,  tmpT);
                strcpy(tmpA, cur->artist); strcpy(cur->artist, cur->next->artist); strcpy(cur->next->artist, tmpA);
                strcpy(tmpM, cur->mood);   strcpy(cur->mood,   cur->next->mood);   strcpy(cur->next->mood,   tmpM);
                swapped = 1;
            }
            cur = cur->next;
        }
    } while (swapped);
}

Song* getRandomByMood(const char* mood) {
    char moodLow[MAX_MOOD], curMood[MAX_MOOD];
    strToLower(moodLow, mood);

    Song* matches[500];
    int   count = 0;
    Song* cur = library.head;

    while (cur) {
        strToLower(curMood, cur->mood);
        if (strcmp(curMood, moodLow) == 0) matches[count++] = cur;
        cur = cur->next;
    }
    if (count == 0) {
        
        cur = library.head;
        while (cur) {
            strToLower(curMood, cur->mood);
            if (strcmp(curMood, "others") == 0) matches[count++] = cur;
            cur = cur->next;
        }
    }
    if (count == 0) return NULL;
    return matches[rand() % count];
}

typedef struct BSTNode {
    int          songId;
    char         title[MAX_STR];
    char         artist[MAX_STR];
    struct BSTNode* left;
    struct BSTNode* right;
} BSTNode;

BSTNode* bstRoot = NULL;

BSTNode* bstInsert(BSTNode* root, int id, const char* title, const char* artist) {
    if (!root) {
        BSTNode* n = (BSTNode*)malloc(sizeof(BSTNode));
        if (!n) return NULL;
        n->songId = id;
        strncpy(n->title,  title,  MAX_STR - 1); n->title[MAX_STR-1]  = '\0';
        strncpy(n->artist, artist, MAX_STR - 1); n->artist[MAX_STR-1] = '\0';
        n->left = n->right = NULL;
        return n;
    }
    if (id < root->songId)  root->left  = bstInsert(root->left,  id, title, artist);
    else if (id > root->songId) root->right = bstInsert(root->right, id, title, artist);
    return root;
}

BSTNode* bstSearch(BSTNode* root, int id) {
    if (!root || root->songId == id) return root;
    if (id < root->songId) return bstSearch(root->left,  id);
    return bstSearch(root->right, id);
}

void buildBST() {
    Song* cur = library.head;
    while (cur) {
        bstRoot = bstInsert(bstRoot, cur->id, cur->title, cur->artist);
        cur = cur->next;
    }
}

#define HASH_SIZE 211   
#define HASH_EMPTY -1

int hashTable[HASH_SIZE];   

void hashInit() {
    int i;
    for (i = 0; i < HASH_SIZE; i++) hashTable[i] = HASH_EMPTY;
}

unsigned int hashStr(const char* s) {
    unsigned int h = 5381;
    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h % HASH_SIZE;
}

void hashInsertUser(int idx) {
    unsigned int h = hashStr(users[idx].username);
    while (hashTable[h] != HASH_EMPTY) h = (h + 1) % HASH_SIZE;
    hashTable[h] = idx;
}

int hashFindUser(const char* username) {
    unsigned int h = hashStr(username);
    int tries = 0;
    while (hashTable[h] != HASH_EMPTY && tries < HASH_SIZE) {
        if (strcmp(users[hashTable[h]].username, username) == 0)
            return hashTable[h];
        h = (h + 1) % HASH_SIZE;
        tries++;
    }
    return -1;
}

#define MAX_IDS 1000
int sortedIds[MAX_IDS];
int sortedIdsCount = 0;

void buildSortedIdArray() {
    Song* cur = library.head;
    sortedIdsCount = 0;
    while (cur && sortedIdsCount < MAX_IDS) {
        sortedIds[sortedIdsCount++] = cur->id;
        cur = cur->next;
    }
    int i, j, minIdx, tmp;
    for (i = 0; i < sortedIdsCount - 1; i++) {
        minIdx = i;
        for (j = i + 1; j < sortedIdsCount; j++)
            if (sortedIds[j] < sortedIds[minIdx]) minIdx = j;
        tmp = sortedIds[i]; sortedIds[i] = sortedIds[minIdx]; sortedIds[minIdx] = tmp;
    }
}

/* ═══════════════════════════════════════════════════════════════
  Song ID
═══════════════════════════════════════════════════════════════ */
int binarySearchId(int targetId) {
    int lo = 0, hi = sortedIdsCount - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (sortedIds[mid] == targetId) return mid;
        if (sortedIds[mid] < targetId)  lo = mid + 1;
        else                             hi = mid - 1;
    }
    return -1;
}

/* ═══════════════════════════════════════════════════════════════
   Sort Song
═══════════════════════════════════════════════════════════════ */
void mergeSortedHalves(Song** arr, int lo, int mid, int hi) {
    int n1 = mid - lo + 1, n2 = hi - mid;
    int i, j, k;
    Song** L = (Song**)malloc(n1 * sizeof(Song*));
    Song** R = (Song**)malloc(n2 * sizeof(Song*));
    if (!L || !R) { free(L); free(R); return; }
    for (i = 0; i < n1; i++) L[i] = arr[lo + i];
    for (j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];
    i = 0; j = 0; k = lo;
    while (i < n1 && j < n2) {
        if (strcmp(L[i]->title, R[j]->title) <= 0) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    free(L); free(R);
}

void mergeSortSongs(Song** arr, int lo, int hi) {
    if (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        mergeSortSongs(arr, lo,     mid);
        mergeSortSongs(arr, mid + 1, hi);
        mergeSortedHalves(arr, lo, mid, hi);
    }
}

/* ─────────────────────────────────────────
   STACK OPERATIONS (Listening History)
───────────────────────────────────────── */
void stackPush(const char* title, const char* artist, const char* mood) {
    HistoryNode* node = (HistoryNode*)malloc(sizeof(HistoryNode));
    if (!node) return;
    strncpy(node->songTitle, title,  MAX_STR - 1);
    strncpy(node->artist,    artist, MAX_STR - 1);
    strncpy(node->mood,      mood,   MAX_MOOD - 1);
    node->songTitle[MAX_STR-1] = node->artist[MAX_STR-1] = node->mood[MAX_MOOD-1] = '\0';
    node->next   = history.top;
    history.top  = node;
    history.count++;
}

void displayHistory() {
    if (!history.top) {
        setColor(14); printf("  (No history yet)\n"); resetColor(); return;
    }
    HistoryNode* cur = history.top;
    int i = 1;
    while (cur) {
        setColor(11); printf("  %2d. ", i++);
        setColor(10); printf("%-30s", cur->songTitle);
        setColor(7);  printf(" -- %-22s", cur->artist);
        setColor(13); printf("[%s]\n", cur->mood);
        resetColor();
        cur = cur->next;
    }
}

/* ─────────────────────────────────────────
   QUEUE OPERATIONS (Playlist)
───────────────────────────────────────── */
void queueEnqueue(int id, const char* title, const char* artist) {
    PlaylistNode* node = (PlaylistNode*)malloc(sizeof(PlaylistNode));
    if (!node) return;
    node->songId = id;
    strncpy(node->songTitle, title,  MAX_STR - 1);
    strncpy(node->artist,    artist, MAX_STR - 1);
    node->songTitle[MAX_STR-1] = node->artist[MAX_STR-1] = '\0';
    node->next = NULL;

    if (!playlist.rear) {
        playlist.front = playlist.rear = node;
    } else {
        playlist.rear->next = node;
        playlist.rear = node;
    }
    playlist.count++;
    setColor(10); printf("  + Added to playlist: ");
    setColor(7);  printf("%s -- %s\n", title, artist);
    resetColor();
}

void queueDequeue() {
    if (!playlist.front) {
        setColor(12); printf("  ! Playlist is empty!\n"); resetColor(); return;
    }
    PlaylistNode* tmp = playlist.front;
    printf("\n");
    setColor(14); printf("  Playing from playlist:\n");
    setColor(10); printf("  Song   : %s\n", tmp->songTitle);
    setColor(11); printf("  Artist : %s\n", tmp->artist);
    resetColor();

    Song* s = getSongById(tmp->songId);
    if (s) {
        s->playCount++;
        stackPush(s->title, s->artist, s->mood);
    }

    playlist.front = playlist.front->next;
    if (!playlist.front) playlist.rear = NULL;
    playlist.count--;
    free(tmp);
}

void displayPlaylist() {
    if (!playlist.front) {
        setColor(14); printf("  (Playlist is empty)\n"); resetColor(); return;
    }
    PlaylistNode* cur = playlist.front;
    int i = 1;
    while (cur) {
        setColor(11); printf("  %2d. ", i++);
        setColor(10); printf("%-30s", cur->songTitle);
        setColor(7);  printf(" -- %s\n", cur->artist);
        resetColor();
        cur = cur->next;
    }
}

/* ─────────────────────────────────────────
   FILE HANDLING
───────────────────────────────────────── */
void saveUsers() {
    int i;
    FILE* f = fopen(USERS_FILE, "w");
    if (!f) return;
    for (i = 0; i < userCount; i++)
        fprintf(f, "%s|%s\n", users[i].username, users[i].password);
    fclose(f);
}

void loadUsers() {
    FILE* f = fopen(USERS_FILE, "r");
    if (!f) return;
    char line[MAX_STR * 2];
    while (fgets(line, sizeof(line), f) && userCount < MAX_USERS) {
        char* sep = strchr(line, '|');
        if (!sep) continue;
        *sep = '\0';
        char* pw = sep + 1;
        pw[strcspn(pw, "\n")] = '\0';
        strncpy(users[userCount].username, line, MAX_STR - 1);
        strncpy(users[userCount].password, pw,   MAX_STR - 1);
        userCount++;
    }
    fclose(f);
}

void saveSongs() {
    FILE* f = fopen(SONGS_FILE, "w");
    if (!f) return;
    Song* cur = library.head;
    while (cur) {
        fprintf(f, "%d|%s|%s|%s|%d\n",
                cur->id, cur->title, cur->artist, cur->mood, cur->playCount);
        cur = cur->next;
    }
    fclose(f);
}

void loadSongs() {
    FILE* f = fopen(SONGS_FILE, "r");
    if (!f) return;
    char line[MAX_STR * 3];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = '\0';
        char* tok;
        char  parts[5][MAX_STR];
        int   p = 0;
        tok = strtok(line, "|");
        while (tok && p < 5) { strncpy(parts[p++], tok, MAX_STR - 1); tok = strtok(NULL, "|"); }
        if (p < 5) continue;
        addSong(parts[1], parts[2], parts[3], atoi(parts[4]), atoi(parts[0]));
    }
    fclose(f);
}

void savePendingSong(const char* title, const char* artist, const char* mood) {
    FILE* f = fopen(PENDING_FILE, "a");
    if (!f) return;
    fprintf(f, "%s|%s|%s|%s\n", currentUser, title, artist, mood);
    fclose(f);
}

/* ─────────────────────────────────────────
   SEED DEFAULT SONGS  (50 per mood)
───────────────────────────────────────── */
void seedDefaultSongs() {

    /* ── HAPPY (50) ── */
    addSong("Happy",                        "Pharrell Williams",       "happy", 0, -1);
    addSong("Can't Stop the Feeling",       "Justin Timberlake",       "happy", 0, -1);
    addSong("Good as Hell",                 "Lizzo",                   "happy", 0, -1);
    addSong("Dancing Queen",                "ABBA",                    "happy", 0, -1);
    addSong("Shake It Off",                 "Taylor Swift",            "happy", 0, -1);
    addSong("Uptown Funk",                  "Bruno Mars",              "happy", 0, -1);
    addSong("Levitating",                   "Dua Lipa",                "happy", 0, -1);
    addSong("Blinding Lights",              "The Weeknd",              "happy", 0, -1);
    addSong("Don't Stop Me Now",            "Queen",                   "happy", 0, -1);
    addSong("Walking on Sunshine",          "Katrina & The Waves",     "happy", 0, -1);
    addSong("Sunny",                        "Bobby Hebb",              "happy", 0, -1);
    addSong("I Gotta Feeling",              "Black Eyed Peas",         "happy", 0, -1);
    addSong("Celebration",                  "Kool & The Gang",         "happy", 0, -1);
    addSong("Good Feeling",                 "Flo Rida",                "happy", 0, -1);
    addSong("Best Day of My Life",          "American Authors",        "happy", 0, -1);
    addSong("On Top of the World",          "Imagine Dragons",         "happy", 0, -1);
    addSong("Happy Together",               "The Turtles",             "happy", 0, -1);
    addSong("Here Comes the Sun",           "The Beatles",             "happy", 0, -1);
    addSong("Lovely Day",                   "Bill Withers",            "happy", 0, -1);
    addSong("Good Life",                    "OneRepublic",             "happy", 0, -1);
    addSong("Roar",                         "Katy Perry",              "happy", 0, -1);
    addSong("Firework",                     "Katy Perry",              "happy", 0, -1);
    addSong("Love on Top",                  "Beyonce",                 "happy", 0, -1);
    addSong("Juice",                        "Lizzo",                   "happy", 0, -1);
    addSong("Dynamite",                     "BTS",                     "happy", 0, -1);
    addSong("Permission to Dance",          "BTS",                     "happy", 0, -1);
    addSong("Butter",                       "BTS",                     "happy", 0, -1);
    addSong("Fun",                          "Pharrell Williams",       "happy", 0, -1);
    addSong("Girls Just Want to Have Fun",  "Cyndi Lauper",            "happy", 0, -1);
    addSong("9 to 5",                       "Dolly Parton",            "happy", 0, -1);
    addSong("Eye of the Tiger",             "Survivor",                "happy", 0, -1);
    addSong("We Are the Champions",         "Queen",                   "happy", 0, -1);
    addSong("Feeling Good",                 "Nina Simone",             "happy", 0, -1);
    addSong("Happy Days",                   "Pratt & McClain",         "happy", 0, -1);
    addSong("Surfin USA",                   "The Beach Boys",          "happy", 0, -1);
    addSong("Jump Around",                  "House of Pain",           "happy", 0, -1);
    addSong("Mr. Brightside",               "The Killers",             "happy", 0, -1);
    addSong("Stolen Dance",                 "Milky Chance",            "happy", 0, -1);
    addSong("Feel Good Inc.",               "Gorillaz",                "happy", 0, -1);
    addSong("High Hopes",                   "Panic At The Disco",      "happy", 0, -1);
    addSong("Shut Up and Dance",            "WALK THE MOON",           "happy", 0, -1);
    addSong("Cheap Thrills",                "Sia",                     "happy", 0, -1);
    addSong("22",                           "Taylor Swift",            "happy", 0, -1);
    addSong("Perfect",                      "Ed Sheeran",              "happy", 0, -1);
    addSong("Watermelon Sugar",             "Harry Styles",            "happy", 0, -1);
    addSong("Golden",                       "Harry Styles",            "happy", 0, -1);
    addSong("As It Was",                    "Harry Styles",            "happy", 0, -1);
    addSong("Sunflower",                    "Post Malone",             "happy", 0, -1);
    addSong("Roses",                        "SAINt JHN",               "happy", 0, -1);
    addSong("Better Together",              "Jack Johnson",            "happy", 0, -1);

    /* ── SAD (50) ── */
    addSong("Someone Like You",             "Adele",                   "sad", 0, -1);
    addSong("The Night We Met",             "Lord Huron",              "sad", 0, -1);
    addSong("Skinny Love",                  "Bon Iver",                "sad", 0, -1);
    addSong("Fix You",                      "Coldplay",                "sad", 0, -1);
    addSong("Let Her Go",                   "Passenger",               "sad", 0, -1);
    addSong("Hello",                        "Adele",                   "sad", 0, -1);
    addSong("When the Party's Over",        "Billie Eilish",           "sad", 0, -1);
    addSong("All I Want",                   "Kodaline",                "sad", 0, -1);
    addSong("The Scientist",                "Coldplay",                "sad", 0, -1);
    addSong("Happier",                      "Ed Sheeran",              "sad", 0, -1);
    addSong("Stay with Me",                 "Sam Smith",               "sad", 0, -1);
    addSong("Too Good at Goodbyes",         "Sam Smith",               "sad", 0, -1);
    addSong("How to Save a Life",           "The Fray",                "sad", 0, -1);
    addSong("Tears in Heaven",              "Eric Clapton",            "sad", 0, -1);
    addSong("Yesterday",                    "The Beatles",             "sad", 0, -1);
    addSong("The Sound of Silence",         "Simon & Garfunkel",       "sad", 0, -1);
    addSong("Hurt",                         "Johnny Cash",             "sad", 0, -1);
    addSong("Black",                        "Pearl Jam",               "sad", 0, -1);
    addSong("Nothing Compares 2 U",         "Sinead O'Connor",         "sad", 0, -1);
    addSong("Wild World",                   "Cat Stevens",             "sad", 0, -1);
    addSong("Back to December",             "Taylor Swift",            "sad", 0, -1);
    addSong("All Too Well",                 "Taylor Swift",            "sad", 0, -1);
    addSong("Driver's License",             "Olivia Rodrigo",          "sad", 0, -1);
    addSong("Good 4 U",                     "Olivia Rodrigo",          "sad", 0, -1);
    addSong("traitor",                      "Olivia Rodrigo",          "sad", 0, -1);
    addSong("Liability",                    "Lorde",                   "sad", 0, -1);
    addSong("Youth",                        "Daughter",                "sad", 0, -1);
    addSong("White Flag",                   "Joseph",                  "sad", 0, -1);
    addSong("Slow Burn",                    "Kacey Musgraves",         "sad", 0, -1);
    addSong("Rainbow",                      "Kacey Musgraves",         "sad", 0, -1);
    addSong("Chicago",                      "Sufjan Stevens",          "sad", 0, -1);
    addSong("Death With Dignity",           "Sufjan Stevens",          "sad", 0, -1);
    addSong("Holocene",                     "Bon Iver",                "sad", 0, -1);
    addSong("Flume",                        "Bon Iver",                "sad", 0, -1);
    addSong("Re: Stacks",                   "Bon Iver",                "sad", 0, -1);
    addSong("Lost Cause",                   "Billie Eilish",           "sad", 0, -1);
    addSong("your power",                   "Billie Eilish",           "sad", 0, -1);
    addSong("My Future",                    "Billie Eilish",           "sad", 0, -1);
    addSong("Breathe Me",                   "Sia",                     "sad", 0, -1);
    addSong("Chandelier",                   "Sia",                     "sad", 0, -1);
    addSong("Mad World",                    "Gary Jules",              "sad", 0, -1);
    addSong("Everybody Hurts",              "R.E.M.",                  "sad", 0, -1);
    addSong("Creep",                        "Radiohead",               "sad", 0, -1);
    addSong("Fake Plastic Trees",           "Radiohead",               "sad", 0, -1);
    addSong("The One That Got Away",        "Katy Perry",              "sad", 0, -1);
    addSong("Demons",                       "Imagine Dragons",         "sad", 0, -1);
    addSong("Human",                        "The Killers",             "sad", 0, -1);
    addSong("Mr. Brightside",               "The Killers",             "sad", 0, -1);
    addSong("Unwell",                       "Matchbox Twenty",         "sad", 0, -1);
    addSong("3 AM",                         "Matchbox Twenty",         "sad", 0, -1);

    /* ── ANGRY (50) ── */
    addSong("In the End",                   "Linkin Park",             "angry", 0, -1);
    addSong("Break Stuff",                  "Limp Bizkit",             "angry", 0, -1);
    addSong("Numb",                         "Linkin Park",             "angry", 0, -1);
    addSong("Given Up",                     "Linkin Park",             "angry", 0, -1);
    addSong("Killing in the Name",          "Rage Against the Machine","angry", 0, -1);
    addSong("Crawling",                     "Linkin Park",             "angry", 0, -1);
    addSong("Faint",                        "Linkin Park",             "angry", 0, -1);
    addSong("Papercut",                     "Linkin Park",             "angry", 0, -1);
    addSong("One Step Closer",              "Linkin Park",             "angry", 0, -1);
    addSong("Blind",                        "Korn",                    "angry", 0, -1);
    addSong("Freak on a Leash",             "Korn",                    "angry", 0, -1);
    addSong("Chop Suey!",                   "System of a Down",        "angry", 0, -1);
    addSong("B.Y.O.B.",                     "System of a Down",        "angry", 0, -1);
    addSong("Toxicity",                     "System of a Down",        "angry", 0, -1);
    addSong("Down with the Sickness",       "Disturbed",               "angry", 0, -1);
    addSong("Stricken",                     "Disturbed",               "angry", 0, -1);
    addSong("Bulls on Parade",              "Rage Against the Machine","angry", 0, -1);
    addSong("Wake Up",                      "Rage Against the Machine","angry", 0, -1);
    addSong("Master of Puppets",            "Metallica",               "angry", 0, -1);
    addSong("Enter Sandman",                "Metallica",               "angry", 0, -1);
    addSong("Battery",                      "Metallica",               "angry", 0, -1);
    addSong("You Shook Me All Night Long",  "AC/DC",                   "angry", 0, -1);
    addSong("Highway to Hell",              "AC/DC",                   "angry", 0, -1);
    addSong("Thunderstruck",                "AC/DC",                   "angry", 0, -1);
    addSong("Smells Like Teen Spirit",      "Nirvana",                 "angry", 0, -1);
    addSong("Heart-Shaped Box",             "Nirvana",                 "angry", 0, -1);
    addSong("Rape Me",                      "Nirvana",                 "angry", 0, -1);
    addSong("Bombtrack",                    "Rage Against the Machine","angry", 0, -1);
    addSong("Cochise",                      "Audioslave",              "angry", 0, -1);
    addSong("Like a Stone",                 "Audioslave",              "angry", 0, -1);
    addSong("Gasoline",                     "Halsey",                  "angry", 0, -1);
    addSong("You Need to Calm Down",        "Taylor Swift",            "angry", 0, -1);
    addSong("You Oughta Know",              "Alanis Morissette",       "angry", 0, -1);
    addSong("Ironic",                       "Alanis Morissette",       "angry", 0, -1);
    addSong("So What",                      "Pink",                    "angry", 0, -1);
    addSong("Bad Blood",                    "Taylor Swift",            "angry", 0, -1);
    addSong("Traitor",                      "Olivia Rodrigo",          "angry", 0, -1);
    addSong("F.F.F.",                       "Bebe Rexha",              "angry", 0, -1);
    addSong("Fighter",                      "Christina Aguilera",      "angry", 0, -1);
    addSong("Since U Been Gone",            "Kelly Clarkson",          "angry", 0, -1);
    addSong("Before He Cheats",             "Carrie Underwood",        "angry", 0, -1);
    addSong("Cry",                          "Rihanna",                 "angry", 0, -1);
    addSong("Stronger",                     "Kanye West",              "angry", 0, -1);
    addSong("Power",                        "Kanye West",              "angry", 0, -1);
    addSong("HUMBLE.",                      "Kendrick Lamar",          "angry", 0, -1);
    addSong("DNA.",                         "Kendrick Lamar",          "angry", 0, -1);
    addSong("m.A.A.d city",                 "Kendrick Lamar",          "angry", 0, -1);
    addSong("Till I Collapse",              "Eminem",                  "angry", 0, -1);
    addSong("Lose Yourself",                "Eminem",                  "angry", 0, -1);
    addSong("Without Me",                   "Eminem",                  "angry", 0, -1);

    /* ── SCARED (50) ── */
    addSong("Fear of the Dark",             "Iron Maiden",             "scared", 0, -1);
    addSong("Breathe (2 AM)",               "Anna Nalick",             "scared", 0, -1);
    addSong("Everybody's Fool",             "Evanescence",             "scared", 0, -1);
    addSong("Haunted",                      "Evanescence",             "scared", 0, -1);
    addSong("Bring Me to Life",             "Evanescence",             "scared", 0, -1);
    addSong("My Immortal",                  "Evanescence",             "scared", 0, -1);
    addSong("Going Under",                  "Evanescence",             "scared", 0, -1);
    addSong("Lithium",                      "Evanescence",             "scared", 0, -1);
    addSong("Tourniquet",                   "Evanescence",             "scared", 0, -1);
    addSong("Whisper",                      "Evanescence",             "scared", 0, -1);
    addSong("Monster",                      "Imagine Dragons",         "scared", 0, -1);
    addSong("Demons",                       "Imagine Dragons",         "scared", 0, -1);
    addSong("Bad Liar",                     "Imagine Dragons",         "scared", 0, -1);
    addSong("Natural",                      "Imagine Dragons",         "scared", 0, -1);
    addSong("Believer",                     "Imagine Dragons",         "scared", 0, -1);
    addSong("Radioactive",                  "Imagine Dragons",         "scared", 0, -1);
    addSong("Run Boy Run",                  "Woodkid",                 "scared", 0, -1);
    addSong("Iron",                         "Woodkid",                 "scared", 0, -1);
    addSong("Leave Out All the Rest",       "Linkin Park",             "scared", 0, -1);
    addSong("Numb/Encore",                  "Linkin Park",             "scared", 0, -1);
    addSong("Heavy",                        "Linkin Park",             "scared", 0, -1);
    addSong("Shadow of the Day",            "Linkin Park",             "scared", 0, -1);
    addSong("A Place for My Head",          "Linkin Park",             "scared", 0, -1);
    addSong("The Great Below",              "Nine Inch Nails",         "scared", 0, -1);
    addSong("Something I Can Never Have",   "Nine Inch Nails",         "scared", 0, -1);
    addSong("Hurt",                         "Nine Inch Nails",         "scared", 0, -1);
    addSong("Dead",                         "My Chemical Romance",     "scared", 0, -1);
    addSong("Famous Last Words",            "My Chemical Romance",     "scared", 0, -1);
    addSong("I'm Not Okay",                 "My Chemical Romance",     "scared", 0, -1);
    addSong("Helena",                       "My Chemical Romance",     "scared", 0, -1);
    addSong("Welcome to the Black Parade",  "My Chemical Romance",     "scared", 0, -1);
    addSong("Ghost of You",                 "My Chemical Romance",     "scared", 0, -1);
    addSong("Blood",                        "My Chemical Romance",     "scared", 0, -1);
    addSong("Sleep",                        "My Chemical Romance",     "scared", 0, -1);
    addSong("Disenchanted",                 "My Chemical Romance",     "scared", 0, -1);
    addSong("House of Wolves",              "My Chemical Romance",     "scared", 0, -1);
    addSong("Cemetery Drive",               "My Chemical Romance",     "scared", 0, -1);
    addSong("Cancer",                       "My Chemical Romance",     "scared", 0, -1);
    addSong("I Never Told You What I Do",   "My Chemical Romance",     "scared", 0, -1);
    addSong("The Sharpest Lives",           "My Chemical Romance",     "scared", 0, -1);
    addSong("Nightmare",                    "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Bat Country",                  "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Seize the Day",                "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Fiction",                      "Avenged Sevenfold",       "scared", 0, -1);
    addSong("So Far Away",                  "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Almost Easy",                  "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Carry On",                     "Avenged Sevenfold",       "scared", 0, -1);
    addSong("A Little Piece of Heaven",     "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Hail to the King",             "Avenged Sevenfold",       "scared", 0, -1);
    addSong("Coming Home",                  "Avenged Sevenfold",       "scared", 0, -1);

    /* ── DISGUSTED (50) ── */
    addSong("You Oughta Know",              "Alanis Morissette",       "disgusted", 0, -1);
    addSong("Bad Guy",                      "Billie Eilish",           "disgusted", 0, -1);
    addSong("Sick Boy",                     "The Chainsmokers",        "disgusted", 0, -1);
    addSong("Cry Me a River",               "Justin Timberlake",       "disgusted", 0, -1);
    addSong("Liar",                         "Paramore",                "disgusted", 0, -1);
    addSong("Ignorance",                    "Paramore",                "disgusted", 0, -1);
    addSong("Playing God",                  "Paramore",                "disgusted", 0, -1);
    addSong("Brick by Boring Brick",        "Paramore",                "disgusted", 0, -1);
    addSong("Fake Happy",                   "Paramore",                "disgusted", 0, -1);
    addSong("Hard Times",                   "Paramore",                "disgusted", 0, -1);
    addSong("Told You So",                  "Paramore",                "disgusted", 0, -1);
    addSong("Misery Business",              "Paramore",                "disgusted", 0, -1);
    addSong("That's What You Get",          "Paramore",                "disgusted", 0, -1);
    addSong("Crushcrushcrush",              "Paramore",                "disgusted", 0, -1);
    addSong("Decode",                       "Paramore",                "disgusted", 0, -1);
    addSong("Still Into You",               "Paramore",                "disgusted", 0, -1);
    addSong("Careful",                      "Paramore",                "disgusted", 0, -1);
    addSong("Monster",                      "Paramore",                "disgusted", 0, -1);
    addSong("Feeling Sorry",                "Paramore",                "disgusted", 0, -1);
    addSong("Turn It Off",                  "Paramore",                "disgusted", 0, -1);
    addSong("The Only Exception",           "Paramore",                "disgusted", 0, -1);
    addSong("Careful",                      "Paramore",                "disgusted", 0, -1);
    addSong("All I Wanted",                 "Paramore",                "disgusted", 0, -1);
    addSong("In the Mourning",              "Paramore",                "disgusted", 0, -1);
    addSong("Grow Up",                      "Paramore",                "disgusted", 0, -1);
    addSong("Part II",                      "Paramore",                "disgusted", 0, -1);
    addSong("Now",                          "Paramore",                "disgusted", 0, -1);
    addSong("Fast in My Car",               "Paramore",                "disgusted", 0, -1);
    addSong("Ain't It Fun",                 "Paramore",                "disgusted", 0, -1);
    addSong("Last Hope",                    "Paramore",                "disgusted", 0, -1);
    addSong("Proof",                        "Paramore",                "disgusted", 0, -1);
    addSong("Hate to See Your Heart Break", "Paramore",                "disgusted", 0, -1);
    addSong("pool",                         "Paramore",                "disgusted", 0, -1);
    addSong("No Friend",                    "Paramore",                "disgusted", 0, -1);
    addSong("Idle Worship",                 "Paramore",                "disgusted", 0, -1);
    addSong("26",                           "Paramore",                "disgusted", 0, -1);
    addSong("Forgiveness",                  "Paramore",                "disgusted", 0, -1);
    addSong("Rose-Colored Boy",             "Paramore",                "disgusted", 0, -1);
    addSong("Caught in the Middle",         "Paramore",                "disgusted", 0, -1);
    addSong("Told You So",                  "Paramore",                "disgusted", 0, -1);
    addSong("Thick Skull",                  "Paramore",                "disgusted", 0, -1);
    addSong("Running Out of Time",          "Paramore",                "disgusted", 0, -1);
    addSong("Figure 8",                     "Paramore",                "disgusted", 0, -1);
    addSong("Big Man Little Dignity",       "Paramore",                "disgusted", 0, -1);
    addSong("C'est La Vie",                 "Paramore",                "disgusted", 0, -1);
    addSong("Crave",                        "Paramore",                "disgusted", 0, -1);
    addSong("You First",                    "Paramore",                "disgusted", 0, -1);
    addSong("Liar (It Takes One to Know)",  "Paramore",                "disgusted", 0, -1);
    addSong("This Is Why",                  "Paramore",                "disgusted", 0, -1);
    addSong("The News",                     "Paramore",                "disgusted", 0, -1);

    /* ── ANXIOUS (50) ── */
    addSong("Breathin",                     "Ariana Grande",           "anxious", 0, -1);
    addSong("The Anxiety",                  "WILLOW",                  "anxious", 0, -1);
    addSong("1-800-273-8255",               "Logic",                   "anxious", 0, -1);
    addSong("Lovely",                       "Billie Eilish",           "anxious", 0, -1);
    addSong("Everybody",                    "Logic",                   "anxious", 0, -1);
    addSong("OK",                           "Logic",                   "anxious", 0, -1);
    addSong("Nikki",                        "Logic",                   "anxious", 0, -1);
    addSong("Under Pressure",               "Paramore",                "anxious", 0, -1);
    addSong("Anxiety",                      "Blackbear",               "anxious", 0, -1);
    addSong("Anxiety",                      "Julia Michaels",          "anxious", 0, -1);
    addSong("Stressed Out",                 "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Holding On to You",            "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Car Radio",                    "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Ride",                         "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Lane Boy",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Migraine",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Polarize",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Jumpsuit",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Morph",                        "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Levitate",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Chlorine",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Neon Gravestones",             "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Cut My Lip",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Nico and the Niners",          "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Smithereens",                  "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Pet Cheetah",                  "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Legend",                       "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Leave the City",               "Twenty One Pilots",       "anxious", 0, -1);
    addSong("My Blood",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Bandito",                      "Twenty One Pilots",       "anxious", 0, -1);
    addSong("The Judge",                    "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Hometown",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Goner",                        "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Isle of Flightless Birds",     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Adornment",                    "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Never Take It",                "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Bounce Man",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("No Chances",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Mulberry Street",              "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Overcompensate",               "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Redecorate",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Saturday",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Never Enough",                 "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Formidable",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Paladin Strait",               "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Shy Away",                     "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Choker",                       "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Bounce Man",                   "Twenty One Pilots",       "anxious", 0, -1);
    addSong("The Outside",                  "Twenty One Pilots",       "anxious", 0, -1);
    addSong("Tear in My Heart",             "Twenty One Pilots",       "anxious", 0, -1);

    /* ── SURPRISED (50) ── */
    addSong("Wow.",                         "Post Malone",             "surprised", 0, -1);
    addSong("Miracle",                      "Calvin Harris",           "surprised", 0, -1);
    addSong("Beautiful Day",                "U2",                      "surprised", 0, -1);
    addSong("September",                    "Earth, Wind & Fire",      "surprised", 0, -1);
    addSong("I Can't Feel My Face",         "The Weeknd",              "surprised", 0, -1);
    addSong("Starboy",                      "The Weeknd",              "surprised", 0, -1);
    addSong("Save Your Tears",              "The Weeknd",              "surprised", 0, -1);
    addSong("Heartless",                    "The Weeknd",              "surprised", 0, -1);
    addSong("Blinding Lights",              "The Weeknd",              "surprised", 0, -1);
    addSong("After Hours",                  "The Weeknd",              "surprised", 0, -1);
    addSong("In Your Eyes",                 "The Weeknd",              "surprised", 0, -1);
    addSong("Take My Breath",               "The Weeknd",              "surprised", 0, -1);
    addSong("Out of Time",                  "The Weeknd",              "surprised", 0, -1);
    addSong("Here We Go Again",             "Demi Lovato",             "surprised", 0, -1);
    addSong("Really Don't Care",            "Demi Lovato",             "surprised", 0, -1);
    addSong("Cool for the Summer",          "Demi Lovato",             "surprised", 0, -1);
    addSong("Sorry Not Sorry",              "Demi Lovato",             "surprised", 0, -1);
    addSong("Confident",                    "Demi Lovato",             "surprised", 0, -1);
    addSong("Tell Me You Love Me",          "Demi Lovato",             "surprised", 0, -1);
    addSong("I Love Me",                    "Demi Lovato",             "surprised", 0, -1);
    addSong("Dancing with the Devil",       "Demi Lovato",             "surprised", 0, -1);
    addSong("Anyone",                       "Demi Lovato",             "surprised", 0, -1);
    addSong("The Way",                      "Ariana Grande",           "surprised", 0, -1);
    addSong("Problem",                      "Ariana Grande",           "surprised", 0, -1);
    addSong("Bang Bang",                    "Jessie J",                "surprised", 0, -1);
    addSong("Break Free",                   "Ariana Grande",           "surprised", 0, -1);
    addSong("One Last Time",                "Ariana Grande",           "surprised", 0, -1);
    addSong("Into You",                     "Ariana Grande",           "surprised", 0, -1);
    addSong("Side to Side",                 "Ariana Grande",           "surprised", 0, -1);
    addSong("No Tears Left to Cry",         "Ariana Grande",           "surprised", 0, -1);
    addSong("God is a Woman",               "Ariana Grande",           "surprised", 0, -1);
    addSong("7 Rings",                      "Ariana Grande",           "surprised", 0, -1);
    addSong("Thank U Next",                 "Ariana Grande",           "surprised", 0, -1);
    addSong("Positions",                    "Ariana Grande",           "surprised", 0, -1);
    addSong("34+35",                        "Ariana Grande",           "surprised", 0, -1);
    addSong("Stuck with U",                 "Ariana Grande",           "surprised", 0, -1);
    addSong("Rain on Me",                   "Lady Gaga",               "surprised", 0, -1);
    addSong("Bad Romance",                  "Lady Gaga",               "surprised", 0, -1);
    addSong("Just Dance",                   "Lady Gaga",               "surprised", 0, -1);
    addSong("Telephone",                    "Lady Gaga",               "surprised", 0, -1);
    addSong("Born This Way",                "Lady Gaga",               "surprised", 0, -1);
    addSong("The Edge of Glory",            "Lady Gaga",               "surprised", 0, -1);
    addSong("Applause",                     "Lady Gaga",               "surprised", 0, -1);
    addSong("Shallow",                      "Lady Gaga",               "surprised", 0, -1);
    addSong("Always Remember Us This Way",  "Lady Gaga",               "surprised", 0, -1);
    addSong("I'll Never Love Again",        "Lady Gaga",               "surprised", 0, -1);
    addSong("Perfect Illusion",             "Lady Gaga",               "surprised", 0, -1);
    addSong("Million Reasons",              "Lady Gaga",               "surprised", 0, -1);
    addSong("Stupid Love",                  "Lady Gaga",               "surprised", 0, -1);
    addSong("Poker Face",                   "Lady Gaga",               "surprised", 0, -1);

    /* ── IN LOVE (50) */
    addSong("Perfect",                      "Ed Sheeran",              "inlove", 0, -1);
    addSong("Thinking Out Loud",            "Ed Sheeran",              "inlove", 0, -1);
    addSong("The Way You Look Tonight",     "Frank Sinatra",           "inlove", 0, -1);
    addSong("At Last",                      "Etta James",              "inlove", 0, -1);
    addSong("Can't Help Falling in Love",   "Elvis Presley",           "inlove", 0, -1);
    addSong("All of Me",                    "John Legend",             "inlove", 0, -1);
    addSong("Make You Feel My Love",        "Adele",                   "inlove", 0, -1);
    addSong("A Thousand Years",             "Christina Perri",         "inlove", 0, -1);
    addSong("I Will Always Love You",       "Whitney Houston",         "inlove", 0, -1);
    addSong("Endless Love",                 "Diana Ross",              "inlove", 0, -1);
    addSong("Crazy in Love",                "Beyonce",                 "inlove", 0, -1);
    addSong("Halo",                         "Beyonce",                 "inlove", 0, -1);
    addSong("Love on Top",                  "Beyonce",                 "inlove", 0, -1);
    addSong("Just the Way You Are",         "Bruno Mars",              "inlove", 0, -1);
    addSong("Marry You",                    "Bruno Mars",              "inlove", 0, -1);
    addSong("Count on Me",                  "Bruno Mars",              "inlove", 0, -1);
    addSong("When I Was Your Man",          "Bruno Mars",              "inlove", 0, -1);
    addSong("Versace on the Floor",         "Bruno Mars",              "inlove", 0, -1);
    addSong("That's What I Like",           "Bruno Mars",              "inlove", 0, -1);
    addSong("Lucky",                        "Jason Mraz",              "inlove", 0, -1);
    addSong("I'm Yours",                    "Jason Mraz",              "inlove", 0, -1);
    addSong("Wouldn't Change a Thing",      "Demi Lovato",             "inlove", 0, -1);
    addSong("Die in Your Arms",             "Justin Bieber",           "inlove", 0, -1);
    addSong("One Less Lonely Girl",         "Justin Bieber",           "inlove", 0, -1);
    addSong("Love Yourself",                "Justin Bieber",           "inlove", 0, -1);
    addSong("Favorite Girl",                "Justin Bieber",           "inlove", 0, -1);
    addSong("Fall",                         "Justin Bieber",           "inlove", 0, -1);
    addSong("Peaches",                      "Justin Bieber",           "inlove", 0, -1);
    addSong("Anyone",                       "Justin Bieber",           "inlove", 0, -1);
    addSong("Hold On",                      "Justin Bieber",           "inlove", 0, -1);
    addSong("Overjoyed",                    "Stevie Wonder",           "inlove", 0, -1);
    addSong("Isn't She Lovely",             "Stevie Wonder",           "inlove", 0, -1);
    addSong("You Are the Sunshine",         "Stevie Wonder",           "inlove", 0, -1);
    addSong("I Just Called to Say I Love",  "Stevie Wonder",           "inlove", 0, -1);
    addSong("Signed Sealed Delivered",      "Stevie Wonder",           "inlove", 0, -1);
    addSong("How Sweet It Is",              "Marvin Gaye",             "inlove", 0, -1);
    addSong("Let's Get It On",              "Marvin Gaye",             "inlove", 0, -1);
    addSong("My Girl",                      "The Temptations",         "inlove", 0, -1);
    addSong("Stand by Me",                  "Ben E. King",             "inlove", 0, -1);
    addSong("Unchained Melody",             "The Righteous Brothers",  "inlove", 0, -1);
    addSong("More Than Words",              "Extreme",                 "inlove", 0, -1);
    addSong("I Swear",                      "All-4-One",               "inlove", 0, -1);
    addSong("Right Here Waiting",           "Richard Marx",            "inlove", 0, -1);
    addSong("Have You Ever Really Loved",   "Bryan Adams",             "inlove", 0, -1);
    addSong("Everything I Do",              "Bryan Adams",             "inlove", 0, -1);
    addSong("Stay",                         "Rihanna",                 "inlove", 0, -1);
    addSong("We Found Love",                "Rihanna",                 "inlove", 0, -1);
    addSong("Only Girl in the World",       "Rihanna",                 "inlove", 0, -1);
    addSong("Wildest Dreams",               "Taylor Swift",            "inlove", 0, -1);
    addSong("Lover",                        "Taylor Swift",            "inlove", 0, -1);

    /* ── OTHERS (50) ── */
    addSong("In My Life",                   "The Beatles",             "others", 0, -1);
    addSong("Weightless",                   "Marconi Union",           "others", 0, -1);
    addSong("Somewhere Only We Know",       "Keane",                   "others", 0, -1);
    addSong("Let It Be",                    "The Beatles",             "others", 0, -1);
    addSong("Yellow",                       "Coldplay",                "others", 0, -1);
    addSong("The Scientist",                "Coldplay",                "others", 0, -1);
    addSong("Clocks",                       "Coldplay",                "others", 0, -1);
    addSong("Speed of Sound",               "Coldplay",                "others", 0, -1);
    addSong("Viva la Vida",                 "Coldplay",                "others", 0, -1);
    addSong("Paradise",                     "Coldplay",                "others", 0, -1);
    addSong("A Sky Full of Stars",          "Coldplay",                "others", 0, -1);
    addSong("The Hardest Part",             "Coldplay",                "others", 0, -1);
    addSong("Trouble",                      "Coldplay",                "others", 0, -1);
    addSong("Warning Sign",                 "Coldplay",                "others", 0, -1);
    addSong("See You Soon",                 "Coldplay",                "others", 0, -1);
    addSong("What If",                      "Coldplay",                "others", 0, -1);
    addSong("Green Eyes",                   "Coldplay",                "others", 0, -1);
    addSong("Shiver",                       "Coldplay",                "others", 0, -1);
    addSong("Sparks",                       "Coldplay",                "others", 0, -1);
    addSong("We Never Change",              "Coldplay",                "others", 0, -1);
    addSong("Don't Panic",                  "Coldplay",                "others", 0, -1);
    addSong("Bigger Stronger",              "Coldplay",                "others", 0, -1);
    addSong("High Speed",                   "Coldplay",                "others", 0, -1);
    addSong("Daylight",                     "Coldplay",                "others", 0, -1);
    addSong("Glass of Water",               "Coldplay",                "others", 0, -1);
    addSong("Lost!",                        "Coldplay",                "others", 0, -1);
    addSong("Yes",                          "Coldplay",                "others", 0, -1);
    addSong("42",                           "Coldplay",                "others", 0, -1);
    addSong("Cemeteries of London",         "Coldplay",                "others", 0, -1);
    addSong("Life in Technicolor",          "Coldplay",                "others", 0, -1);
    addSong("Strawberry Fields Forever",    "The Beatles",             "others", 0, -1);
    addSong("Come Together",                "The Beatles",             "others", 0, -1);
    addSong("Hey Jude",                     "The Beatles",             "others", 0, -1);
    addSong("Blackbird",                    "The Beatles",             "others", 0, -1);
    addSong("Eleanor Rigby",                "The Beatles",             "others", 0, -1);
    addSong("Norwegian Wood",               "The Beatles",             "others", 0, -1);
    addSong("Something",                    "The Beatles",             "others", 0, -1);
    addSong("While My Guitar Gently Weeps", "The Beatles",             "others", 0, -1);
    addSong("A Day in the Life",            "The Beatles",             "others", 0, -1);
    addSong("Across the Universe",          "The Beatles",             "others", 0, -1);
    addSong("Two of Us",                    "The Beatles",             "others", 0, -1);
    addSong("The Long and Winding Road",    "The Beatles",             "others", 0, -1);
    addSong("Get Back",                     "The Beatles",             "others", 0, -1);
    addSong("Don't Let Me Down",            "The Beatles",             "others", 0, -1);
    addSong("I Am the Walrus",              "The Beatles",             "others", 0, -1);
    addSong("Penny Lane",                   "The Beatles",             "others", 0, -1);
    addSong("Help!",                        "The Beatles",             "others", 0, -1);
    addSong("Ticket to Ride",               "The Beatles",             "others", 0, -1);
    addSong("Eight Days a Week",            "The Beatles",             "others", 0, -1);
    addSong("Twist and Shout",              "The Beatles",             "others", 0, -1);

    saveSongs();
}

/* ─────────────────────────────────────────
   SONG OF THE DAY
───────────────────────────────────────── */
void showSongOfTheDay() {
    if (library.size == 0) return;
    int pick = rand() % library.size;
    Song* cur = library.head;
    int i;
    for (i = 0; i < pick && cur->next; i++) cur = cur->next;

    printf("\n");
    printLine('~', 55);
    setColor(14); printf("  ***  SONG OF THE DAY  ***\n");
    setColor(10); printf("  Song   : %s\n", cur->title);
    setColor(11); printf("  Artist : %s\n", cur->artist);
    setColor(13); printf("  Mood   : %s\n", cur->mood);
    printLine('~', 55);
    resetColor();
}

/* ─────────────────────────────────────────
   AUTHENTICATION
───────────────────────────────────────── */
int userExists(const char* username) {
    return hashFindUser(username) != -1;
}

int validateLogin(const char* username, const char* password) {
    int idx = hashFindUser(username);
    if (idx == -1) return 0;
    return strcmp(users[idx].password, password) == 0;
}

void registerUser() {
    printHeader("REGISTER");
    char username[MAX_STR], password[MAX_STR];

    setColor(11); printf("  Enter username : "); resetColor();
    scanf("%s", username);

    if (userExists(username)) {
        setColor(12); printf("\n  ! Username already exists.\n"); resetColor();
        pressEnterAnimated(); return;
    }
    if (userCount >= MAX_USERS) {
        setColor(12); printf("\n  ! Max users reached.\n"); resetColor();
        pressEnterAnimated(); return;
    }

    setColor(11); printf("  Enter password : "); resetColor();
    maskInput(password, MAX_STR);

    strncpy(users[userCount].username, username, MAX_STR - 1);
    strncpy(users[userCount].password, password, MAX_STR - 1);
    hashInsertUser(userCount); 
    userCount++;
    saveUsers();

    setColor(10); printf("\n  OK Account created! Welcome, %s!\n", username);
    resetColor();
    pressEnterAnimated();
}

int loginUser() {
    printHeader("LOG IN");
    char username[MAX_STR], password[MAX_STR];

    setColor(11); printf("  Enter username : "); resetColor();
    scanf("%s", username);
    setColor(11); printf("  Enter password : "); resetColor();
    maskInput(password, MAX_STR);

    if (validateLogin(username, password)) {
        strncpy(currentUser, username, MAX_STR - 1);
        setColor(10); printf("\n  OK Login successful! Welcome back, %s!\n", username);
        resetColor();
        pressEnterAnimated();
        return 1;
    }
    setColor(12); printf("\n  ! Invalid username or password.\n"); resetColor();
    pressEnterAnimated();
    return 0;
}

/* ─────────────────────────────────────────
   MOOD MESSAGE
───────────────────────────────────────── */
const char* getMoodMessage(const char* mood) {
    if (strcmp(mood, "happy")     == 0) return "We're so happy you feel that way!";
    if (strcmp(mood, "sad")       == 0) return "We're sorry you feel that way.";
    if (strcmp(mood, "angry")     == 0) return "We understand you're feeling frustrated.";
    if (strcmp(mood, "scared")    == 0) return "It's okay to feel scared. We've got you.";
    if (strcmp(mood, "disgusted") == 0) return "That feeling is totally valid.";
    if (strcmp(mood, "anxious")   == 0) return "Take a deep breath. It'll be okay.";
    if (strcmp(mood, "surprised") == 0) return "Life is full of surprises!";
    if (strcmp(mood, "inlove")    == 0) return "Aww, love is in the air! Enjoy every moment.";
    return "Whatever you're feeling, we've got a song for you.";
}

/* ─────────────────────────────────────────
   PLAY A SONG
───────────────────────────────────────── */
void playSong(Song* song, const char* mood) {
    if (!song) return;
    song->playCount++;
    stackPush(song->title, song->artist, mood);
    saveSongs();

    strncpy(nowPlayingTitle,  song->title,  MAX_STR - 1);
    strncpy(nowPlayingArtist, song->artist, MAX_STR - 1);
    nowPlayingTitle[MAX_STR-1] = nowPlayingArtist[MAX_STR-1] = '\0';
    nowPlayingActive = 1;

    printf("\n");
    printLine('~', 55);
    setColor(14); printf("  >> Now Playing...\n\n");
    setColor(10); printf("  Song   : %s\n",   song->title);
    setColor(11); printf("  Artist : %s\n",   song->artist);
    setColor(7);  printf("  Mood   : %s\n",   mood);
    setColor(8);  printf("  Plays  : %d\n",   song->playCount);
    printLine('~', 55);
    resetColor();
}

/* ─────────────────────────────────────────
   MOOD RECOMMENDATION
───────────────────────────────────────── */
void showRecommendation(const char* mood) {
    int sub;
    while (1) {
        Song* chosen = getRandomByMood(mood);
        if (!chosen) {
            setColor(12); printf("  ! No songs found for this mood.\n"); resetColor();
            pressEnter(); return;
        }

        const char* msg = getMoodMessage(mood);
        setColor(14); printf("\n  %s\n", msg);
        setColor(7);  printf("  This song is especially for you:\n");
        resetColor();

        playSong(chosen, mood);

        printf("\n");
        setColor(11); printf("  [1] Play another song for this mood\n");
        setColor(11); printf("  [2] Add this song to Playlist\n");
        setColor(7);  printf("  [3] Back to Dashboard\n\n");
        resetColor();
        printf("  Choice: ");
        scanf("%d", &sub);

        if (sub == 1) {
            continue;  
        } else if (sub == 2) {
            queueEnqueue(chosen->id, chosen->title, chosen->artist);
            pressEnter();
            return;
        } else {
            return;  
        }
    }
}

void moodMenu() {
    printHeader("SELECT YOUR MOOD");
    setColor(10); printf("  How are you feeling right now?\n\n"); resetColor();

setColor(11); printf("  [A]  Happy      :)\n");
setColor(11); printf("  [B]  Sad        :(\n");
setColor(11); printf("  [C]  Angry      >:|\n");
setColor(11); printf("  [D]  Scared     :O\n");
setColor(11); printf("  [E]  Disgusted  :P\n");
setColor(11); printf("  [F]  Anxious    :S\n");
setColor(11); printf("  [G]  Surprised  :O!\n");
setColor(11); printf("  [H]  In Love    <3\n");
setColor(11); printf("  [I]  Others     :|\n");

    printf("\n  ");
    setColor(14); printf("Enter choice (A-I): "); resetColor();
    char ch;
    scanf(" %c", &ch);
    ch = toupper(ch);

    const char* moodMap[] = {
        "happy", "sad", "angry", "scared",
        "disgusted", "anxious", "surprised", "inlove"
    };

    printHeader("RECOMMENDATION");

    if (ch >= 'A' && ch <= 'H') {
        showRecommendation(moodMap[ch - 'A']);
    } else if (ch == 'I') {
        char customMood[MAX_STR];
        setColor(14); printf("  Please specify your emotion: "); resetColor();
        scanf(" %[^\n]", customMood);

        char low[MAX_STR];
        strToLower(low, customMood);
        const char* found = "others";
        int m;
        for (m = 0; m < 8; m++) {
            if (strstr(low, moodMap[m])) { found = moodMap[m]; break; }
        }
        if (strstr(low, "love") || strstr(low, "crush") || strstr(low, "romance"))
            found = "inlove";

        setColor(14); printf("\n  Feeling: %s\n", customMood); resetColor();
        showRecommendation(found);
    } else {
        setColor(12); printf("  ! Invalid choice.\n"); resetColor();
        pressEnter();
    }
}

/* ─────────────────────────────────────────
   PLAYLIST MENU
───────────────────────────────────────── */
void playlistMenu() {
    int choice;
    printHeader("MY PLAYLIST");

    setColor(8);  printf("  Songs in queue : ");
    setColor(14); printf("%d\n\n", playlist.count);
    resetColor();

    if (playlist.count > 0) {
        setColor(14);
        printf("  %-4s %-30s %s\n", "#", "Song Title", "Artist");
        resetColor();
        printLine('-', 55);
        displayPlaylist();
        printLine('-', 55);
    } else {
        printLine('~', 55);
        setColor(8); printf("  Your playlist is empty.\n"); resetColor();
        printLine('~', 55);
    }

    printf("\n");
    setColor(11); printf("  [1]  Play Next Song \n");
    setColor(11); printf("  [2]  Search & Add a Song\n");
    setColor(7);  printf("  [0]  Back\n");
    resetColor();
    printf("\n  Choice: ");
    scanf("%d", &choice);

    if (choice == 1) {
        queueDequeue();
        saveSongs();
        pressEnter();
    } else if (choice == 2) {
        char query[MAX_STR];
        setColor(14); printf("\n  Enter song title to search: "); resetColor();
        scanf(" %[^\n]", query);
        Song* found = searchByTitle(query);
        if (found) {
            setColor(10);
            printf("  Found: %s -- %s\n", found->title, found->artist);
            resetColor();
            queueEnqueue(found->id, found->title, found->artist);
        } else {
            setColor(12); printf("  ! Song not found in library.\n"); resetColor();
        }
        pressEnter();
    }
}

/* ─────────────────────────────────────────
   HISTORY MENU
───────────────────────────────────────── */
void historyMenu() {
    printHeader("LISTENING HISTORY");

    setColor(8);  printf("  Total played : ");
    setColor(14); printf("%d song%s\n\n", history.count, history.count == 1 ? "" : "s");
    resetColor();

    if (history.count > 0) {
        setColor(14);
        printf("  %-4s %-30s %-22s %s\n", "#", "Song Title", "Artist", "Mood");
        resetColor();
        printLine('-', 68);
        displayHistory();
        printLine('-', 68);
    } else {
        printLine('~', 55);
        setColor(8); printf("  No songs played yet.\n"); resetColor();
        printLine('~', 55);
    }

    pressEnter();
}

/* ─────────────────────────────────────────
   SONG RANKING
───────────────────────────────────────── */
void rankingMenu() {
    printHeader("SONG RANKINGS");
    sortByPlayCount();

    setColor(8); printf("  Ranked by total play count \n\n"); resetColor();

    setColor(14);
    printf("  %-4s %-30s %-22s %s\n", "Rank", "Song Title", "Artist", "Plays");
    resetColor();
    printLine('=', 68);

    Song* cur = library.head;
    int rank = 1, shown = 0;
    while (cur && shown < 15) {
        if (cur->playCount > 0) {
            if      (rank == 1) setColor(14);
            else if (rank == 2) setColor(8);
            else if (rank == 3) setColor(6);
            else                setColor(11);
            printf("  %-4d", rank++);

            setColor(10);
            char t[29], a[21];
            strncpy(t, cur->title,  28); t[28] = '\0';
            strncpy(a, cur->artist, 20); a[20] = '\0';
            printf("%-30s", t);
            setColor(7);  printf("%-22s", a);
            setColor(14); printf("%d\n", cur->playCount);
            resetColor();
            shown++;
        }
        cur = cur->next;
    }

    printLine('-', 68);

    if (shown == 0) {
        printLine('~', 55);
        setColor(8); printf("  No songs played yet. Start listening!\n"); resetColor();
        printLine('~', 55);
    } else {
        setColor(8);
        printf("  Showing top %d most-played song%s.\n", shown, shown == 1 ? "" : "s");
        resetColor();
    }
    pressEnter();
}

/* ─────────────────────────────────────────
   MUSIC LIBRARY BROWSER
───────────────────────────────────────── */
void libraryMenu() {
    int viewChoice;
    printHeader("MUSIC LIBRARY");
    setColor(10); printf("  Total Songs: %d\n\n", library.size); resetColor();

    setColor(11); printf("  [1] Browse by ID (default order)\n");
    setColor(11); printf("  [2] Browse A-Z by Title\n");
    setColor(11); printf("  [3] Lookup song by ID\n");
    setColor(7);  printf("  [0] Back\n\n");
    resetColor();
    printf("  Choice: ");
    scanf("%d", &viewChoice);

    if (viewChoice == 0) return;

    if (viewChoice == 3) {
        int targetId;
        setColor(14); printf("\n  Enter Song ID to look up: "); resetColor();
        scanf("%d", &targetId);

        buildSortedIdArray();
        int pos = binarySearchId(targetId);
        if (pos != -1) {
            BSTNode* node = bstSearch(bstRoot, targetId);
            if (node) {
                setColor(10); printf("\n  Found Songs\n");
                setColor(11); printf("  Song   : %s\n", node->title);
                setColor(7);  printf("  Artist : %s\n", node->artist);
                resetColor();
            }
        } else {
            setColor(12); printf("\n  ! Song ID %d not found.\n", targetId); resetColor();
        }
        pressEnter();
        return;
    }

    printf("\n");
    setColor(14);
    printf("  %-4s %-30s %-22s %s\n", "ID", "Song", "Artist", "Mood");
    resetColor();
    printLine('-', 65);

    if (viewChoice == 2) {
        Song** arr = (Song**)malloc(library.size * sizeof(Song*));
        if (arr) {
            Song* cur2 = library.head;
            int idx2 = 0;
            while (cur2) { arr[idx2++] = cur2; cur2 = cur2->next; }
            mergeSortSongs(arr, 0, idx2 - 1);
            int k2;
            for (k2 = 0; k2 < idx2; k2++) {
                char t[29], a[21];
                strncpy(t, arr[k2]->title,  28); t[28] = '\0';
                strncpy(a, arr[k2]->artist, 20); a[20] = '\0';
                setColor(11); printf("  %-4d", arr[k2]->id);
                setColor(10); printf("%-30s", t);
                setColor(7);  printf("%-22s", a);
                setColor(13); printf("%s\n", arr[k2]->mood);
                resetColor();
            }
            free(arr);
        }
    } else {
        Song* cur = library.head;
        while (cur) {
            char t[29], a[21];
            strncpy(t, cur->title,  28); t[28] = '\0';
            strncpy(a, cur->artist, 20); a[20] = '\0';
            setColor(11); printf("  %-4d", cur->id);
            setColor(10); printf("%-30s", t);
            setColor(7);  printf("%-22s", a);
            setColor(13); printf("%s\n", cur->mood);
            resetColor();
            cur = cur->next;
        }
    }
    pressEnter();
}

/* ─────────────────────────────────────────
   USER SONG RECOMMENDATION
───────────────────────────────────────── */
void recommendSongMenu() {
    printHeader("RECOMMEND A SONG");
    char title[MAX_STR], artist[MAX_STR], mood[MAX_MOOD];

    setColor(11); printf("  Song Title  : "); resetColor();
    scanf(" %[^\n]", title);
    setColor(11); printf("  Artist Name : "); resetColor();
    scanf(" %[^\n]", artist);
    setColor(11); printf("  Mood Tag    : "); resetColor();
    printf("(happy/sad/angry/scared/disgusted/anxious/surprised/inlove/others)\n  > ");
    scanf(" %[^\n]", mood);

    loadPendingStack();
    pendingPush(currentUser, title, artist, mood);
    savePendingStack();

    setColor(10); printf("\n  Song recommendation submitted for review!\n");
    setColor(8);  printf("  It will appear in the admin approvals queue.\n");
    resetColor();
    pressEnter();
}

/* ═══════════════════════════════════════════════════════════════
   PENDING SONGS STACK 
═══════════════════════════════════════════════════════════════ */

void pendingPush(const char* by, const char* title,
                 const char* artist, const char* mood) {
    PendingNode* n = (PendingNode*)malloc(sizeof(PendingNode));
    if (!n) return;
    strncpy(n->submittedBy, by,     MAX_STR  - 1); n->submittedBy[MAX_STR -1] = '\0';
    strncpy(n->songTitle,   title,  MAX_STR  - 1); n->songTitle[MAX_STR   -1] = '\0';
    strncpy(n->artist,      artist, MAX_STR  - 1); n->artist[MAX_STR      -1] = '\0';
    strncpy(n->mood,        mood,   MAX_MOOD - 1); n->mood[MAX_MOOD       -1] = '\0';
    n->next          = pendingStack.top;
    pendingStack.top = n;
    pendingStack.count++;
}

void pendingPop() {
    if (!pendingStack.top) return;
    PendingNode* tmp = pendingStack.top;
    pendingStack.top = tmp->next;
    pendingStack.count--;
    free(tmp);
}

void loadPendingStack() {

    while (pendingStack.top) pendingPop();

    FILE* f = fopen(PENDING_FILE, "r");
    if (!f) return;

    char lines[100][MAX_STR * 3];
    int  total = 0;
    while (fgets(lines[total], sizeof(lines[0]), f) && total < 100) {
        lines[total][strcspn(lines[total], "\n")] = '\0';
        if (strlen(lines[total]) > 0) total++;
    }
    fclose(f);

    int i;
    for (i = total - 1; i >= 0; i--) {
        char tmp[MAX_STR * 3];
        strcpy(tmp, lines[i]);
        char parts[4][MAX_STR];
        int  p = 0;
        char* tok = strtok(tmp, "|");
        while (tok && p < 4) { strncpy(parts[p++], tok, MAX_STR - 1); tok = strtok(NULL, "|"); }
        if (p < 4) continue;
        pendingPush(parts[0], parts[1], parts[2], parts[3]);
    }
}

void savePendingStack() {
    FILE* f = fopen(PENDING_FILE, "w");
    if (!f) return;
    PendingNode* arr[100];
    int cnt = 0;
    PendingNode* cur = pendingStack.top;
    while (cur && cnt < 100) { arr[cnt++] = cur; cur = cur->next; }
    int i;
    for (i = cnt - 1; i >= 0; i--)
        fprintf(f, "%s|%s|%s|%s\n",
                arr[i]->submittedBy, arr[i]->songTitle,
                arr[i]->artist,      arr[i]->mood);
    fclose(f);
}

/* ─────────────────────────────────────────
   MOOD TAG COLOR HELPER
───────────────────────────────────────── */
static int moodColor(const char* mood) {
    if (strcmp(mood, "happy")     == 0) return 14;
    if (strcmp(mood, "sad")       == 0) return  9;
    if (strcmp(mood, "angry")     == 0) return 12;
    if (strcmp(mood, "scared")    == 0) return  5;
    if (strcmp(mood, "disgusted") == 0) return  6;
    if (strcmp(mood, "anxious")   == 0) return 11;
    if (strcmp(mood, "surprised") == 0) return 13;
    if (strcmp(mood, "inlove")    == 0) return 13;
    return 7;
}

/* ─────────────────────────────────────────
   ADMIN: APPROVE PENDING SONGS  
───────────────────────────────────────── */
void approvePendingSongs() {
  
    loadPendingStack();

    while (1) {
        clearScreen();
        printColoredLogo();
        printLine('=', 68);
        setColor(11); printf("  [ PENDING SONG APPROVALS \n"); resetColor();
        printLine('=', 68);

        if (!pendingStack.top) {
            printf("\n");
            printLine('~', 55);
            setColor(10);
            printf("  All done! No more pending songs.\n");
            resetColor();
            printLine('~', 55);
            pressEnter();
            return;
        }

        printf("\n");
        setColor(8);  printf("  Stack depth : ");
        setColor(14); printf("%d", pendingStack.count);
        setColor(8);  printf(" request%s remaining\n", pendingStack.count == 1 ? "" : "s");
        resetColor();

        printf("\n");
        setColor(8); printf("  ");
        int shown = 0;
        PendingNode* peek = pendingStack.top;
        while (peek && shown < 5) {
            if (shown == 0) { setColor(14); printf("[TOP] "); }
            else            { setColor(8);  printf("      "); }
            setColor(shown == 0 ? 10 : 8);
            char t[25];
            strncpy(t, peek->songTitle, 24); t[24] = '\0';
            printf("%-25s", t);
            setColor(8); printf(" by ");
            setColor(shown == 0 ? 11 : 8);
            char a[20];
            strncpy(a, peek->artist, 19); a[19] = '\0';
            printf("%-20s", a);
            if (shown == 0) { setColor(14); printf(" <<< reviewing now"); }
            printf("\n  ");
            peek = peek->next;
            shown++;
        }
        if (pendingStack.count > 5) {
            setColor(8);
            printf("      ... and %d more below\n  ", pendingStack.count - 5);
        }
        resetColor();

        PendingNode* top = pendingStack.top;
        printf("\n");
        printLine('-', 55);
        setColor(14); printf("  Reviewing Request  #%d of %d\n",
                             1, pendingStack.count);  
        printLine('-', 55);

        setColor(8);  printf("  Submitted by  : ");
        setColor(13); printf("%s\n", top->submittedBy);

        setColor(8);  printf("  Song Title    : ");
        setColor(10); printf("%s\n", top->songTitle);

        setColor(8);  printf("  Artist        : ");
        setColor(11); printf("%s\n", top->artist);

        setColor(8);  printf("  Mood Tag      : ");
        setColor(moodColor(top->mood));
        printf("%s\n", top->mood);
        resetColor();

        printLine('-', 55);
        printf("\n");
        setColor(10); printf("  [Y]  Approve & add to library\n");
        setColor(12); printf("  [N]  Reject & discard\n");
        setColor(14); printf("  [S]  Skip for now\n");
        setColor(7);  printf("  [0]  Done reviewing\n");
        resetColor();
        printf("\n  Choice: ");

        char c;
        scanf(" %c", &c);
        c = toupper((unsigned char)c);

        if (c == 'Y') {
            addSong(top->songTitle, top->artist, top->mood, 0, -1);
            saveSongs();
            buildBST();
            buildSortedIdArray();
            printf("\n");
            printLine('~', 55);
            setColor(10); printf("  Approved! \"%s\" added to the library.\n", top->songTitle);
            printLine('~', 55);
            resetColor();
            pendingPop();
            savePendingStack();
            Sleep(900);

        } else if (c == 'N') {
            printf("\n");
            printLine('~', 55);
            setColor(12); printf("  Rejected. \"%s\" has been discarded.\n", top->songTitle);
            printLine('~', 55);
            resetColor();
            pendingPop();
            savePendingStack();
            Sleep(900);

        } else if (c == 'S') {
            if (pendingStack.count > 1) {
                PendingNode* skipped = pendingStack.top;
                pendingStack.top   = skipped->next;
                pendingStack.count--;
                skipped->next = NULL;
                PendingNode* tail = pendingStack.top;
                while (tail->next) tail = tail->next;
                tail->next = skipped;
                pendingStack.count++;
                printf("\n");
                setColor(14); printf("  Skipped \n"); resetColor();
                Sleep(700);
            } else {
                printf("\n");
                setColor(8); printf("  Only one item in stack — cannot skip further.\n"); resetColor();
                pressEnter();
            }

        } else if (c == '0') {
            savePendingStack();
            printf("\n");
            setColor(8); printf("  Exiting approvals. %d request(s) still pending.\n",
                                pendingStack.count);
            resetColor();
            pressEnter();
            return;

        } else {
            setColor(12); printf("\n  ! Invalid choice. Press Y / N / S / 0.\n"); resetColor();
            pressEnter();
        }
    }
}

/* ═══════════════════════════════════════════════════════════════
   MOOD GRAPH + DIJKSTRA  (Mood Transition Feature)
   Nodes  : 9 moods (indices 0-8)
   Edges  : weighted by "emotional distance" between moods
═══════════════════════════════════════════════════════════════ */

#define MOOD_COUNT 9
#define MOOD_INF   99999

static const char* MOOD_NAMES[MOOD_COUNT] = {
    "happy", "sad", "angry", "scared",
    "disgusted", "anxious", "surprised", "inlove", "others"
};

/*  Weighted adjacency matrix — lower weight = closer moods  */
static int MOOD_GRAPH[MOOD_COUNT][MOOD_COUNT] = {
/*         hap  sad  ang  sca  dis  anx  sur  lov  oth */
/* hap */ {  0,   5,   8,   7,   9,   6,   2,   3,   4 },
/* sad */ {  5,   0,   4,   3,   5,   2,   6,   7,   3 },
/* ang */ {  8,   4,   0,   5,   3,   4,   7,   9,   5 },
/* sca */ {  7,   3,   5,   0,   4,   2,   6,   8,   4 },
/* dis */ {  9,   5,   3,   4,   0,   4,   8,  10,   5 },
/* anx */ {  6,   2,   4,   2,   4,   0,   5,   6,   3 },
/* sur */ {  2,   6,   7,   6,   8,   5,   0,   3,   4 },
/* lov */ {  3,   7,   9,   8,  10,   6,   3,   0,   5 },
/* oth */ {  4,   3,   5,   4,   5,   3,   4,   5,   0 }
};

/*  Dijkstra's Algorithm — returns shortest path from src to dst  */
static void dijkstra(int src, int dst, int* path, int* pathLen) {
    int dist[MOOD_COUNT], visited[MOOD_COUNT], prev[MOOD_COUNT];
    int i, j, u, minDist;

    for (i = 0; i < MOOD_COUNT; i++) {
        dist[i]    = MOOD_INF;
        visited[i] = 0;
        prev[i]    = -1;
    }
    dist[src] = 0;

    for (i = 0; i < MOOD_COUNT; i++) {
        /* pick unvisited node with smallest distance */
        u = -1; minDist = MOOD_INF;
        for (j = 0; j < MOOD_COUNT; j++) {
            if (!visited[j] && dist[j] < minDist) {
                minDist = dist[j]; u = j;
            }
        }
        if (u == -1 || u == dst) break;
        visited[u] = 1;

        /* relax neighbors */
        for (j = 0; j < MOOD_COUNT; j++) {
            if (!visited[j] && MOOD_GRAPH[u][j] > 0) {
                int newDist = dist[u] + MOOD_GRAPH[u][j];
                if (newDist < dist[j]) {
                    dist[j] = newDist;
                    prev[j] = u;
                }
            }
        }
    }

    /* reconstruct path */
    *pathLen = 0;
    if (dist[dst] == MOOD_INF) return;
    int cur = dst;
    int tmp[MOOD_COUNT];
    int tmpLen = 0;
    while (cur != -1) { tmp[tmpLen++] = cur; cur = prev[cur]; }
    for (i = tmpLen - 1; i >= 0; i--) path[(*pathLen)++] = tmp[i];
}

void moodTransitionMenu() {
    printHeader("PLAYLIST GENERATOR  [ Dijkstra's Shortest Path ]");

    setColor(8);
    printf("  Tell us how you feel NOW and how you WANT to feel.\n");
    printf("  We'll build a playlist that smoothly takes you there.\n\n");
    resetColor();

    /* Show mood list */
    setColor(14); printf("  Available Moods:\n\n"); resetColor();
    int i;
    for (i = 0; i < MOOD_COUNT; i++) {
        setColor(11); printf("  [%d]  ", i);
        setColor(10); printf("%-12s", MOOD_NAMES[i]);
        if (i % 3 == 2) printf("\n");
    }
    if (MOOD_COUNT % 3 != 0) printf("\n");

    int srcIdx = -1, dstIdx = -1, songsPerMood = 2;
    printf("\n");
    setColor(14); printf("  How are you feeling NOW?    (0-%d): ", MOOD_COUNT-1); resetColor();
    scanf("%d", &srcIdx);
    setColor(14); printf("  How do you WANT to feel?   (0-%d): ", MOOD_COUNT-1); resetColor();
    scanf("%d", &dstIdx);
    setColor(14); printf("  Songs per mood step?       (1-5) : "); resetColor();
    scanf("%d", &songsPerMood);

    if (srcIdx < 0 || srcIdx >= MOOD_COUNT ||
        dstIdx < 0 || dstIdx >= MOOD_COUNT) {
        setColor(12); printf("\n  ! Invalid mood number.\n"); resetColor();
        pressEnter(); return;
    }
    if (songsPerMood < 1) songsPerMood = 1;
    if (songsPerMood > 5) songsPerMood = 5;

    /* Run Dijkstra */
    int path[MOOD_COUNT], pathLen = 0;
    dijkstra(srcIdx, dstIdx, path, &pathLen);

    if (pathLen == 0) {
        setColor(12); printf("\n  ! Could not find a mood path.\n"); resetColor();
        pressEnter(); return;
    }

    /* Calculate total emotional cost */
    int totalCost = 0;
    for (i = 0; i < pathLen - 1; i++)
        totalCost += MOOD_GRAPH[path[i]][path[i+1]];

    /* Print the path banner */
    printf("\n");
    printLine('=', 68);
    setColor(14); printf("  MOOD PATH  :  ");
    for (i = 0; i < pathLen; i++) {
        setColor(10); printf("%s", MOOD_NAMES[path[i]]);
        if (i < pathLen - 1) { setColor(14); printf(" -> "); }
    }
    printf("\n");
    setColor(8);
    printf("  Steps: %d  |  Emotional distance: %d  |  Songs: ~%d\n",
           pathLen - 1, totalCost, pathLen * songsPerMood);
    printLine('=', 68);
    resetColor();

    int totalAdded = 0;

    /* For each mood in the path, add songsPerMood unique songs */
    for (i = 0; i < pathLen; i++) {
        printf("\n");
        setColor(13);
        printf("  [ STEP %d / %d ]  Mood: ", i + 1, pathLen);
        setColor(10); printf("%s\n", MOOD_NAMES[path[i]]);
        printLine('-', 55);
        resetColor();

        Song* moodSongs[500];
        int   moodCount = 0;
        Song* cur = library.head;
        char  mLow[MAX_MOOD], cLow[MAX_MOOD];
        strToLower(mLow, MOOD_NAMES[path[i]]);
        while (cur) {
            strToLower(cLow, cur->mood);
            if (strcmp(cLow, mLow) == 0) moodSongs[moodCount++] = cur;
            cur = cur->next;
        }

        if (moodCount == 0) {
            setColor(8); printf("  (no songs found for this mood)\n"); resetColor();
            continue;
        }

        int picked = 0, attempts = 0;
        int used[500];
        int j;
        for (j = 0; j < moodCount; j++) used[j] = 0;

        while (picked < songsPerMood && attempts < moodCount * 3) {
            int rIdx = rand() % moodCount;
            attempts++;
            if (used[rIdx]) continue;
            used[rIdx] = 1;

            Song* s = moodSongs[rIdx];
            s->playCount++;
            stackPush(s->title, s->artist, s->mood);
            queueEnqueue(s->id, s->title, s->artist);

            setColor(11); printf("  %d. ", picked + 1);
            setColor(10); printf("%-30s", s->title);
            setColor(7);  printf(" -- %s\n", s->artist);
            resetColor();

            strncpy(nowPlayingTitle,  s->title,  MAX_STR-1);
            strncpy(nowPlayingArtist, s->artist, MAX_STR-1);
            nowPlayingTitle[MAX_STR-1] = nowPlayingArtist[MAX_STR-1] = '\0';
            nowPlayingActive = 1;

            picked++;
            totalAdded++;
        }
    }

    saveSongs();

    printf("\n");
    printLine('=', 68);
    setColor(10);
    printf("  Playlist generated! %d songs added to your queue.\n", totalAdded);
    setColor(8);
    printf("  Go to [2] My Playlist to play them in order.\n");
    setColor(14);
    printf("  Path taken: ");
    for (i = 0; i < pathLen; i++) {
        printf("%s", MOOD_NAMES[path[i]]);
        if (i < pathLen - 1) printf(" -> ");
    }
    printf("\n");
    resetColor();
    printLine('=', 68);

    pressEnter();
}

/* ─────────────────────────────────────────
   DASHBOARD  —  
───────────────────────────────────────── */
void dashboard() {
    int choice;
    while (1) {
      
        loadPendingStack();

        clearScreen();
        printColoredLogo();   

        drawStatusBar();
        printf("\n");

        Song* previewSongs[8];
        int   previewCount = 0;
        {
            Song* s = library.head;
            while (s && previewCount < 8) { previewSongs[previewCount++] = s; s = s->next; }
        }

        
        drawPanelHeader("NAVIGATION", "MUSIC LIBRARY  /  QUICK VIEW");

        drawEmptyRow();

        char lNav[9][LEFT_INNER+1];

        snprintf(lNav[0], LEFT_INNER, "  [1] Input My Mood");
        snprintf(lNav[1], LEFT_INNER, "  [2] My Playlist  (%d)", playlist.count);
        snprintf(lNav[2], LEFT_INNER, "  [3] Listening History");
        snprintf(lNav[3], LEFT_INNER, "  [4] Song Rankings");
        snprintf(lNav[4], LEFT_INNER, "  [5] Browse Library");
        snprintf(lNav[5], LEFT_INNER, "  [6] Recommend a Song");
        if (pendingStack.count > 0)
            snprintf(lNav[6], LEFT_INNER, "  [7] Approvals [!%d]", pendingStack.count);
        else
            snprintf(lNav[6], LEFT_INNER, "  [7] Approve Songs");
        snprintf(lNav[7], LEFT_INNER, "  [8] Generate Playlist");
        snprintf(lNav[8], LEFT_INNER, "  [0] Log Out");

        char rHeader[RIGHT_INNER+1];
        snprintf(rHeader, sizeof(rHeader), "  %-4s %-15s %-12s %-7s",
                 "ID", "SONG TITLE", "ARTIST", "MOOD");

        {
            setColor(11); printf("\xBA "); 
            setColor(11); printf("%-*s", LEFT_INNER, lNav[0]);
            setColor(11); printf(" \xBA   \xBA "); 
            setColor(14); printf("%-*s", RIGHT_INNER, rHeader);
            setColor(11); printf(" \xBA\n"); resetColor();
        }

        {
            int i;
            setColor(11); printf("\xBA "); 
            setColor(11); printf("%-*s", LEFT_INNER, lNav[1]);
            setColor(11); printf(" \xBA   \xBA ");
            setColor(8);
            printf("  ");                          
            for (i=0;i<4;i++)  printf("\xC4");   
            printf(" ");
            for (i=0;i<15;i++) printf("\xC4");    
            printf(" ");
            for (i=0;i<12;i++) printf("\xC4");    
            printf(" ");
            for (i=0;i<7;i++)  printf("\xC4");    
            setColor(11); printf(" \xBA\n"); resetColor();
        }

        int row;
        for (row = 0; row < 7; row++) {
            char* navStr = lNav[row + 2];
            int lcolor = (row == 4 && pendingStack.count > 0) ? 12 :
                         (row == 6) ? 7 : 11;

            char rStr[RIGHT_INNER+1];
            if (row < previewCount) {
                Song* s = previewSongs[row];
                char t[16], a[13], m[8];
                strncpy(t, s->title,  15); t[15]='\0';
                strncpy(a, s->artist, 12); a[12]='\0';
                strncpy(m, s->mood,    7); m[7] ='\0';
                snprintf(rStr, sizeof(rStr), "  %-4d %-15s %-12s %-7s",
                         s->id, t, a, m);
            } else {
                rStr[0] = '\0';
            }

            int rcolor = (row < previewCount) ? 10 : 8;
            drawRow(lcolor, navStr, rcolor, rStr);
        }

        drawEmptyRow();

        
        drawPanelFooter();

        printf("\n");

        drawNowPlayingBar();

        printf("\n");
        setColor(14); printf("  Select Option > "); resetColor();
        scanf("%d", &choice);

        switch (choice) {
            case 1: moodMenu();            break;
            case 2: playlistMenu();        break;
            case 3: historyMenu();         break;
            case 4: rankingMenu();         break;
            case 5: libraryMenu();         break;
            case 6: recommendSongMenu();   break;
            case 7: approvePendingSongs(); break;
            case 8: moodTransitionMenu();  break;
            case 0: {
                char savedUser[MAX_STR];
                strncpy(savedUser, currentUser, MAX_STR-1);
                savedUser[MAX_STR-1]='\0';
                currentUser[0] = '\0';
                nowPlayingActive = 0;
                setColor(10); printf("\n  Goodbye, %s! See you next time.\n", savedUser); resetColor();
                pressEnter();
                return;
            }
            default:
                setColor(12); printf("\n  ! Invalid choice. Try again.\n"); resetColor();
                pressEnter();
        }
    }
}
void mainMenu() {
    int choice;
    while (1) {
        printHeader("WELCOME");
        setColor(7);  printf("  What would you like to do?\n\n");
        setColor(11); printf("  [1]  Register\n");
        setColor(11); printf("  [2]  Log In\n");
        setColor(7);  printf("  [0]  Exit\n\n");
        resetColor();
        printLine('-', 55);
        printf("  Choice: ");
        scanf("%d", &choice);

        if (choice == 1) {
            registerUser();
        } else if (choice == 2) {
            if (loginUser()) dashboard();
        } else if (choice == 0) {
            clearScreen();
            setColor(10);
            printf("\n\n  ~  Thank you for using EmoTune! ~\n\n");
            resetColor();
            break;
        } else {
            setColor(12); printf("\n  ! Invalid choice.\n"); resetColor();
            pressEnter();
        }
    }
}

void splashScreen() {
    int i;
    clearScreen();

    setColor(10);
    matrixIntro();
    Sleep(100);
    clearScreen();

    printf("\n");
    {
        int splashColors[7] = {12, 9, 10, 14, 11, 13, 5};
        int splashSplits[7] = {10, 18, 27, 35, 40, 51, 9999};
        const char* logoLines[] = {
            "  ______  __  __   ____  ______  _  _  _  _  ______ ",
            " |  ____||  \\/  | / __ \\|__  __|| || || || ||  ____|",
            " | |__   | |\\/| || |  | |  | |  | || || || || |__   ",
            " |  __|  | |  | || |  | |  | |  | || || || ||  __|  ",
            " | |____ | |  | || |__| |  | |  | ||_|| ||_|| |____ ",
            " |______||_|  |_| \\____/   |_|  |_|(_/ \\_/(_||______|"
        };
        int row2, col2, seg2, len2;
        for (row2 = 0; row2 < 6; row2++) {
            seg2 = 0;
            len2 = (int)strlen(logoLines[row2]);
            for (col2 = 0; col2 < len2; col2++) {
                if (col2 >= splashSplits[seg2] && seg2 < 6) seg2++;
                setColor(splashColors[seg2]);
                putchar(logoLines[row2][col2]);
            }
            putchar('\n');
            resetColor();
            fflush(stdout);
            Sleep(90);
        }
    }

    setColor(14);
    printf("\n              ~ ");
    typeWrite("Tune out your Emotions", 45);
    printf(" ~\n");
    resetColor();
    Sleep(300);

    printf("\n  ");
    setColor(8);
    printf("[");
    int barLen = 40;
    for (i = 0; i < barLen; i++) {
        setColor(10);
        printf("#");
        fflush(stdout);
        Sleep(35);
    }
    setColor(8);
    printf("]");
    resetColor();

    printf("\n\n  ");
    setColor(14);
    typeWrite("Loading your music experience...", 30);
    resetColor();
    Sleep(400);
    printf("\n");
    spinnerAnim(800, "Initializing library...");

    clearScreen();
}

/* ─────────────────────────────────────────
   MAIN  
───────────────────────────────────────── */
int main() {
    SetConsoleTitle(TEXT("EmoTune v1.1 - Emotion-Driven Music Recommender"));
    srand((unsigned)time(NULL));

    splashScreen(); 

    loadUsers();
    loadSongs();
    if (library.size == 0) seedDefaultSongs();

    hashInit();               
    { int u; for (u = 0; u < userCount; u++) hashInsertUser(u); }
    buildBST();                  
    buildSortedIdArray();        

    mainMenu();
    return 0;
}