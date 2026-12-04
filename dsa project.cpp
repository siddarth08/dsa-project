/*
    Music Playlist Management System Using Doubly Linked List
    Language : C++17
    Build    : g++ -std=c++17 -Wall -Wextra main.cpp -o playlist
*/

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace std;

// ======================== NODE ========================
// One node of the doubly linked list stores one song.
struct Song {
    int id;
    string title;
    string artist;
    int duration;        // stored in seconds
    Song* prev;          // link to the previous song
    Song* next;          // link to the next song
};

// ======================== LIST POINTERS ========================
struct Playlist {
    Song* head = nullptr;      // first song
    Song* tail = nullptr;      // last song
    Song* current = nullptr;   // song that is "playing"
    int count = 0;             // number of songs
};

// ======================== INPUT HELPERS ========================
void clearPlaylist(Playlist& p);      // defined in Module 2
Playlist* activePlaylist = nullptr;   // used only for cleanup on end of input

// Reads one full line. Ends the program safely if input is closed.
string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Exiting.\n";
        if (activePlaylist != nullptr) clearPlaylist(*activePlaylist);
        exit(0);
    }
    return line;
}

// Removes spaces from both ends of a string.
string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r");
    return s.substr(start, end - start + 1);
}

// Keeps asking until the user types text that is not empty.
string readText(const string& prompt) {
    while (true) {
        string text = trim(readLine(prompt));
        if (!text.empty()) return text;
        cout << "  This field cannot be empty.\n";
    }
}

// Keeps asking until the user types a whole number in [low, high].
// Only digits are accepted, so "12abc", "-5" and "2.5" are rejected.
int readInt(const string& prompt, int low, int high) {
    while (true) {
        string text = trim(readLine(prompt));
        bool valid = !text.empty() && text.size() <= 9;   // 9 digits fit in int
        for (char c : text) {
            if (!isdigit(static_cast<unsigned char>(c))) valid = false;
        }
        if (valid) {
            int value = stoi(text);
            if (value >= low && value <= high) return value;
        }
        cout << "  Invalid input. Enter a number from " << low << " to " << high << ".\n";
    }
}

// ======================== GENERAL HELPERS ========================
bool isEmpty(const Playlist& p) {
    return p.head == nullptr;
}

// Prints a message and returns true if there are no songs.
bool warnIfEmpty(const Playlist& p) {
    if (isEmpty(p)) {
        cout << "  Playlist is empty.\n";
        return true;
    }
    return false;
}

