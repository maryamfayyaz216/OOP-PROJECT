# THE LOCKER HEIST

**A console-based detective mystery game developed using Object-Oriented Programming (OOP) in C++.**

---

## 1. Project Overview

The Locker Heist is a detective game in which a wealthy business owner's locker is robbed during a party at the owner's cottage. The locker is hidden behind a bookshelf in the Study Room and contains valuable documents and assets. Eight people were present at the cottage, and one of the seven suspects is responsible for the robbery.

The owner's Personal Assistant hires the player as a private detective. The detective must investigate the cottage, collect clues from locations and people, solve two hidden words, identify the culprit's role and nationality, and accuse the correct suspect before running out of turns or credibility.

## 2. Main Objectives

The player's mission is to:

1. Search the seven locations in the cottage and collect seven letter clues for **Word 1**.
2. Interview the eight people, including the victim, and collect eight letter clues for **Word 2**.
3. Store collected clues in the appropriate clue racks and place them at their assigned positions on the Scrabble board.
4. Form both hidden words by entering the letters in their correct order.
5. Use the revealed nationality and role to identify the culprit.
6. Accuse the correct suspect before the investigation ends.

## 3. Main Features

- Menu-driven console interface.
- Seven searchable locations and eight interviewable characters.
- Two hidden words represented on a Scrabble-style board.
- Location Rack and Character Rack for collected clue letters.
- Random selection of one of the seven investigation profiles for a new game.
- Credibility and turn management.
- Interview eligibility rules based on character type.
- Correct and incorrect word validation.
- Suspect accusation and win/loss results.
- Leader/Score Board file to store completed game results.
- Custom exception handling for invalid actions and file errors.

## 4. Game Rules

The default values in `rules.txt` are:

| Rule | Value |
|---|---:|
| Maximum turns | 25 |
| Starting credibility | 100 |
| Penalty for a wrong action | 5 credibility points |
| Penalty for a wrong word | 10 credibility points |

**Win condition:** Accuse the correct culprit.

**Lose conditions:** Credibility reaches zero, the maximum number of turns is exhausted, or the player chooses to quit the investigation.

Viewing the Scrabble board is a free action and does not consume a turn.

### Interview credibility requirements

| Character type | Minimum credibility |
|---|---:|
| Victim | 80 |
| Business partners | 50 |
| Personal Assistant (PA) | 35 |
| Owner's child | 75 |
| Cook, Guard, Servant | No minimum |

## 5. How the Clue System Works

The project uses pre-defined clue data stored in text files. When a new investigation starts, the game randomly selects one profile from `clue.txt`. The selected profile determines the target words and which clue-letter columns are loaded from `locations.txt` and `characters.txt`.

- **Word 1 — Locations:** Search each of the seven rooms. Each room provides one letter and its position in Word 1.
- **Word 2 — Characters:** Interview each of the eight people. Each person provides one letter and its position in Word 2.
- **Location Rack:** Stores the letters collected from rooms, together with their board positions.
- **Character Rack:** Stores the letters collected from interviews, together with their board positions.
- **Scrabble Board:** Displays the collected letters in their assigned positions. A row is marked `COMPLETE` when all of its positions have letters. The player must still use **Form a Word** to submit and solve that row.

The letters are not newly invented each time a room is searched. They are loaded from the data files for the selected investigation profile. A new game may select a different profile, so its target words and clue letters may change. The same profile can also be selected again.

## 6. How to Play

### Main Menu

| Option | Action |
|---|---|
| 1 | Start a New Game |
| 2 | View the Leader/Score Board |
| 3 | Read About the Game |
| 4 | Read the Rules |
| 5 | Exit |

When starting a new game, enter a detective name without spaces. Use `_` or `.` if you need to separate words in a name.

### Game Menu

| Option | Action |
|---|---|
| 1 | Visit a Location |
| 2 | Interview a Person |
| 3 | View the Scrabble Board (free action) |
| 4 | Form a Word |
| 5 | Accuse a Suspect — available after both words are solved |
| 6 | Quit the investigation |

### Recommended investigation sequence

1. Start a new game and enter the detective's name.
2. Visit the locations and collect the seven letters for Word 1.
3. Select **Form a Word**, choose Word 1, and enter the word displayed by the board.
4. Interview the eight people and collect the letters for Word 2. Check the credibility requirement before interviewing each person.
5. Select **Form a Word**, choose Word 2, and enter the word displayed by the board.
6. After both words are accepted, use the nationality and role clue to identify the matching suspect.
7. Select **Accuse a Suspect** and enter that suspect's number.

## 7. Project Files

The project uses the following source and data files:

| File | Purpose |
|---|---|
| `main.cpp` | Program entry point; starts the `GameEngine` and handles final exceptions. |
| `heist.h` | Structures, enumerations, class declarations, and the `DynamicArray<T>` template. |
| `heist.cpp` | Class implementations, file loading, clue handling, menus, game logic, and result saving. |
| `about.txt` | Game story and project information displayed in the About section. |
| `rules.txt` | Turn limit, starting credibility, penalties, and win/loss conditions. |
| `clue.txt` | Seven possible culprit roles and their two target words. |
| `locations.txt` | Seven room names, Word 1 positions, and profile-specific location letters. |
| `characters.txt` | Eight character records, their roles and nationalities, Word 2 positions, and profile-specific letters. |
| `scoreBoard.txt` or the configured leaderboard file | Stores completed game results. The filename and folder must match the path configured in `heist.h`. |
| `Project5.vcxproj` | Visual Studio C++ project configuration. |

Keep the text data files in the program's working directory so the game can read them when it starts. The leaderboard file must also be writable at the path configured in `heist.h`.

## 8. How to Build and Run (Visual Studio)

**Requirements:** Windows and Visual Studio with the C++ desktop development tools installed. The supplied Visual Studio project is configured for the C++20 language standard.

1. Make sure `main.cpp`, `heist.cpp`, and `heist.h` are present in the project and included in the Visual Studio project.
2. Keep `about.txt`, `rules.txt`, `clue.txt`, and `characters.txt` in the project folder. Keep `locations.txt` there as well.
3. Open `Project5.vcxproj` in Visual Studio.
4. In **Project Properties**, select **Configuration Properties → Debugging** and set **Working Directory** to:

   ```text
   $(ProjectDir)
   ```

5. Under **Configuration Properties → C/C++ → Language**, ensure the C++ language standard is set to **ISO C++20** if required by your project configuration.
6. Select **Build → Rebuild Solution**.
7. Run the project using **Debug → Start Without Debugging** or press `Ctrl + F5`.

If Visual Studio reports that a source file cannot be found, check the file paths listed in the project and add the local `main.cpp`, `heist.cpp`, and `heist.h` files to the project.

## 9. Object-Oriented Programming Concepts Used

The project demonstrates the following OOP and C++ concepts:

- Three-file project structure (`main.cpp`, `heist.h`, and `heist.cpp`).
- Structures and enumerations.
- Class hierarchy and inheritance, including single, multilevel, and multiple inheritance.
- Abstract base class and pure virtual functions.
- Runtime polymorphism through virtual functions and base-class pointers.
- Virtual inheritance to handle the shared `Suspect` base in the PA inheritance structure.
- Dynamic memory allocation and deallocation.
- Deep copying and copy assignment for dynamic data.
- Templates through the generic `DynamicArray<T>` class.
- Class relationships, including composition, aggregation-style ownership, and association.
- Operator overloading, including comparison, addition, and stream insertion/extraction operators.
- Friend functions and friend class access.
- Singleton design pattern through `GameEngine`.
- File input/output for game data and the leaderboard.
- Custom exception handling using `GameException`.

## 10. Team Members and Work Distribution

### Dawood Khalid (25F-3060)

- **Module 2:** Game Initialization
- **Module 4:** Game Boards (DMA)
- **Module 5:** Clue System
- **Module 8:** Templates
- **Module 12:** Singleton Game Engine
- **Module 14:** Completion Conditions

### Maryam (25F-3099)

- **Module 1:** Setup 3-file Structure, Struct & Enum
- **Module 3:** Character Hierarchy
- **Module 6:** File I/O, and Leader/Score Board
- **Module 7:** Exception Handling
- **Module 9:** Abstract Character and Polymorphism
- **Module 10:** Class Relationships
- **Module 11:** Operator Overloading and Concept of Friend
- **Module 13:** User Interface (UI) and Menus

## 11. Troubleshooting

- **A data file is not found:** Confirm that the `.txt` files are in the working directory and that Visual Studio's Working Directory is set to `$(ProjectDir)`.
- **The leaderboard cannot be written:** Confirm that the leaderboard path in `heist.h` matches the location of the writable file/folder. Create the required folder if the configured path includes one.
- **Character Rack remains empty:** Check that `Detective::collectClue()` adds Word 2 clues to `characterRack` after the null-pointer check.
- **A word row says `COMPLETE` but accusation is rejected:** `COMPLETE` only means all letter positions are filled. Use **Form a Word** for Word 1 and Word 2 and make sure the game prints a successful confirmation for each word before accusing a suspect.
- **A wrong word is accepted:** Check that `Scrabble::checkWord()` compares every character before returning `true`.

---

**Project:** The Locker Heist  
**Team:** Dawood Khalid (25F-3060) and Maryam (25F-3099)
