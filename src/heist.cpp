#include "heist.h"

// Small helpers keep console formatting and text cleanup consistent
static string trim(const string& text) {
    int a = 0, b = (int)text.length() - 1;
    while (a <= b && (text[a] == ' ' || text[a] == '\t' || text[a] == '\r')) a++;
    while (b >= a && (text[b] == ' ' || text[b] == '\t' || text[b] == '\r')) b--;
    return (a > b) ? "" : text.substr(a, b - a + 1);
}
static void clearScreen() { 
    cout << "\033[2J\033[1;1H"; }
static void banner(const string& title) {
    cout << "\n============================================================\n";
    cout << "                    THE LOCKER HEIST\n             " << title << "\n";
    cout << "============================================================\n";
}
static bool yes(const string& text) {
    return text.length() > 0 && (toupper((unsigned char)text[0]) == 'Y');
}

// Class Begin: GameException implementation.
// Prefix errors so the user can distinguish invalid actions from normal output.
GameException::GameException(const string& text) : message("HEIST ERROR: " + text) {}
// Return the stored error text to the game loop or main function.
const char* GameException::what() const { 
    return message.c_str(); 
}

// Class Begin: Tile and Clue implementations.
// Initialize a letter slot and keep its filled state explicit.
Tile::Tile(char letter, bool isFilled) : tileLetter(letter), filled(isFilled) {}
// Compare two letters so clue tiles can be checked consistently.
bool Tile::operator==(const Tile& other) const { return tileLetter == other.tileLetter; }
bool Tile::operator<(const Tile& other) const { return tileLetter < other.tileLetter; }
// Stream operators make a tile easy to inspect or load.
ostream& operator<<(ostream& out, const Tile& tile) {
    out << (tile.filled ? tile.tileLetter : ' '); 
    return out; 
}
istream& operator>>(istream& in, Tile& tile) { 
    in >> tile.tileLetter; if (in) tile.filled = true;
    return in; 
}
// Keep a clue's letter, board position, and row together.
Clue::Clue(char letter, int position, WordRow row) : clueLetter(letter), cluePosition(position), clueRow(row) {}

// Class Begin: Location implementation.
// Initialize a room and mark it as not searched.
Location::Location(string name, char letter, int position, WordRow row, bool searched): locName(name), letterClueLoc(letter), boardPosLoc(position), locRow(row), locSearchFlag(searched) {}
// Display the room's assigned clue information.
ostream& operator<<(ostream& out, const Location& loc) {
    out << loc.locName << " | Letter: " << loc.letterClueLoc << " | Position: " << loc.boardPosLoc;
    return out;
}
// Read a location record from a stream.
istream& operator>>(istream& in, Location& loc) {
    in >> loc.locName >> loc.letterClueLoc >> loc.boardPosLoc; loc.locRow = Word1; loc.locSearchFlag = false; 
    return in;
}

// Class Begin: TileRack implementation.
/* Earlier raw-DMA approach retained for the template refactor:
   Tile* oldRack = new Tile[16]; oldRack[count] = clueTile; delete[] oldRack;
   The current rack utilizes DynamicArray<Tile> and DynamicArray<int>.
*/
// Create a rack with a maximum number of clues.
TileRack::TileRack(int maxItems) : tiles(), positions(), limit(maxItems) {}
// Deep-copy the rack's tiles and their positions.
TileRack::TileRack(const TileRack& other) : tiles(other.tiles), positions(other.positions), limit(other.limit) {}
// Assign independent dynamic arrays from another rack.
TileRack& TileRack::operator=(const TileRack& other) {
    if (this != &other) { 
        tiles = other.tiles; positions = other.positions; limit = other.limit;
    } 
    return *this;
}
// Add one clue and reject an attempt to exceed the rack capacity.
void TileRack::addTile(char letter, int position) {
    if (tiles.size() >= limit) { 
        throw GameException("The clue rack is full.");
    }
    tiles.add(Tile(letter, true)); positions.add(position);
}
// Remove one clue while keeping the remaining entries in their original order.
void TileRack::removeTile(int index) {
    if (tiles.size() == 0) { 
        throw GameException("The clue rack is empty."); 
    }
    if (index < 0 || index >= tiles.size()) {
        throw GameException("The rack position is invalid.");
    }
    DynamicArray<Tile> newTiles(limit); DynamicArray<int> newPositions(limit);
    for (int i = 0; i < tiles.size(); i++) {
        if (i != index) {
            newTiles.add(tiles.at(i));
            newPositions.add(positions.at(i));
        }
        tiles = newTiles; positions = newPositions;
    }
}
// Display each letter with the position from which it was collected.
void TileRack::display() const {
    if (tiles.size() == 0) { 
        cout << "(empty)\n";
        return; 
    }
    for (int i = 0; i < tiles.size(); i++) {
        cout << "[" << tiles.at(i).tileLetter << " @ " << positions.at(i) << "] ";
    }
    cout << "\n";
}
// Return the number of collected letters.
int TileRack::getCount() const {
    return tiles.size(); 
}
// Clear both dynamic collections for a new investigation.
void TileRack::clear() {
    tiles.clear(); positions.clear();
}
// Merge two racks and place a blank tile between their clue sequences.
TileRack operator+(const TileRack& first, const TileRack& second) {
    TileRack merged(first.limit + second.limit + 1);
    for (int i = 0; i < first.tiles.size(); i++) {
        merged.addTile(first.tiles.at(i).tileLetter, first.positions.at(i));
        merged.addTile(' ', 0);
    }
    for (int i = 0; i < second.tiles.size(); i++) {
        merged.addTile(second.tiles.at(i).tileLetter, second.positions.at(i));
        return merged;
    }
}

