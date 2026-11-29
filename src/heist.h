#ifndef HEIST_H
#define HEIST_H
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <cctype>
using namespace std;

// Enums utilize readable names for the player's state, menu, and clue row.
// The classes utilize these values to keep game decisions clear and consistent.
enum WordRow { Word1, Word2 };
enum GameState { Menu, Playing, Won, Lost, Exit };
enum MenuChoice { NewGame = 1, ViewLeaderBoard, AboutGame, GameRules, ExitGame };

// Class Begin: GameException - one exception type keeps game errors consistent.
class GameException {
    string message;
public:
    // Prefix every message so invalid actions are easy to recognize.
    GameException(const string& text);
    // Return the stored error message to the caller.
    const char* what() const;
};

// Class Begin: Tile - this structure utilizes a letter and a filled flag.
struct Tile {
    char tileLetter;
    bool filled;
    // Initialize an empty or filled letter slot.
    Tile(char letter = ' ', bool isFilled = false);
    // Compare two clue letters for equality or ordering.
    bool operator==(const Tile& other) const;
    bool operator<(const Tile& other) const;
    // Provide stream input and output for a tile.
    friend ostream& operator<<(ostream& out, const Tile& tile);
    friend istream& operator>>(istream& in, Tile& tile);
};

// Class Begin: Clue - one carrier object moves a letter to the board.
struct Clue {
    char clueLetter;
    int cluePosition;
    WordRow clueRow;
    // Store the letter, its 1-based position, and its row.
    Clue(char letter = ' ', int position = 0, WordRow row = Word1);
};

// Class Begin: Location - a cottage room provides one Word 1 clue.
struct Location {
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;
    // Initialize a room and mark it as not searched.
    Location(string name = "", char letter = ' ', int position = 0,
             WordRow row = Word1, bool searched = false);
    // Support the required stream operators for location records.
    friend ostream& operator<<(ostream& out, const Location& location);
    friend istream& operator>>(istream& in, Location& location);
};

// Class Begin: DynamicArray - a generic template replaces repeated raw DMA.
// Other classes utilize this template instead of duplicating memory code.
template <class T>
class DynamicArray {
    T* data;
    int count;
    int capacity;
    // Grow the allocation and preserve every current element.
    void grow() {
        int newCapacity = capacity * 2;
        T* next = new T[newCapacity];
        for (int i = 0; i < count; i++) next[i] = data[i];
        delete[] data;
        data = next;
        capacity = newCapacity;
    }
public:
    // Allocate storage for a reusable collection of any type.
    DynamicArray(int size = 4) : data(0), count(0), capacity(size < 1 ? 1 : size) {
        data = new T[capacity];
    }
    // Deep-copy the elements into a separate allocation.
    DynamicArray(const DynamicArray<T>& other) : data(new T[other.capacity]), count(other.count), capacity(other.capacity) {
        for (int i = 0; i < count; i++) data[i] = other.data[i];
    }
    // Replace this collection with a deep copy of another collection.
    DynamicArray<T>& operator=(const DynamicArray<T>& other) {
        if (this != &other) {
            T* next = new T[other.capacity];
            for (int i = 0; i < other.count; i++) next[i] = other.data[i];
            delete[] data;
            data = next; count = other.count; capacity = other.capacity;
        }
        return *this;
    }
    // Release the allocated storage when the collection is destroyed.
    ~DynamicArray() { delete[] data; }
    // Add a value and expand storage when required.
    void add(const T& value) { if (count == capacity) grow(); data[count++] = value; }
    // Access an element after validating its index.
    T& at(int index) { if (index < 0 || index >= count) throw GameException("Array index is invalid."); return data[index]; }
    const T& at(int index) const { if (index < 0 || index >= count) throw GameException("Array index is invalid."); return data[index]; }
    // Replace an existing element after checking the index.
    void set(int index, const T& value) { if (index < 0 || index >= count) throw GameException("Array index is invalid."); data[index] = value; }
    // Return the number of elements currently stored.
    int size() const { return count; }
    // Reset the logical count without releasing reusable capacity.
    void clear() { count = 0; }
};

// Class Begin: TileRack - it utilizes DynamicArray to manage collected clues.
class TileRack {
    DynamicArray<Tile> tiles;
    DynamicArray<int> positions;
    int limit;
public:
    // Create a rack with a fixed maximum number of clues.
    TileRack(int maxItems = 16);
    // Deep-copy a rack and its board positions.
    TileRack(const TileRack& other);
    // Assign a separate copy of another rack.
    TileRack& operator=(const TileRack& other);
    // Add one letter and its original board position.
    void addTile(char letter, int position);
    // Remove one clue while preserving the order of the remaining clues.
    void removeTile(int index);
    // Display every letter with its board position.
    void display() const;
    // Return the number of letters stored in this rack.
    int getCount() const;
    // Clear the rack before a new game starts.
    void clear();
    // Merge two racks with a space between their letters.
    friend TileRack operator+(const TileRack& first, const TileRack& second);
};

