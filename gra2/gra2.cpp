#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <memory>

using namespace std;

// 9. Operacje wejścia/wyjścia i obsługa wyjątków (Własny wyjątek)
class GameException : public exception {
private:
    string message;
public:
    GameException(const string& msg) : message(msg) {}
    const char* what() const noexcept override { return message.c_str(); }
};

// 7. Pojęcie interfejsu (Klasa czysto wirtualna)
class IGameRepository {
public:
    virtual void saveGame(const vector<char>& board, char turn) = 0;
    virtual bool loadGame(vector<char>& board, char& turn) = 0;
    virtual ~IGameRepository() {} // 5. Wirtualny destruktor
};

// 12. Przykładowe wzorce programistyczne (Repository)
// 3. Dziedziczenie i hierarchia klas
class FileGameRepository : public IGameRepository {
private:
    string filename;
public:
    FileGameRepository(string fname) : filename(fname) {}

    // 8. Strumienie i pliki
    void saveGame(const vector<char>& board, char turn) override {
        ofstream file(filename);
        if (!file.is_open()) {
            throw GameException("Nie udalo sie otworzyc pliku do zapisu!");
        }
        file << turn << "\n";
        for (char cell : board) {
            file << (cell == ' ' ? '_' : cell) << " ";
        }
        file.close();
        cout << "[System] Stan gry zostal zapisany.\n";
    }

    bool loadGame(vector<char>& board, char& turn) override {
        ifstream file(filename);
        if (!file.is_open()) return false;

        file >> turn;
        for (int i = 0; i < 9; ++i) {
            char val;
            file >> val;
            board[i] = (val == '_' ? ' ' : val);
        }
        file.close();
        cout << "[System] Stan gry zostal wczytany.\n";
        return true;
    }
};

// 1. Deklaracja i definicja klasy głównej gry
class TicTacToeGraphicGame {
public:
    // 4. Klasy zagnieżdżone (wewnętrzne) - Odpowiada za RYSOWANIE w oknie graficznym SFML
    class BoardGraphicViewer {
    private:
        sf::Font font;
        sf::Text text;
    public:
        BoardGraphicViewer() {
            if (!font.loadFromFile("C:\\Windows\\Fonts\\arial.ttf")) {
                font.loadFromFile("arial.ttf");
            }
            text.setFont(font);
            text.setCharacterSize(60);
        }

        // 10. Typy generyczne funkcji i klas (Szablon rysujący obramowanie)
        template <typename T>
        void drawBoundaries(sf::RenderWindow& window, T color) {
            sf::RectangleShape line(sf::Vector2f(600.0f, 5.0f));
            line.setFillColor(color);

            // Linie poziome
            line.setPosition(0.0f, 200.0f); window.draw(line);
            line.setPosition(0.0f, 400.0f); window.draw(line);

            // Linie pionowe
            line.setSize(sf::Vector2f(5.0f, 600.0f));
            line.setPosition(200.0f, 0.0f); window.draw(line);
            line.setPosition(400.0f, 0.0f); window.draw(line);
        }

        // 11. Kolekcje (Wyświetlanie zawartości vectora na ekranie)
        void drawBoard(sf::RenderWindow& window, const vector<char>& board) {
            for (int i = 0; i < 9; ++i) {
                if (board[i] != ' ') {
                    text.setString(string(1, board[i]));

                    if (board[i] == 'X') text.setFillColor(sf::Color::Red);
                    else text.setFillColor(sf::Color::Cyan);

                    float x = static_cast<float>((i % 3) * 200 + 80);
                    float y = static_cast<float>((i / 3) * 200 + 50);
                    text.setPosition(x, y);
                    window.draw(text);
                }
            }
        }
    };

private:
    sf::RenderWindow window;
    vector<char> board;
    char currentTurn;
    shared_ptr<IGameRepository> repo; // 12. IoC
    BoardGraphicViewer viewer;
    bool gameActive;
    string statusMessage;

    static void printConsoleLog() {
        cout << "=== GRA URUCHOMIONA W OKNIE GRAFICZNYM SFML ===" << "\n";
        cout << "Sterowanie: Klikaj myszka na pola planszy.\n";
        cout << "Klawisz [S] - Zapisz gre | Klawisz [L] - Wczytaj gre\n";
    }

public:
    TicTacToeGraphicGame(shared_ptr<IGameRepository> repository)
        : window(sf::VideoMode(600, 650), "Kolko i Krzyzyk - Projekt na 5"),
        board(9, ' '), currentTurn('X'), repo(repository), gameActive(true) {

        printConsoleLog();
        statusMessage = "Ruch gracza: X. [S] Zapis, [L] Wczytaj";
    }

    bool checkWin() {
        const int wins[8][3] = {
            {0,1,2}, {3,4,5}, {6,7,8},
            {0,3,6}, {1,4,7}, {2,5,8},
            {0,4,8}, {2,4,6}
        };
        for (int i = 0; i < 8; i++) {
            if (board[wins[i][0]] != ' ' &&
                board[wins[i][0]] == board[wins[i][1]] &&
                board[wins[i][0]] == board[wins[i][2]]) {
                return true;
            }
        }
        return false;
    }

    void handleMouseClick(int mouseX, int mouseY) {
        if (!gameActive || mouseY > 600) return;

        int col = mouseX / 200;
        int row = mouseY / 200;
        int index = row * 3 + col;

        // 9. Obsługa wyjątków
        try {
            if (index < 0 || index > 8) {
                throw GameException("Klikniecie poza zakresem planszy!");
            }
            if (board[index] != ' ') {
                throw GameException("To pole jest juz zajete!");
            }

            board[index] = currentTurn;

            if (checkWin()) {
                statusMessage = "WYGRAL GRACZ: " + string(1, currentTurn) + "!";
                gameActive = false;
                return;
            }

            bool full = true;
            for (char c : board) {
                if (c == ' ') full = false;
            }

            if (full) {
                statusMessage = "REMIS! Brak wolnych pol.";
                gameActive = false;
                return;
            }

            currentTurn = (currentTurn == 'X') ? 'O' : 'X';
            statusMessage = "Ruch gracza: " + string(1, currentTurn) + ". [S] Zapis, [L] Wczytaj";

        }
        catch (const GameException& e) {
            cout << "[Blad gry]: " << e.what() << "\n";
        }
    }

    void run() {
        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed)
                    window.close();

                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    handleMouseClick(event.mouseButton.x, event.mouseButton.y);
                }

                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::S) {
                        if (repo) repo->saveGame(board, currentTurn);
                    }
                    if (event.key.code == sf::Keyboard::L) {
                        if (repo && repo->loadGame(board, currentTurn)) {
                            gameActive = true;
                            statusMessage = "Wczytano! Ruch gracza: " + string(1, currentTurn);
                        }
                    }
                }
            }

            window.clear(sf::Color::Black);
            viewer.drawBoundaries(window, sf::Color::White);
            viewer.drawBoard(window, board);

            // Dolny pasek statusu
            sf::Font f;
            if (f.loadFromFile("C:\\Windows\\Fonts\\arial.ttf")) {
                sf::Text statusText(statusMessage, f, 24);
                statusText.setFillColor(sf::Color::Yellow);
                statusText.setPosition(20.0f, 610.0f);
                window.draw(statusText);
            }

            window.display();
        }
    }
};

int main() {
    // 12. IoC - Wstrzykiwanie repozytorium
    shared_ptr<IGameRepository> fileRepo = make_shared<FileGameRepository>("savesfgml.txt");

    TicTacToeGraphicGame game(fileRepo);
    game.run();

    return 0;
}