// Class Begin: Character hierarchy implementation.
// Initialize the shared fields used by all character objects.
Character::Character(const string& name, const string& role, const string& nation, bool culprit)
    : characterName(name), characterRole(role), nationality(nation), isCulprit(culprit),
      clueRowChar(Word2), letterClueChar(' '), boardPosChar(0) {}
Character::Character(const Character& other)
    : characterName(other.characterName), characterRole(other.characterRole), nationality(other.nationality),
      isCulprit(other.isCulprit), clueRowChar(other.clueRowChar), letterClueChar(other.letterClueChar), boardPosChar(other.boardPosChar) {}
// Assign common data without changing the object's dynamic type.
Character& Character::operator=(const Character& other) {
    if (this != &other) { 
        characterName = other.characterName;
        characterRole = other.characterRole;
        nationality = other.nationality;
        isCulprit = other.isCulprit; 
        clueRowChar = other.clueRowChar;
        letterClueChar = other.letterClueChar; 
        boardPosChar = other.boardPosChar;
    }
    return *this;
}
// Virtual destructor allows safe deletion through Character pointers.
Character::~Character() {}
// Assign a profile letter and its Scrabble position to this person.
void Character::setClue(char letter, int position, WordRow row) {
    letterClueChar = letter;
    boardPosChar = position;
    clueRowChar = row; 
}
// Package the character clue for the board and detective rack.
Clue Character::getClue() const {
    return Clue(letterClueChar, boardPosChar, clueRowChar); 
}
string Character::getName() const {
    return characterName; 
}
string Character::getRole() const { 
    return characterRole; 
}
string Character::getNationality() const {
    return nationality;
}
bool Character::getIsCulprit() const {
    return isCulprit;
}
// Stream operators provide common Character input and output.
ostream& operator<<(ostream& out, const Character& person) { 
    out << person.characterName << " (" << person.characterRole << ", " << person.nationality << ")"; 
    return out;
}
istream& operator>>(istream& in, Character& person) { 
    getline(in, person.characterName);
    getline(in, person.characterRole);
    getline(in, person.nationality); 
    return in; 
}

// Initialize the detective with starting credibility and empty rack references.
Detective::Detective(const string& name) : Character(name, "Detective", "Player", false), credibility(100), turns(0), locationRack(0), characterRack(0) {}
// Copy detective statistics and non-owning references to the game engine's racks.
Detective::Detective(const Detective& other) : Character(other), credibility(other.credibility), turns(other.turns), locationRack(other.locationRack), characterRack(other.characterRack) {}
// Assign detective details and statistics while retaining non-owning rack links.
Detective& Detective::operator=(const Detective& other) {
    if (this != &other) {
        Character::operator=(other);
        credibility = other.credibility;
        turns = other.turns; 
        locationRack = other.locationRack;
        characterRack = other.characterRack; 
    }
    return *this;
}
// Display the player's current information.
void Detective::display() const {
    cout << characterName << " | Detective | Credibility: " << credibility << " | Turns: " << turns << "\n"; 
}
// The detective is the player and cannot be interviewed.
int Detective::interviewThreshold() const { 
    return 101;
}
// Connect the detective with the two racks owned by GameEngine.
void Detective::setRacks(TileRack* loc, TileRack* chars) {
    locationRack = loc; 
    characterRack = chars;
}
// Store a collected clue in the rack matching its WordRow.
void Detective::collectClue(const Clue& clue) {
    if (clue.clueRow == Word1) {
        if (!locationRack) {
            throw GameException("Location rack is not connected.");
        }
        locationRack->addTile(clue.clueLetter, clue.cluePosition);
    }
    else {
        if (!characterRack) {
            throw GameException("Character rack is not connected.");
        }
        characterRack->addTile(clue.clueLetter, clue.cluePosition);
    }
}
// Update the turn count and reduce credibility after a penalty.
void Detective::addTurn() { 
    turns++; 
}
void Detective::reduceCredibility(int amount) {
    credibility -= amount;
    if (credibility < 0) {
        credibility = 0;
    }
}
// Reset statistics before a fresh game begins.
void Detective::resetStats(int start) {
    credibility = start;
    turns = 0;
}
int Detective::getCredibility() const { 
    return credibility;
}
int Detective::getTurns() const {
    return turns;
}

// Create the victim, who is part of the story but not a possible culprit.
Victim::Victim(const string& name, const string& nation) : Character(name, "Victim", nation, false) {}
// Display the business owner's profile.
void Victim::display() const { 
    cout << characterName << " | Business Owner (Victim) | " << nationality;
}
// The victim requires at least 80 credibility for an interview.
int Victim::interviewThreshold() const {
    return 80; 
}
// Initialize the suspect base and its runtime culprit status.
Suspect::Suspect(const string& name, const string& role, const string& nation, bool culprit) : Character(name, role, nation, culprit) {}
// Initialize the business relationship branch; Suspect is inherited virtually.
BusinessRelations::BusinessRelations(const string& n, const string& r, const string& nat, bool c) : Suspect(n, r, nat, c) {}
// Initialize the household staff branch of the hierarchy.
HouseHelp::HouseHelp(const string& n, const string& r, const string& nat, bool c) : Suspect(n, r, nat, c) {}
// Initialize the close-family branch; Suspect is inherited virtually.
CloseRelations::CloseRelations(const string& n, const string& r, const string& nat, bool c) : Suspect(n, r, nat, c) {}