// Class Begin: Character - abstract base for the people in the cottage.
class Character {
    friend class GameEngine;
protected:
    string characterName, characterRole, nationality;
    bool isCulprit;
    WordRow clueRowChar;
    char letterClueChar;
    int boardPosChar;
public:
    // Initialize common details shared by every character type.
    Character(const string& name = "", const string& role = "", const string& nation = "", bool culprit = false);
    // Copy all common fields, including the assigned clue.
    Character(const Character& other);
    // Assign common fields without changing the object's dynamic type.
    Character& operator=(const Character& other);
    // Keep deletion safe when a derived object uses a base pointer.
    virtual ~Character();
    // Set and retrieve the clue assigned to this character.
    void setClue(char letter, int position, WordRow row);
    Clue getClue() const;
    string getName() const;
    string getRole() const;
    string getNationality() const;
    bool getIsCulprit() const;
    // Concrete characters provide their own display and interview rule.
    virtual void display() const = 0;
    virtual int interviewThreshold() const = 0;
    // Required friend stream operations for the character base.
    friend ostream& operator<<(ostream& out, const Character& person);
    friend istream& operator>>(istream& in, Character& person);
};

// Class Begin: Detective - player statistics and clue-rack references.
class Detective : public Character {
    int credibility, turns;
    TileRack* locationRack;
    TileRack* characterRack;
public:
    // Start a new detective with the default statistics.
    Detective(const string& name = "Detective");
    // Copy stats and non-owning references to the clue racks.
    Detective(const Detective& other);
    // Assign the detective's common data and current statistics.
    Detective& operator=(const Detective& other);
    // Display the detective's current game status.
    void display() const;
    // The player is not an interview target.
    int interviewThreshold() const;
    // Connect the detective with the engine's two clue racks.
    void setRacks(TileRack* locations, TileRack* characters);
    // Store a clue in the rack matching its row.
    void collectClue(const Clue& clue);
    // Track one game action and apply credibility penalties.
    void addTurn();
    void reduceCredibility(int amount);
    // Reset stats for another investigation.
    void resetStats(int startingCredibility);
    int getCredibility() const;
    int getTurns() const;
};

// Class Begin: Victim - business owner included in interviews but not suspect.
class Victim : public Character {
public:
    // Create the French business owner from the character data file.
    Victim(const string& name, const string& nation);
    // Display the victim's profile.
    void display() const;
    // The victim requires credibility of at least 80.
    int interviewThreshold() const;
};

// Class Begin: Suspect - abstract parent of all seven suspect roles.
class Suspect : public Character {
public:
    // Initialize a suspect and its runtime culprit flag.
    Suspect(const string& name = "", const string& role = "", const string& nation = "", bool culprit = false);
    // Derived suspects must provide their own display method.
    virtual void display() const = 0;
};

// Class Begin: BusinessRelations - virtual branch shared by partners and PA.
class BusinessRelations : virtual public Suspect {
public:
    // Initialize the business relationship branch of the hierarchy.
    BusinessRelations(const string& name = "", const string& role = "", const string& nation = "", bool culprit = false);
};

// Class Begin: HouseHelp - branch for cook, guard, and servant.
class HouseHelp : public Suspect {
public:
    // Initialize a member of the household staff.
    HouseHelp(const string& name = "", const string& role = "", const string& nation = "", bool culprit = false);
};

// Class Begin: CloseRelations - virtual branch shared by child and PA.
class CloseRelations : virtual public Suspect {
public:
    // Initialize the close-family relationship branch.
    CloseRelations(const string& name = "", const string& role = "", const string& nation = "", bool culprit = false);
};

// Class Begin: Partner - represents Partner 1 or Partner 2.
class Partner : public BusinessRelations {
public:
    // Initialize one business partner with the role read from the file.
    Partner(const string& name, const string& role, const string& nation, bool culprit);
    // Display the partner's profile and interview threshold.
    void display() const;
    int interviewThreshold() const;
};

// Class Begin: PA - multiple inheritance uses virtual Suspect to solve the diamond.
class PA : public BusinessRelations, public CloseRelations {
public:
    // Initialize one shared Suspect base for both relationship paths.
    PA(const string& name, const string& nation, bool culprit);
    // Display the personal assistant's profile.
    void display() const;
    // The PA can be interviewed at 35 credibility.
    int interviewThreshold() const;
};

// Class Begin: Cook - household staff suspect with no minimum credibility.
class Cook : public HouseHelp {
public:
    // Initialize the cook's profile and culprit status.
    Cook(const string& name, const string& nation, bool culprit);
    void display() const;
    int interviewThreshold() const;
};

// Class Begin: Guard - household staff suspect with no minimum credibility.
class Guard : public HouseHelp {
public:
    // Initialize the guard's profile and culprit status.
    Guard(const string& name, const string& nation, bool culprit);
    void display() const;
    int interviewThreshold() const;
};

