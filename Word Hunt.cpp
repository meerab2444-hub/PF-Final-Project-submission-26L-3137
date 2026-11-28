#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

using namespace std;
using namespace sf;

// ===================== CONSTANTS =====================
const int SIZE = 8;        // grid is 8 x 8
const int CELL = 60;       // size of each cell in pixels
const int OFFSET_X = 380;  // gap from the left edge to the grid
const int OFFSET_Y = 60;   // gap from the top edge to the grid

const int NUM_WORDS = 5;   // total words to find
const int MAX_SELECT = 8;  // max letters selectable at once

// ===================== MEMBER 1 FUNCTIONS (GRID GENERATION) =====================

void clearGrid(char grid[SIZE][SIZE]) {
    for (int row = 0; row < SIZE; row++) {
        for (int col = 0; col < SIZE; col++) {
            grid[row][col] = '-';
        }
    }
}

bool canPlaceWord(char grid[SIZE][SIZE], string word, int row, int col, int direction) {
    for (int j = 0; j < word.length(); j++) {
        int currrow = row, currcol = col;
        if (direction == 0) {
            currcol = col + j; // Horizontal
        }
        else {
            currrow = row + j; // Vertical
        }

        if (currrow < 0 || currrow >= SIZE || currcol < 0 || currcol >= SIZE) {
            return false;
        }
        if (grid[currrow][currcol] != '-' && grid[currrow][currcol] != word[j]) {
            return false;
        }
    }
    return true;
}

void placeWord(char grid[SIZE][SIZE], string word, int row, int col, int direction) {
    for (int j = 0; j < word.length(); j++) {
        int currrow = row, currcol = col;
        if (direction == 0) {
            currcol = col + j;
        }
        else {
            currrow = row + j;
        }
        grid[currrow][currcol] = word[j];
    }
}

bool placeWords(char grid[SIZE][SIZE], string words[], int count) {
    for (int k = 0; k < count; k++) {
        bool added = false;
        int attempts = 0;
        while (!added && attempts < 100) {
            int currow = rand() % SIZE;
            int currcol = rand() % SIZE;
            int direction = rand() % 2;

            if (canPlaceWord(grid, words[k], currow, currcol, direction)) {
                placeWord(grid, words[k], currow, currcol, direction);
                added = true;
            }
            else {
                attempts++;
            }
        }
        if (!added) {
            return false;
        }
    }
    return true;
}

void fillRandomLetters(char grid[SIZE][SIZE]) {
    for (int row = 0; row < SIZE; row++) {
        for (int col = 0; col < SIZE; col++) {
            if (grid[row][col] == '-') {
                int num = rand() % 26;
                char letter = 'A' + num;
                grid[row][col] = letter;
            }
        }
    }
}

// ===================== MEMBER 3 FUNCTIONS (FILE & GAME LOGIC) =====================

bool readWords(string words[], int count) {
    ifstream file("words.txt");
    if (!file) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        getline(file, words[i]);
    }
    file.close();
    return true;
}

bool selectCell(int selRow[], int selCol[], int selCount, int row, int col) {
    if (selCount == MAX_SELECT) {
        return false;
    }
    for (int i = 0; i < selCount; i++) {
        if (selRow[i] == row && selCol[i] == col) {
            return false;
        }
    }
    selRow[selCount] = row;
    selCol[selCount] = col;
    return true;
}

string buildSelectedWord(char grid[SIZE][SIZE], int selRow[], int selCol[], int selCount) {
    string word = "";
    for (int i = 0; i < selCount; i++) {
        word += grid[selRow[i]][selCol[i]];
    }
    return word;
}

int checkWord(string guess, string words[], bool found[], int count) {
    for (int i = 0; i < count; i++) {
        if (guess == words[i] && found[i] == false) {
            return i;
        }
    }
    return -1;
}

void markCellsFound(bool cellFound[SIZE][SIZE], int selRow[], int selCol[], int selCount) {
    for (int i = 0; i < selCount; i++) {
        cellFound[selRow[i]][selCol[i]] = true;
    }
}

bool isGameWon(bool found[], int count) {
    for (int i = 0; i < count; i++) {
        if (found[i] == false) {
            return false;
        }
    }
    return true;
}

int loadBestScore() {
    ifstream bestS("best_score.txt");
    if (!bestS) {
        return 0;
    }
    int best;
    bestS >> best;
    bestS.close();
    return best;
}