string toLower(string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

// Converts seconds into m:ss or h:mm:ss.
string formatTime(long long seconds) {
    long long h = seconds / 3600;
    long long m = (seconds % 3600) / 60;
    long long s = seconds % 60;
    string result;
    if (h > 0) {
        result = to_string(h) + ":" + (m < 10 ? "0" : "");
    }
    result += to_string(m) + ":" + (s < 10 ? "0" : "") + to_string(s);
    return result;
}

void printSong(const Song* s) {
    cout << "  ID: " << s->id
         << " | Title: " << s->title
         << " | Artist: " << s->artist
         << " | Duration: " << formatTime(s->duration) << "\n";
}

// Linear search by ID. Returns nullptr if not found.
Song* findById(const Playlist& p, int id) {
    for (Song* t = p.head; t != nullptr; t = t->next) {
        if (t->id == id) return t;
    }
    return nullptr;
}

// Returns the node at a position (1-based). Position must be valid.
Song* nodeAt(const Playlist& p, int position) {
    Song* t = p.head;
    for (int i = 1; i < position; i++) t = t->next;
    return t;
}

// Takes song details from the user and creates a new node with 'new'.
Song* createSong(const Playlist& p) {
    int id;
    while (true) {
        id = readInt("  Song ID: ", 1, 999999999);
        if (findById(p, id) == nullptr) break;
        cout << "  This ID already exists. Use a different one.\n";
    }
    string title = readText("  Song Title: ");
    string artist = readText("  Artist Name: ");
    int duration = readInt("  Duration in seconds: ", 1, 36000);
    return new Song{id, title, artist, duration, nullptr, nullptr};
}

// =============== MODULE 1: PLAYLIST CREATION ===============
void insertAtBeginning(Playlist& p, Song* node) {
    node->prev = nullptr;
    node->next = p.head;
    if (isEmpty(p)) {
        p.tail = node;           // only song: it is head and tail
        p.current = node;
    } else {
        p.head->prev = node;
    }
    p.head = node;
    p.count++;
}

void insertAtEnd(Playlist& p, Song* node) {
    node->next = nullptr;
    node->prev = p.tail;
    if (isEmpty(p)) {
        p.head = node;
        p.current = node;
    } else {
        p.tail->next = node;
    }
    p.tail = node;
    p.count++;
}

// Valid positions are 1 to count+1.
bool insertAtPosition(Playlist& p, Song* node, int position) {
    if (position < 1 || position > p.count + 1) return false;
    if (position == 1) {
        insertAtBeginning(p, node);
    } else if (position == p.count + 1) {
        insertAtEnd(p, node);
    } else {
        Song* after = nodeAt(p, position);   // node that will move one step right
        Song* before = after->prev;
        node->prev = before;
        node->next = after;
        before->next = node;
        after->prev = node;
        p.count++;
    }
    return true;
}

void displayForward(const Playlist& p) {
    if (warnIfEmpty(p)) return;
    cout << "\n  --- Playlist (Forward) ---\n";
    int position = 1;
    for (Song* t = p.head; t != nullptr; t = t->next) {
        cout << "  " << position++ << ".";
        printSong(t);
    }
}

// =============== MODULE 2: DELETION AND UPDATE ===============
// All deletions use this one function, so pointer updates are in one place.
void removeNode(Playlist& p, Song* node) {
    // If the playing song is deleted, move to the next one (or previous).
    if (p.current == node) {
        p.current = (node->next != nullptr) ? node->next : node->prev;
    }

    if (node->prev != nullptr) node->prev->next = node->next;
    else p.head = node->next;          // deleting the first song

    if (node->next != nullptr) node->next->prev = node->prev;
    else p.tail = node->prev;          // deleting the last song

    cout << "  Deleted: " << node->title << "\n";
    delete node;                       // free the memory
    p.count--;
}

void deleteById(Playlist& p, int id) {
    Song* node = findById(p, id);
    if (node == nullptr) cout << "  No song with ID " << id << ".\n";
    else removeNode(p, node);
}

void deleteFirst(Playlist& p) {
    if (!warnIfEmpty(p)) removeNode(p, p.head);
}

void deleteLast(Playlist& p) {
    if (!warnIfEmpty(p)) removeNode(p, p.tail);
}

void deleteAtPosition(Playlist& p, int position) {
    if (position < 1 || position > p.count) {
        cout << "  Invalid position.\n";
        return;
    }
    removeNode(p, nodeAt(p, position));
}

void updateTitle(Song* s) {
    s->title = readText("  New title: ");
    cout << "  Title updated.\n";
}

void updateArtist(Song* s) {
    s->artist = readText("  New artist name: ");
    cout << "  Artist updated.\n";
}

void updateDuration(Song* s) {
    s->duration = readInt("  New duration in seconds: ", 1, 36000);
    cout << "  Duration updated.\n";
}

// Deletes every node one by one so that no memory is leaked.
void clearPlaylist(Playlist& p) {
    Song* t = p.head;
    while (t != nullptr) {
        Song* nextSong = t->next;   // save the link before deleting
        delete t;
        t = nextSong;
    }
    p.head = p.tail = p.current = nullptr;
    p.count = 0;
}

// =============== MODULE 3: PLAYBACK NAVIGATION ===============
void showCurrent(const Playlist& p) {
    if (warnIfEmpty(p)) return;
    cout << "  Now Playing ->";
    printSong(p.current);
}

void playFirst(Playlist& p) {
    if (warnIfEmpty(p)) return;
    p.current = p.head;
    showCurrent(p);
}

void playLast(Playlist& p) {
    if (warnIfEmpty(p)) return;
    p.current = p.tail;
    showCurrent(p);
}

// Returns false if it could not move.
bool playNext(Playlist& p) {
    if (warnIfEmpty(p)) return false;
    if (p.current->next == nullptr) {
        cout << "  No next song. You are at the last song.\n";
        return false;
    }
    p.current = p.current->next;
    showCurrent(p);
    return true;
}

bool playPrevious(Playlist& p) {
    if (warnIfEmpty(p)) return false;
    if (p.current->prev == nullptr) {
        cout << "  No previous song. You are at the first song.\n";
        return false;
    }
    p.current = p.current->prev;
    showCurrent(p);
    return true;
}

// Step-by-step browsing in one direction, starting from the current song.
void navigate(Playlist& p, bool forward) {
    if (warnIfEmpty(p)) return;
    showCurrent(p);
    while (true) {
        int choice = readInt(forward ? "  1 = Next song, 0 = Stop: "
                                     : "  1 = Previous song, 0 = Stop: ", 0, 1);
        if (choice == 0) break;
        bool moved = forward ? playNext(p) : playPrevious(p);
        if (!moved) break;
    }
}

// =============== MODULE 4: SEARCH AND DISPLAY ===============
// Case-insensitive search that also matches part of a name.
// byTitle = true searches titles, false searches artists.
void searchByText(const Playlist& p, const string& key, bool byTitle) {
    if (warnIfEmpty(p)) return;
    string wanted = toLower(key);
    int position = 1, found = 0;
    for (Song* t = p.head; t != nullptr; t = t->next, position++) {
        string field = toLower(byTitle ? t->title : t->artist);
        if (field.find(wanted) != string::npos) {
            cout << "  Position " << position << ":";
            printSong(t);
            found++;
        }
    }
    if (found == 0) cout << "  No matching song found.\n";
}

void searchById(const Playlist& p, int id) {
    if (warnIfEmpty(p)) return;
    Song* s = findById(p, id);
    if (s == nullptr) cout << "  No song with ID " << id << ".\n";
    else printSong(s);
}

// Uses the tail pointer and prev links.
void displayBackward(const Playlist& p) {
    if (warnIfEmpty(p)) return;
    cout << "\n  --- Playlist (Backward) ---\n";
    int position = p.count;
    for (Song* t = p.tail; t != nullptr; t = t->prev) {
        cout << "  " << position-- << ".";
        printSong(t);
    }
}

// Counts by traversing the list.
int totalSongs(const Playlist& p) {
    int total = 0;
    for (Song* t = p.head; t != nullptr; t = t->next) total++;
    return total;
}

long long totalDuration(const Playlist& p) {
    long long total = 0;
    for (Song* t = p.head; t != nullptr; t = t->next) total += t->duration;
    return total;
}

// ======================== MENUS ========================
// Replaces the old playlist with a new one.
void createPlaylist(Playlist& p) {
    if (!isEmpty(p)) {
        int yes = readInt("  This erases the current playlist. 1 = Yes, 0 = No: ", 0, 1);
        if (yes == 0) return;
        clearPlaylist(p);
    }
    int n = readInt("  How many songs to add (0 to 100): ", 0, 100);
    for (int i = 1; i <= n; i++) {
        cout << "\n  Song " << i << " of " << n << "\n";
        insertAtEnd(p, createSong(p));
    }
    cout << "  Playlist created with " << p.count << " song(s).\n";
}

void addMenu(Playlist& p) {
    cout << "\n  --- Add Song ---\n"
         << "  1. At beginning\n  2. At end\n  3. At a position\n"
         << "  4. Display all songs\n  0. Back\n";
    int choice = readInt("  Choice: ", 0, 4);
    if (choice == 0) return;
    if (choice == 4) { displayForward(p); return; }

    int position = 1;
    if (choice == 3) {
        position = readInt("  Position (1 to " + to_string(p.count + 1) + "): ",
                           1, p.count + 1);
    }
    Song* node = createSong(p);
    if (choice == 1) insertAtBeginning(p, node);
    else if (choice == 2) insertAtEnd(p, node);
    else if (!insertAtPosition(p, node, position)) {
        delete node;                      // avoid a memory leak
        cout << "  Invalid position.\n";
        return;
    }
    cout << "  Song added.\n";
}

void deleteMenu(Playlist& p) {
    cout << "\n  --- Delete Song ---\n"
         << "  1. By Song ID\n  2. First song\n  3. Last song\n"
         << "  4. At a position\n  0. Back\n";
    int choice = readInt("  Choice: ", 0, 4);
    if (choice == 0 || warnIfEmpty(p)) return;
    switch (choice) {
        case 1: deleteById(p, readInt("  Song ID: ", 1, 999999999)); break;
        case 2: deleteFirst(p); break;
        case 3: deleteLast(p); break;
        case 4:
            deleteAtPosition(p, readInt("  Position (1 to " + to_string(p.count) + "): ",
                                        1, p.count));
            break;
    }
}

void updateMenu(Playlist& p) {
    if (warnIfEmpty(p)) return;
    Song* s = findById(p, readInt("  Song ID to update: ", 1, 999999999));
    if (s == nullptr) {
        cout << "  Song not found.\n";
        return;
    }
    printSong(s);
    cout << "\n  --- Update ---\n"
         << "  1. Title\n  2. Artist\n  3. Duration\n  0. Back\n";
    switch (readInt("  Choice: ", 0, 3)) {
        case 1: updateTitle(s); break;
        case 2: updateArtist(s); break;
        case 3: updateDuration(s); break;
    }
}

void playbackMenu(Playlist& p) {
    if (warnIfEmpty(p)) return;
    while (true) {
        cout << "\n  --- Playback Navigation ---\n"
             << "  1. Play first song\n  2. Play last song\n"
             << "  3. Play next song\n  4. Play previous song\n"
             << "  5. Show current song\n  6. Navigate forward\n"
             << "  7. Navigate backward\n  0. Back\n";
        switch (readInt("  Choice: ", 0, 7)) {
            case 1: playFirst(p); break;
            case 2: playLast(p); break;
            case 3: playNext(p); break;
            case 4: playPrevious(p); break;
            case 5: showCurrent(p); break;
            case 6: navigate(p, true); break;
            case 7: navigate(p, false); break;
            case 0: return;
        }
    }
}

void searchMenu(const Playlist& p) {
    if (warnIfEmpty(p)) return;
    cout << "\n  --- Search Song ---\n"
         << "  1. By title\n  2. By artist\n  3. By Song ID\n  0. Back\n";
    switch (readInt("  Choice: ", 0, 3)) {
        case 1: searchByText(p, readText("  Title: "), true); break;
        case 2: searchByText(p, readText("  Artist: "), false); break;
        case 3: searchById(p, readInt("  Song ID: ", 1, 999999999)); break;
    }
}

void showMainMenu() {
    cout << "\n==========================================\n"
         << "        MUSIC PLAYLIST MANAGER\n"
         << "==========================================\n"
         << "   1. Create Playlist\n"
         << "   2. Add Song\n"
         << "   3. Delete Song\n"
         << "   4. Update Song Details\n"
         << "   5. Playback Navigation\n"
         << "   6. Search Song\n"
         << "   7. Display Playlist Forward\n"
         << "   8. Display Playlist Backward\n"
         << "   9. Show Total Playlist Duration\n"
         << "  10. Show Total Songs\n"
         << "  11. Clear Playlist\n"
         << "  12. Exit\n"
         << "==========================================\n";
}

int main() {
    Playlist playlist;
    activePlaylist = &playlist;

    while (true) {
        showMainMenu();
        switch (readInt("  Enter choice: ", 1, 12)) {
            case 1: createPlaylist(playlist); break;
            case 2: addMenu(playlist); break;
            case 3: deleteMenu(playlist); break;
            case 4: updateMenu(playlist); break;
            case 5: playbackMenu(playlist); break;
            case 6: searchMenu(playlist); break;
            case 7: displayForward(playlist); break;
            case 8: displayBackward(playlist); break;
            case 9:
                cout << "  Total duration: " << formatTime(totalDuration(playlist)) << "\n";
                break;
            case 10:
                cout << "  Total songs: " << totalSongs(playlist) << "\n";
                break;
            case 11:
                if (!warnIfEmpty(playlist)) {
                    clearPlaylist(playlist);
                    cout << "  Playlist cleared.\n";
                }
                break;
            case 12:
                clearPlaylist(playlist);      // free all memory before exit
                cout << "  Goodbye!\n";
                return 0;
        }
    }
}