// Class Begin: Servant - household staff suspect with no minimum credibility.
class Servant : public HouseHelp {
public:
    // Initialize the servant's profile and culprit status.
    Servant(const string& name, const string& nation, bool culprit);
    void display() const;
    int interviewThreshold() const;
};

// Class Begin: Child - close relation; the sample owner child is 17 and panicked.
class Child : public CloseRelations {
    int age;
public:
    // Initialize the teenage child and retain the age in the derived class.
    Child(const string& name, const string& nation, bool culprit, int childAge = 17);
    void display() const;
    // The child can be interviewed at 75 credibility.
    int interviewThreshold() const;
};

// Class Begin: Cottage - stores the seven rooms in a dynamic location cache.
class Cottage {
    // Aggregation-style link to a separate dynamic collection of Location records.
    DynamicArray<Location>* LocCache;
public:
    // Allocate the location cache for the cottage.
    Cottage();
    // Deep-copy all location records into a separate cache.
    Cottage(const Cottage& other);
    // Assign a deep copy of another cottage's locations.
    Cottage& operator=(const Cottage& other);
    // Delete the location cache when the cottage is destroyed.
    ~Cottage();
    // Add, retrieve, display, and count the cottage locations.
    void addLocation(const Location& location);
    Location& getLocation(int index);
    const Location& getLocation(int index) const;
    void displayLocations() const;
    int getLocationCount() const;
    void clear();
};

// Class Begin: Scrabble - two dynamic rows hold Word 1 and Word 2.
class Scrabble {
    DynamicArray<Tile> wordOne, wordTwo;
    string targetWordOne, targetWordTwo;
public:
    // Create an empty board before a culprit profile is selected.
    Scrabble();
    // Deep-copy both rows and their target words.
    Scrabble(const Scrabble& other);
    // Assign an independent copy of another board.
    Scrabble& operator=(const Scrabble& other);
    // Prepare seven and eight empty positions for the selected profile.
    void reset(const string& firstWord, const string& secondWord);
    // Place a clue at the exact 1-based position supplied by the clue.
    void placeClue(const Clue& clue);
    // Display both board rows and completion status.
    void displayBoard() const;
    // Check row completion, return the formed word, and verify user input.
    bool isRowComplete(WordRow row) const;
    string getFormedWord(WordRow row) const;
    bool checkWord(WordRow row, const string& enteredWord) const;
    // Required stream operators for Scrabble.
    friend ostream& operator<<(ostream& out, const Scrabble& board);
    friend istream& operator>>(istream& in, Scrabble& board);
};

// Class Begin: LeaderBoard - associated with GameEngine through a pointer.
class LeaderBoard {
    string filePath;
public:
    // Store the persistent score file location.
    LeaderBoard(const string& path = "scoreBoard.txt");
    // Append the final result of one completed game.
    void addResult(const string& detective, const string& result, int credibility,
                   int turnsLeft, const string& culprit, const string& date);
    // Display all saved game results.
    void display() const;
};

// Class Begin: GameEngine - singleton that coordinates all game modules.
class GameEngine {
    static const int LOCATIONS = 7;
    static const int PEOPLE = 8;
    struct Profile { string role, wordOne, wordTwo; };
    GameState state;
    // Composition: engine owns the detective, cottage, board, and two clue racks.
    // These objects utilize the engine lifecycle and are reset for every new game.
    Detective detective;
    Cottage cottage;
    Scrabble scrabble;
    TileRack locationRack, characterRack;
    // Association: leaderboard is connected through a non-owning service pointer.
    LeaderBoard* scoreBoard;
    Character* people[PEOPLE];
    bool searched[LOCATIONS], interviewed[PEOPLE];
    Profile profiles[7];
    int profileCount;
    string culpritRole, wordOne, wordTwo, detectiveName;
    int maxTurns, startingCredibility, wrongTurnPenalty, wrongWordPenalty;
    bool wordOneSolved, wordTwoSolved;

    // Private construction guarantees that only one engine controls the game.
    GameEngine();
    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;
    // Helpers for parsing files, reading input, and preparing the game.
    int split(const string& line, string fields[], int limit) const;
    int number(const string& value) const;
    string upper(const string& value) const;
    int profileColumn() const;
    string dateToday() const;
    void loadRules();
    void loadProfiles();
    void loadLocations();
    void loadPeople();
    void clearPeople();
    void showAbout() const;
    void showRules() const;
    void mainMenu() const;
    void newGame();
    void play();
    void visitLocation();
    void interviewPerson();
    void formWord();
    void accuse();
    void status() const;
    bool lost() const;
    Character* culprit() const;
    void wrongTurn();
    void finish(bool won);
public:
    // Return the single game engine instance.
    static GameEngine& getInstance();
    // Free dynamic characters and the associated score service.
    ~GameEngine();
    // Show the opening story and run the main menu loop.
    void run();
};
#endif