void saveBestScore(int score) {
    ofstream bestS("best_score.txt");
    bestS << score;
    bestS.close();
}

// ===================== MAIN (MEMBER 2 UI & INTEGRATION) =====================

int main() {
    srand(time(0));
    cout << "Let's start WORD HUNTING!" << endl;

    // 1. Load words from file (Member 3)
    string words[NUM_WORDS];
    if (!readWords(words, NUM_WORDS)) {
        cout << "words.txt can't be opened." << endl;
        return 1;
    }

    // 2. Generate grid and place words (Member 1)
    char grid[SIZE][SIZE];
    bool success = false;
    int fullAttempts = 0;

    while (!success && fullAttempts < 100) {
        clearGrid(grid);
        if (placeWords(grid, words, NUM_WORDS)) {
            success = true;
        }
        fullAttempts++;
    }

    if (!success) {
        cout << "Failed to place all words on the grid after maximum attempts." << endl;
        return 1;
    }
    fillRandomLetters(grid);

    // 3. Setup SFML Window and Font (Member 2)
    RenderWindow window(VideoMode({ 900, 600 }), "Word Hunt", Style::Titlebar | Style::Close);

    Font font;
    if (!font.openFromFile("arial.ttf")) {
        cout << "Could not load arial.ttf" << endl;
        return 1;
    }

    Texture bgTexture;
    if (!bgTexture.loadFromFile("background11.jpg")) {
        cout << "Could not load background11.jpg" << endl;
        return 1;
    }
    Sprite background(bgTexture);
    background.setScale({ 900.f / bgTexture.getSize().x, 600.f / bgTexture.getSize().y });

    // Game State Variables
    bool selected[SIZE][SIZE] = {};
    bool found[NUM_WORDS] = {};
    bool cellFound[SIZE][SIZE] = {};
    int selRow[MAX_SELECT];
    int selCol[MAX_SELECT];
    int selCount = 0;
    int score = 0;
    int bestScore = loadBestScore();

    // 4. Main Game Loop
    while (window.isOpen()) {

        // ------------- INPUT --------------------
        while (const optional ev = window.pollEvent()) {
            if (ev->is<Event::Closed>()) {
                window.close();
                break;
            }

            if (const auto* key = ev->getIf<Event::KeyPressed>()) {
                if (key->code == Keyboard::Key::Escape) {
                    window.close();
                    break;
                }
                else if (key->code == Keyboard::Key::Enter) {
                    string guess = buildSelectedWord(grid, selRow, selCol, selCount);
                    int index = checkWord(guess, words, found, NUM_WORDS);

                    if (index != -1) {
                        found[index] = true;
                        markCellsFound(cellFound, selRow, selCol, selCount);
                        score++;
                        cout << "Found: " << guess << endl;

                        if (isGameWon(found, NUM_WORDS)) {
                            cout << "You Win!" << endl;
                            if (score > bestScore) {
                                bestScore = score;
                                saveBestScore(bestScore);
                            }
                        }
                    }
                    else {
                        cout << "Not a word: " << guess << endl;
                    }

                    // Clear current selection
                    for (int k = 0; k < selCount; k++) {
                        selected[selRow[k]][selCol[k]] = false;
                    }
                    selCount = 0;
                }
            }

            if (const auto* mouse = ev->getIf<Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    int x = mouse->position.x;
                    int y = mouse->position.y;

                    if (x >= OFFSET_X && y >= OFFSET_Y) {
                        int col = (x - OFFSET_X) / CELL;
                        int row = (y - OFFSET_Y) / CELL;

                        if (row < SIZE && col < SIZE) {
                            if (selectCell(selRow, selCol, selCount, row, col)) {
                                selected[row][col] = true;
                                selCount++;
                            }
                        }
                    }
                }
            }
        }

        // ------------- RENDER --------------------
        window.clear(Color::White);
        window.draw(background);

        RectangleShape overlay({ 900.f, 600.f });
        overlay.setFillColor(Color(0, 0, 0, 60));   // last number = transparency (0-255)
        window.draw(overlay);

        // Draw Grid
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                RectangleShape cell({ CELL - 2.f, CELL - 2.f });
                cell.setPosition({ float(OFFSET_X + j * CELL), float(OFFSET_Y + i * CELL) });

                if (cellFound[i][j]) {
                    cell.setFillColor({ 214, 98, 130, 235 }); // light green
                }
                else if (selected[i][j]) {
                    cell.setFillColor({ 240, 150, 80, 235 }); // yellow
                }
                else {
                    cell.setFillColor({ 30, 22, 35, 190 }); // light grey
                }
                window.draw(cell);

                // Draw Letter
                Text letter(font);
                letter.setString(string(1, grid[i][j]));
                letter.setCharacterSize(28);
                letter.setFillColor(Color(255, 235, 220));

                FloatRect b = letter.getLocalBounds();
                letter.setOrigin({ b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f });
                letter.setPosition({ float(OFFSET_X + j * CELL + CELL / 2), float(OFFSET_Y + i * CELL + CELL / 2) });
                window.draw(letter);
            }
        }

        // word panel

        RectangleShape wordPanel({ 300.f, 300.f });
        wordPanel.setPosition({ 30.f, 50.f });
        wordPanel.setFillColor(Color(20, 15, 25, 190));
        wordPanel.setOutlineThickness(2.f);
        wordPanel.setOutlineColor(Color(255, 190, 150));
        window.draw(wordPanel);

        // Draw Heading
        Text heading(font);
        heading.setString("Find these words:");
        heading.setCharacterSize(26);
        heading.setFillColor(Color(255, 200, 130));
        heading.setPosition({ 40.f, 60.f });
        window.draw(heading);

        // Draw Word List
        for (int w = 0; w < NUM_WORDS; w++) {
            Text wordText(font);
            wordText.setString(words[w]);
            wordText.setCharacterSize(20);
            wordText.setPosition({ 40.f, 110.f + w * 50.f });

            if (found[w]) {
                wordText.setFillColor(Color(190, 130, 120));
                wordText.setStyle(Text::StrikeThrough);
            }
            else {
                wordText.setFillColor(Color(255, 228, 210));
            }
            window.draw(wordText);
        }

        // -------score box--------------

        RectangleShape scorebox({ 280, 50 });
        scorebox.setPosition({ 40, 380 });
        scorebox.setOutlineThickness(2.f);
        scorebox.setFillColor(Color(35, 25, 40, 210));
        scorebox.setOutlineColor(Color(255, 190, 140)); // light grey

        window.draw(scorebox);

        // Draw scoretext
        Text scoretext(font);
        scoretext.setString("Score: " + to_string(score));
        scoretext.setCharacterSize(24);
        scoretext.setFillColor(Color(255, 215, 170));
        FloatRect sb = scoretext.getLocalBounds();
        scoretext.setOrigin({ sb.position.x + sb.size.x / 2.f, sb.position.y + sb.size.y / 2.f });
        scoretext.setPosition({ 180.f, 405.f });
        window.draw(scoretext);

        //  -----------best score------------

        RectangleShape bestscorebox({ 280, 50 });
        bestscorebox.setPosition({ 40, 445 });
        bestscorebox.setOutlineThickness(2.f);
        bestscorebox.setFillColor(Color(35, 25, 40, 210));
        bestscorebox.setOutlineColor(Color(235, 130, 160)); // light grey

        window.draw(bestscorebox);

        // Draw bestscore text
        Text bestscoretext(font);
        bestscoretext.setString("Best Score: " + to_string(bestScore));
        bestscoretext.setCharacterSize(24);
        bestscoretext.setFillColor(Color(255, 190, 205));
        FloatRect bb = bestscoretext.getLocalBounds();
        bestscoretext.setOrigin({ bb.position.x + bb.size.x / 2.f, bb.position.y + bb.size.y / 2.f });
        bestscoretext.setPosition({ 180.f, 470.f });
        window.draw(bestscoretext);

        // -------------you win---------------

        if (isGameWon(found, NUM_WORDS)) {
            RectangleShape youwin({ 280, 50 });
            youwin.setPosition({ 40, 510 });
            youwin.setOutlineThickness(2.f);
            youwin.setFillColor(Color(60, 35, 45, 230));
            youwin.setOutlineColor(Color(255, 215, 100));// light grey

            window.draw(youwin);

            // Draw you win text
            Text youwintext(font);
            youwintext.setString("You Win !!");
            youwintext.setCharacterSize(30);
            youwintext.setFillColor(Color(255, 220, 120));
            FloatRect wb = youwintext.getLocalBounds();
            youwintext.setOrigin({ wb.position.x + wb.size.x / 2.f, wb.position.y + wb.size.y / 2.f });
            youwintext.setPosition({ 180.f, 535.f });
            window.draw(youwintext);




        }

        window.display();
    }

    return 0;
}