// Initialize one business partner and its virtual Suspect base.
Partner::Partner(const string& n, const string& r, const string& nat, bool c) : Suspect(n, r, nat, c), BusinessRelations(n, r, nat, c) {}
// Display the partner through the polymorphic interface.
void Partner::display() const {
    cout << characterName << " | " << characterRole << " | " << nationality;
}
// Business partners require at least 50 credibility.
int Partner::interviewThreshold() const { 
    return 50; 
}
// Initialize the PA once through the shared virtual Suspect base.
PA::PA(const string& n, const string& nat, bool c) : Suspect(n, "PA", nat, c), BusinessRelations(n, "PA", nat, c), CloseRelations(n, "PA", nat, c) {}
// Display the personal assistant's profile.
void PA::display() const {
    cout << characterName << " | Personal Assistant | " << nationality; 
}
// The PA requires 35 credibility for an interview.
int PA::interviewThreshold() const {
    return 35; 
}
// Initialize the cook as a household staff suspect.
Cook::Cook(const string& n, const string& nat, bool c) : HouseHelp(n, "Cook", nat, c) {}
// Display the cook's profile.
void Cook::display() const {
    cout << characterName << " | Cook | " << nationality; 
}
int Cook::interviewThreshold() const {
    return 0;
}
// Initialize the guard as a household staff suspect.
Guard::Guard(const string& n, const string& nat, bool c) : HouseHelp(n, "Guard", nat, c) {}
// Display the guard's profile.
void Guard::display() const {
    cout << characterName << " | Guard | " << nationality;
}
int Guard::interviewThreshold() const {
    return 0;
}
// Initialize the servant as a household staff suspect.
Servant::Servant(const string& n, const string& nat, bool c) : HouseHelp(n, "Servant", nat, c) {}
// Display the servant's profile.
void Servant::display() const 
{ 
    cout << characterName << " | Servant | " << nationality;
}
int Servant::interviewThreshold() const {
    return 0;
}
// Initialize the owner's teenage child with the sample age of 17.
Child::Child(const string& n, const string& nat, bool c, int childAge) : Suspect(n, "Child", nat, c), CloseRelations(n, "Child", nat, c), age(childAge) {}
// Display the child's age and panicked condition from the scenario.
void Child::display() const {
    cout << characterName << " | Owner's Child | Age: " << age << " | Panicked | " << nationality; 
}
// The owner's child requires 75 credibility for an interview.
int Child::interviewThreshold() const {
    return 75; 
}

// Class Begin: Cottage implementation.
/* Earlier raw-DMA approach retained for the template refactor:
   Location* oldLocations = new Location[7]; oldLocations[i] = room; delete[] oldLocations;
   The current cottage utilizes DynamicArray<Location> for its location cache.
*/
// Allocate the dynamic location cache used by the cottage.
Cottage::Cottage() : LocCache(new DynamicArray<Location>()) {}
// Deep-copy all locations into a separate cache.
Cottage::Cottage(const Cottage& other) : LocCache(new DynamicArray<Location>(*other.LocCache)) {}
// Assign a deep copy and release the old cache safely.
Cottage& Cottage::operator=(const Cottage& other) {
    if (this != &other) {
        DynamicArray<Location>* copy = new DynamicArray<Location>(*other.LocCache);
        delete LocCache;
        LocCache = copy; 
    } 
    return *this; 
}
// Delete the cache when the cottage is destroyed.
Cottage::~Cottage() {
    delete LocCache; 
}
// Add and retrieve locations through the generic collection.
void Cottage::addLocation(const Location& loc) {
    LocCache->add(loc);
}
Location& Cottage::getLocation(int index) { 
    return LocCache->at(index); 
}
const Location& Cottage::getLocation(int index) const { 
    return LocCache->at(index);
}
// Display all rooms and their search status.
void Cottage::displayLocations() const {
    for (int i = 0; i < LocCache->size(); i++) {
        cout << "[" << i + 1 << "] " << LocCache->at(i).locName << " -- " << (LocCache->at(i).locSearchFlag ? "SEARCHED" : "NOT SEARCHED") << "\n";
    }
}
int Cottage::getLocationCount() const {
    return LocCache->size(); 
}
void Cottage::clear() {
    LocCache->clear(); 
}

// Class Begin: Scrabble implementation.
/* Earlier raw-DMA version retained as requested by Module 8:
   Tile* rowOne = new Tile[7]; Tile* rowTwo = new Tile[8];
   delete[] rowOne; delete[] rowTwo;
   The active implementation utilizes DynamicArray<Tile> for both rows.
*/
// Start with empty rows until a culprit profile has been selected.
Scrabble::Scrabble() : wordOne(), wordTwo(), targetWordOne(""), targetWordTwo("") {}
// Deep-copy both board rows and target words.
Scrabble::Scrabble(const Scrabble& other) : wordOne(other.wordOne), wordTwo(other.wordTwo), targetWordOne(other.targetWordOne), targetWordTwo(other.targetWordTwo) {}
// Assign a deep copy of the other board.
Scrabble& Scrabble::operator=(const Scrabble& other) { if (this != &other) { wordOne = other.wordOne; wordTwo = other.wordTwo; targetWordOne = other.targetWordOne; targetWordTwo = other.targetWordTwo; } return *this; }
// Prepare seven slots for Word 1 and eight slots for Word 2.
void Scrabble::reset(const string& first, const string& second) {
    targetWordOne = first; targetWordTwo = second; wordOne.clear(); wordTwo.clear();
    for (int i = 0; i < (int)first.length(); i++) {
        wordOne.add(Tile());
    }
    for (int i = 0; i < (int)second.length(); i++) {
        wordTwo.add(Tile());
    }
}
// Place a clue only when its row and position are valid and empty.
void Scrabble::placeClue(const Clue& clue) {
    DynamicArray<Tile>* row = (clue.clueRow == Word1) ? &wordOne : &wordTwo;
    if (clue.cluePosition < 1 || clue.cluePosition > row->size()) {
        throw GameException("Clue position is invalid.");
    }
    int i = clue.cluePosition - 1;
    if (row->at(i).filled) {
        throw GameException("That Scrabble position is already filled.");
    }
    row->set(i, Tile(clue.clueLetter, true));
}
// Show both rows and identify completed words without revealing the answer.
void Scrabble::displayBoard() const {
    cout << "\n---------------- SCRABBLE BOARD ----------------\n";
    cout << "Word 1: ";
    for (int i = 0; i < wordOne.size(); i++) {
        cout << "[" << (wordOne.at(i).filled ? wordOne.at(i).tileLetter : ' ') << "] ";
    }
    if (isRowComplete(Word1)) {
        cout << " COMPLETE";
    }
    cout << "\nWord 2: "; 
    for (int i = 0; i < wordTwo.size(); i++) {
        cout << "[" << (wordTwo.at(i).filled ? wordTwo.at(i).tileLetter : ' ') << "] ";
    }
    if (isRowComplete(Word2)) {
        cout << " COMPLETE";
        cout << "\n-------------------------------------------------\n";
    }
}
// Check every slot in the selected row.
bool Scrabble::isRowComplete(WordRow row) const {
    const DynamicArray<Tile>* selected =
        (row == Word1) ? &wordOne : &wordTwo;

    if (selected->size() == 0) {
        return false;
    }

    for (int i = 0; i < selected->size(); i++) {
        if (!selected->at(i).filled) {
            return false;
        }
    }

    return true;
}
// Return the formed letters only after the row is complete.
string Scrabble::getFormedWord(WordRow row) const {
    if (!isRowComplete(row)) {
        throw GameException("The selected word row is incomplete.");
    }
    const DynamicArray<Tile>* selected = (row == Word1) ? &wordOne : &wordTwo;
    string result = ""; for (int i = 0; i < selected->size(); i++) result += selected->at(i).tileLetter;
    return result;
}
// Compare the entered word with the hidden profile word.
bool Scrabble::checkWord(WordRow row, const string& entered) const {
    string expected = (row == Word1) ? targetWordOne : targetWordTwo;

    if (entered.length() != expected.length()) {
        return false;
    }

    for (int i = 0; i < (int)expected.length(); i++) {
        if (toupper((unsigned char)entered[i]) !=
            toupper((unsigned char)expected[i])) {
            return false;
        }
    }

    return true;
}
// Stream insertion displays both rows for the required friend operator.
ostream& operator<<(ostream& out, const Scrabble& board) {
    out << "Word 1: "; 
    for (int i = 0; i < board.wordOne.size(); i++) {
        out << "[" << board.wordOne.at(i) << "] ";
    }
    out << "\nWord 2: ";
    for (int i = 0; i < board.wordTwo.size(); i++) {
        out << "[" << board.wordTwo.at(i) << "] "; 
        return out;
    }

}
// Stream extraction reads all positions for both rows.
istream& operator>>(istream& in, Scrabble& board) {
    char ch; for (int i = 0; i < board.wordOne.size(); i++) {
        in >> ch; 
        if (!in) {
            return in;
        }
        board.wordOne.set(i, Tile(ch, true));
    }
    for (int i = 0; i < board.wordTwo.size(); i++) {
        in >> ch; if (!in) return in; board.wordTwo.set(i, Tile(ch, true));
    } 
    return in;
}

// Class Begin: LeaderBoard implementation.
// Store the file path used for persistent game results.
LeaderBoard::LeaderBoard(const string& path) : filePath(path) {}
// Append a result and create the heading if the score file is new.
void LeaderBoard::addResult(const string& name, const string& result, int credibility, int turnsLeft, const string& culprit, const string& date) {
    ifstream check(filePath.c_str());
    bool exists = check.good(); 
    check.close();
    ofstream out(filePath.c_str(), ios::app);
    if (!out) {
        throw GameException("Cannot write to scoreBoard.txt.");
    }
    if (!exists) {
        out << "Detective|Result|Credibility|Turns_Left|Culprit|Date\n";
    }
    out << name << "|" << result << "|" << credibility << "|" << turnsLeft << "|" << culprit << "|" << date << "\n";
}
// Display every previous result without removing any saved record.
void LeaderBoard::display() const {
    ifstream in(filePath.c_str()); 
    if (!in) {
        cout << "No previous scores are available.\n";
        return;
    }
    string line;
    cout << "\nDETECTIVE | RESULT | CREDIBILITY | TURNS LEFT | CULPRIT | DATE\n";
    cout << "---------------------------------------------------------------\n";
    while (getline(in, line)) cout << line << "\n";
}

// Class Begin: GameEngine implementation.
// Create the only game engine and initialize the required game defaults.
GameEngine::GameEngine() : state(Menu), detective("Detective"), cottage(), scrabble(), locationRack(8), characterRack(9),
    scoreBoard(new LeaderBoard()), profileCount(0), culpritRole(""), wordOne(""), wordTwo(""), detectiveName(""),
    maxTurns(25), startingCredibility(100), wrongTurnPenalty(5), wrongWordPenalty(10), wordOneSolved(false), wordTwoSolved(false) {
    for (int i = 0; i < PEOPLE; i++) { 
        people[i] = 0;
        interviewed[i] = false;
    }
    for (int i = 0; i < LOCATIONS; i++) searched[i] = false;
    detective.setRacks(&locationRack, &characterRack);
    srand((unsigned int)time(0));
}
// Return the singleton object used by the driver.
GameEngine& GameEngine::getInstance() {
    static GameEngine engine; 
    return engine; 
}
// Release every dynamic character and the leaderboard service.
GameEngine::~GameEngine() {
    clearPeople();
    delete scoreBoard;
}
// Split a pipe-separated record into a fixed set of string fields.
int GameEngine::split(const string& line, string fields[], int limit) const {
    int count = 0;
    string part = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == '|') {
            if (count < limit) {
                fields[count++] = trim(part);
                part = "";
            }
        }
        else {
            part += line[i];
        }
    }
    if (count < limit) {
        fields[count++] = trim(part);
    }
    return count;
}
// Convert a numeric input without relying on STL conversion helpers.

int GameEngine::number(const string& value) const
{
    string s = trim(value);

    if (s.length() == 0)
    {
        throw GameException("Please enter a number.");
    }

    int sign = 1;
    int i = 0;
    int n = 0;

    if (s[0] == '-')
    {
        sign = -1;
        i = 1;
    }

    if (i == (int)s.length())
    {
        throw GameException("Invalid number.");
    }

    for (; i < (int)s.length(); i++)
    {
        if (s[i] < '0' || s[i] > '9')
        {
            throw GameException("Invalid number.");
        }

        n = n * 10 + s[i] - '0';
    }

    return n * sign;
}

// Convert text to uppercase for word checking.
string GameEngine::upper(const string& value) const {
    string s = value;

    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }

    return s;
}
// Select the correct letter column for the chosen culprit profile.
int GameEngine::profileColumn() const {
    if (culpritRole == "Cook") return 0;
    if (culpritRole == "Guard") return 1;
    if (culpritRole == "Servant") return 2;
    if (culpritRole == "Partner 1") return 3;
    if (culpritRole == "Partner 2") return 4;
    if (culpritRole == "PA") return 5;
    if (culpritRole == "Child") return 6;
    throw GameException("Unknown culprit role in clue.txt.");
}
// Create the current date in the score file's day-month-year format.
string GameEngine::dateToday() const {
    time_t now = time(0);
    tm t{};

    if (localtime_s(&t, &now) != 0)
        return "00-00-00";

    char d[9];

    d[0] = '0' + t.tm_mday / 10;
    d[1] = '0' + t.tm_mday % 10;
    d[2] = '-';

    int m = t.tm_mon + 1;
    d[3] = '0' + m / 10;
    d[4] = '0' + m % 10;
    d[5] = '-';

    int y = (t.tm_year + 1900) % 100;
    d[6] = '0' + y / 10;
    d[7] = '0' + y % 10;
    d[8] = '\0';

    return string(d);
}
// Read rule settings; defaults are restored if the file is missing or corrupt.
void GameEngine::loadRules() {
    maxTurns = 25; 
    startingCredibility = 100;
    wrongTurnPenalty = 5; 
    wrongWordPenalty = 10;
    ifstream in("rules.txt"); if (!in) {
        cout << "Rules file missing; defaults will be used.\n"; 
        return;
    }
    string line; bool valid = true;
    while (getline(in, line)) {
        size_t p = line.find('=');
        if (p == string::npos) {
            continue;
        }
        string key = trim(line.substr(0, p)), val = trim(line.substr(p + 1));
        try {
            if (key == "Max_Turns") maxTurns = number(val);
            else if (key == "Starting_Credibility") startingCredibility = number(val);
            else if (key == "Every_Wrong_Turn") { wrongTurnPenalty = number(val); if (wrongTurnPenalty < 0) wrongTurnPenalty = -wrongTurnPenalty; }
            else if (key == "Every_Wrong_Word") { wrongWordPenalty = number(val); if (wrongWordPenalty < 0) wrongWordPenalty = -wrongWordPenalty; }
        } catch (GameException&) { valid = false; }
    }
    if (!valid || maxTurns <= 0 || startingCredibility <= 0 || wrongTurnPenalty <= 0 || wrongWordPenalty <= 0) {
        maxTurns = 25; startingCredibility = 100; wrongTurnPenalty = 5; wrongWordPenalty = 10;
        cout << "Rules file corrupt; default rules will be used.\n";
    }
}
// Read the seven profiles and randomly select the culprit role and target words.
void GameEngine::loadProfiles() {
    ifstream in("clue.txt");
    if (!in) {
        throw GameException("clue.txt not found.");
    }
    string line, fields[3];
    getline(in, line); 
    profileCount = 0;
    while (getline(in, line) && profileCount < 7) {
        if (trim(line) == "") continue;
        if (split(line, fields, 3) != 3) throw GameException("Invalid row in clue.txt.");
        if (fields[1].length() != 7 || fields[2].length() != 8) throw GameException("Clue words must have 7 and 8 letters.");
        profiles[profileCount].role = fields[0]; profiles[profileCount].wordOne = upper(fields[1]); profiles[profileCount].wordTwo = upper(fields[2]); profileCount++;
    }
    if (profileCount != 7) {
        throw GameException("clue.txt must contain seven profiles.");
    }
    int selected = rand() % profileCount; culpritRole = profiles[selected].role;
    wordOne = profiles[selected].wordOne; wordTwo = profiles[selected].wordTwo; scrabble.reset(wordOne, wordTwo);
}
// Load seven location clues from the selected culprit column.
void GameEngine::loadLocations() {
    ifstream in("locations.txt");
    if (!in) {
        throw GameException("locations.txt not found.");
    }
    string line, fields[9]; 
    getline(in, line);
    int col = profileColumn(), count = 0;
    while (getline(in, line)) {
        if (trim(line) == "") continue;
        if (split(line, fields, 9) != 9) throw GameException("Invalid row in locations.txt.");
        int pos = number(fields[1]);
        if (pos < 1 || pos > 7 || fields[2 + col].length() != 1) throw GameException("Invalid location clue.");
        cottage.addLocation(Location(fields[0], fields[2 + col][0], pos, Word1, false)); 
        count++;
    }
    if (count != LOCATIONS) {
        throw GameException("locations.txt must contain seven locations.");
    }
}
// Create eight polymorphic character objects using the selected profile letters.
void GameEngine::loadPeople() {
    ifstream in("characters.txt");
    if (!in) {
        throw GameException("characters.txt not found.");
    }
    clearPeople();
    string line, fields[12];
    getline(in, line); int col = profileColumn(), count = 0;
    while (getline(in, line) && count < PEOPLE) {
        if (trim(line) == "") continue;
        if (split(line, fields, 12) != 12) throw GameException("Invalid row in characters.txt.");
        string name = fields[0], role = fields[1], nation = fields[2]; int pos = number(fields[3]);
        if (pos < 1 || pos > 8 || fields[4 + col].length() != 1) throw GameException("Invalid character clue.");
        bool isCulprit = (role == culpritRole);
        if (role == "Victim") people[count] = new Victim(name, nation);
        else if (role == "Cook") people[count] = new Cook(name, nation, isCulprit);
        else if (role == "Guard") people[count] = new Guard(name, nation, isCulprit);
        else if (role == "Servant") people[count] = new Servant(name, nation, isCulprit);
        else if (role == "Child") people[count] = new Child(name, nation, isCulprit, 17);
        else if (role == "Partner 1" || role == "Partner_1") people[count] = new Partner(name, "Partner 1", nation, isCulprit);
        else if (role == "Partner 2" || role == "Partner_2") people[count] = new Partner(name, "Partner 2", nation, isCulprit);
        else if (role == "PA") people[count] = new PA(name, nation, isCulprit);
        else throw GameException("Unknown role in characters.txt.");
        people[count]->setClue(fields[4 + col][0], pos, Word2); interviewed[count] = false; count++;
    }
    if (count != PEOPLE) throw GameException("characters.txt must contain eight people.");
}
// Delete all allocated character objects before a new load or program exit.
void GameEngine::clearPeople() { 
    for (int i = 0; i < PEOPLE; i++) { 
        delete people[i];
        people[i] = 0;
    } 
}
// Display the scenario and the team details stored in about.txt.
void GameEngine::showAbout() const {
    ifstream in("about.txt"); 
    if (!in) {
        throw GameException("about.txt not found.");
    }
    banner("ABOUT THE GAME");
    string line;
    while (getline(in, line)) {
        cout << line << "\n";
    }
}
// Display rules from the text file and the role-based interview thresholds.
void GameEngine::showRules() const {
    banner("GAME RULES");
    ifstream in("rules.txt");
    string line;
    if (!in) {
        cout << "Max turns: 25 | Starting credibility: 100 | Wrong turn: -5 | Wrong word: -10\n";
    }
    else while (getline(in, line)) {
        cout << line << "\n";
    }
    cout << "Victim: 80 | Partners: 50 | PA: 35 | Child: 75 | House help: no minimum\n";
    cout << "Viewing the Scrabble board does not use a turn.\n";
}
// Print the main menu using the MenuChoice enumeration.
void GameEngine::mainMenu() const {
    banner("MAIN MENU");
    cout << "[1] New Game\n[2] View Leader/Score Board\n[3] About\n[4] Rules\n[5] Exit\nChoice: ";
}
// Start a new investigation and initialize all objects and flags.
void GameEngine::newGame() {
    clearScreen();
    banner("NEW INVESTIGATION");
    cout << "Enter detective name (no spaces; use _ or .): "; 
    getline(cin, detectiveName);
    while (true) {
        bool ok = detectiveName.length() > 0;
        for (int i = 0; i < (int)detectiveName.length(); i++)  if (!(isalnum((unsigned char)detectiveName[i]) || detectiveName[i] == '_' || detectiveName[i] == '.')) ok = false;
        if (ok) break;
        cout << "Name cannot be empty or contain spaces. Try again: ";
        getline(cin, detectiveName);
    }
    clearPeople(); cottage.clear(); locationRack.clear(); characterRack.clear();
    for (int i = 0; i < LOCATIONS; i++) {
        searched[i] = false;
    }
    for (int i = 0; i < PEOPLE; i++) {
        interviewed[i] = false;
    }
    wordOneSolved = false;
    wordTwoSolved = false;
    state = Playing;
    loadRules(); loadProfiles(); loadLocations(); loadPeople();
    detective = Detective(detectiveName); detective.setRacks(&locationRack, &characterRack); detective.resetStats(startingCredibility);
    cout << "\nMaximum turns: " << maxTurns << " | Starting credibility: " << startingCredibility << "\n";
    cout << "Wrong action: -" << wrongTurnPenalty << " | Wrong word: -" << wrongWordPenalty << "\n";
    cout << "Win: accuse the correct culprit. Lose: credibility reaches zero or turns run out.\n";
    cout << "A culprit has been secretly selected. Your investigation begins!\n";
}
// Display the current score, clue racks, and board before each action.
void GameEngine::status() const {
    cout << "\nDetective: " << detectiveName << " | Credibility: " << detective.getCredibility()
         << " | Turns used: " << detective.getTurns() << " | Turns left: " << maxTurns - detective.getTurns() << "\n";
    cout << "Location rack: "; locationRack.display(); cout << "Character rack: "; characterRack.display(); scrabble.displayBoard();
}
// Visit a location and collect its letter once; repeat visits only show the clue.
void GameEngine::visitLocation() {
    cout << "\nLOCATION MENU\n"; cottage.displayLocations(); cout << "Select a location: ";
    string input; getline(cin, input); int choice = number(input);
    if (choice < 1 || choice > cottage.getLocationCount()) throw GameException("Choose a valid location number.");
    Location& loc = cottage.getLocation(choice - 1);
    if (loc.locSearchFlag) {
        cout << loc.locName << " was already searched. Show clue again? (Y/N): "; getline(cin, input);
        if (yes(input)) cout << "Letter " << loc.letterClueLoc << " at position " << loc.boardPosLoc << " of Word 1.\n";
        return;
    }
    cout << "Search " << loc.locName << "? (Y/N): "; getline(cin, input); if (!yes(input)) return;
    Clue clue(loc.letterClueLoc, loc.boardPosLoc, Word1); scrabble.placeClue(clue); detective.collectClue(clue); loc.locSearchFlag = true;
    cout << "Clue collected: " << clue.clueLetter << " at position " << clue.cluePosition << " of Word 1.\n";
}
// Interview a character after checking their credibility requirement.
void GameEngine::interviewPerson() {
    cout << "\nCHARACTER MENU\n";
    for (int i = 0; i < PEOPLE; i++) { cout << "[" << i + 1 << "] "; people[i]->display(); cout << " -- " << (interviewed[i] ? "INTERVIEWED" : "NOT INTERVIEWED") << "\n"; }
    cout << "Select a person: "; string input; getline(cin, input); int choice = number(input);
    if (choice < 1 || choice > PEOPLE) throw GameException("Choose a valid character number.");
    int index = choice - 1; Character* person = people[index];
    if (detective.getCredibility() < person->interviewThreshold()) throw GameException("Your credibility is too low to interview this person.");
    if (interviewed[index]) {
        cout << person->getName() << " was already interviewed. Show clue again? (Y/N): "; getline(cin, input);
        if (yes(input)) { Clue clue = person->getClue(); cout << "Letter " << clue.clueLetter << " at position " << clue.cluePosition << " of Word 2.\n"; }
        return;
    }
    cout << "Interview " << person->getName() << "? (Y/N): "; getline(cin, input); if (!yes(input)) return;
    Clue clue = person->getClue(); scrabble.placeClue(clue); detective.collectClue(clue); interviewed[index] = true;
    cout << "Interview complete. Letter " << clue.clueLetter << " collected at position " << clue.cluePosition << " of Word 2.\n";
}
// Accept a word only when the corresponding board row is completely filled.
void GameEngine::formWord() {
    cout << "\n[1] Word 1 (Locations)\n";
    cout << "[2] Word 2 (Characters)\n";
    cout << "Choose row: ";

    string input;
    getline(cin, input);

    int choice = number(input);

    if (choice != 1 && choice != 2) {
        throw GameException("Choose row 1 or row 2.");
    }

    WordRow row = (choice == 1) ? Word1 : Word2;

    if (choice == 1 && wordOneSolved) {
        cout << "Word 1 is already solved.\n";
        return;
    }

    if (choice == 2 && wordTwoSolved) {
        cout << "Word 2 is already solved.\n";
        return;
    }

    if (!scrabble.isRowComplete(row)) {
        throw GameException("Collect every letter in this row first.");
    }

    cout << "Enter the word shown on the board: ";
    getline(cin, input);

    input = upper(trim(input));

    if (scrabble.checkWord(row, input)) {
        if (choice == 1) {
            wordOneSolved = true;
        }
        else {
            wordTwoSolved = true;
        }

        cout << "Correct! Word " << choice << " is " << input << ".\n";
    }
    else {
        detective.reduceCredibility(wrongWordPenalty);
        cout << "Wrong word! -" << wrongWordPenalty
            << " credibility. Try again.\n";
    }

    if (wordOneSolved && wordTwoSolved) {
        Character* found = culprit();

        cout << "Both words solved: " << wordOne
            << " + " << wordTwo << "\n";

        if (found) {
            cout << "The clues point to "
                << found->getNationality() << " "
                << culpritRole << ".\n";
        }

        TileRack merged = locationRack + characterRack;
        cout << "Combined clue rack: ";
        merged.display();
    }
}
// Accuse one of the seven suspects after both hidden words are solved.
void GameEngine::accuse() {
    if (!wordOneSolved || !wordTwoSolved) throw GameException("Solve both words before making an accusation.");
    cout << "\nSUSPECTS\n"; int map[7], shown = 0;
    for (int i = 0; i < PEOPLE; i++) if (people[i]->getRole() != "Victim") { map[shown] = i; cout << "[" << shown + 1 << "] "; people[i]->display(); cout << "\n"; shown++; }
    cout << "Who is the culprit? "; string input; getline(cin, input); int choice = number(input);
    if (choice < 1 || choice > 7) throw GameException("Choose a suspect number from 1 to 7.");
    Character* selected = people[map[choice - 1]];
    if (selected->getIsCulprit()) { cout << "Correct accusation! " << selected->getName() << " is the culprit.\n"; finish(true); }
    else { cout << "Incorrect accusation. The investigation continues.\n"; wrongTurn(); }
}
// The game is lost when credibility reaches zero or the turn limit is used.
bool GameEngine::lost() const { return detective.getCredibility() <= 0 || detective.getTurns() >= maxTurns; }
// Find the selected culprit object without exposing it before the words are solved.
Character* GameEngine::culprit() const { for (int i = 0; i < PEOPLE; i++) if (people[i] && people[i]->getIsCulprit()) return people[i]; return 0; }
// Apply the standard penalty for an invalid move or wrong action.
void GameEngine::wrongTurn() { detective.reduceCredibility(wrongTurnPenalty); cout << "Wrong action penalty: -" << wrongTurnPenalty << " credibility.\n"; }
// Display the final result and append it to the persistent leaderboard.
void GameEngine::finish(bool won) {
    state = won ? Won : Lost; Character* found = culprit(); string culpritName = found ? found->getName() : "Unknown";
    cout << "\n============================================================\n" << (won ? "                         YOU WIN!\n" : "                         YOU LOSE!\n");
    cout << "Detective: " << detectiveName << "\nCredibility left: " << detective.getCredibility()
         << "\nTurns used: " << detective.getTurns() << "\nCulprit: " << culpritName << " (" << culpritRole << ")\n";
    cout << "============================================================\n";
    try { scoreBoard->addResult(detectiveName, won ? "WIN" : "LOSE", detective.getCredibility(), maxTurns - detective.getTurns(), culpritRole + " - " + culpritName, dateToday()); }
    catch (GameException& error) { cout << error.what() << "\n"; }
    cout << "Returning to the main menu...\n";
}
// Run the menu-driven game; viewing the board is the only free action.
void GameEngine::play() {
    while (state == Playing) {
        status(); cout << "\n================ GAME MENU ================\n[1] Visit a Location\n[2] Interview a Person\n[3] View Scrabble Board (free)\n[4] Form a Word\n[5] Accuse a Suspect\n[6] Quit\nChoice: ";
        string input; if (!getline(cin, input)) { state = Exit; break; }
        try {
            int choice = number(input);
            if (choice == 3) { scrabble.displayBoard(); continue; }
            detective.addTurn();
            if (choice == 1) visitLocation(); else if (choice == 2) interviewPerson(); else if (choice == 4) formWord();
            else if (choice == 5) accuse(); else if (choice == 6) finish(false);
            else throw GameException("Choose a game menu option from 1 to 6.");
        } catch (GameException& error) { cout << error.what() << "\n"; wrongTurn(); }
        if (state == Playing && lost()) finish(false);
    }
}
// Show the opening story and keep displaying the main menu until exit.
void GameEngine::run() {
    try { showAbout(); cout << "\nPress Enter to continue to the main menu..."; string pause; if (!getline(cin, pause)) { state = Exit; return; } clearScreen(); }
    catch (GameException& error) { cout << error.what() << "\n"; }
    while (state != Exit) {
        state = Menu; mainMenu(); string input; if (!getline(cin, input)) { state = Exit; break; }
        try {
            int choice = number(input);
            if (choice == NewGame) { newGame(); play(); }
            else if (choice == ViewLeaderBoard) scoreBoard->display();
            else if (choice == AboutGame) showAbout();
            else if (choice == GameRules) showRules();
            else if (choice == ExitGame) { state = Exit; cout << "Thank you for playing The Locker Heist.\n"; }
            else throw GameException("Choose a main menu option from 1 to 5.");
        } catch (GameException& error) { cout << error.what() << "\n"; }
        if (state != Exit) { cout << "\nPress Enter to return to the main menu..."; if (!getline(cin, input)) { state = Exit; break; } clearScreen(); }
    }
}
