#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <queue>
#include <iomanip>
#include <windows.h>

using namespace std;
const int EXPLODED = -3;
const int HIDDEN = -2;
const int FLAG = -1;
const int MINE = -1;

struct Move {
    int r, c;
    bool isFlag;
};

struct Constraint {
    vector<pair<int, int>> cells;
    int mines;
};

class Minesweeper {
private:
    int rows, cols, totalMines;
    vector<vector<int>> board;
    vector<vector<int>> visible;
    bool firstMove = true;
    bool gameOver = false;
    bool win = false;
    int openedCount = 0;

    bool isValid(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    void generateBoard(int safeR, int safeC) {
        vector<pair<int, int>> candidates;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (abs(r - safeR) <= 1 && abs(c - safeC) <= 1) continue;
                candidates.push_back({r, c});
            }
        }

        random_device rd;
        mt19937 g(rd());
        shuffle(candidates.begin(), candidates.end(), g);

        for (int i = 0; i < totalMines && i < (int)candidates.size(); ++i) {
            board[candidates[i].first][candidates[i].second] = MINE;
        }

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (board[r][c] == MINE) continue;
                int minesAround = 0;
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        int nr = r + dr, nc = c + dc;
                        if (isValid(nr, nc) && board[nr][nc] == MINE) {
                            minesAround++;
                        }
                    }
                }
                board[r][c] = minesAround;
            }
        }
    }

    void revealEmpty(int startR, int startC) {
        queue<pair<int, int>> q;
        q.push({startR, startC});
        visible[startR][startC] = board[startR][startC];
        openedCount++;

        while (!q.empty()) {
            auto [r, c] = q.front();
            q.pop();

            if (board[r][c] != 0) continue;

            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    int nr = r + dr, nc = c + dc;
                    if (isValid(nr, nc) && visible[nr][nc] == HIDDEN) {
                        visible[nr][nc] = board[nr][nc];
                        openedCount++;
                        if (board[nr][nc] == 0) {
                            q.push({nr, nc});
                        }
                    }
                }
            }
        }
    }

public:
    Minesweeper(int r, int c, int mines) : rows(r), cols(c), totalMines(mines) {
        board.assign(rows, vector<int>(cols, 0));
        visible.assign(rows, vector<int>(cols, HIDDEN));
    }

    void open(int r, int c) {
        if (gameOver || !isValid(r, c) || visible[r][c] != HIDDEN) return;

        if (firstMove) {
            generateBoard(r, c);
            firstMove = false;
        }

        if (board[r][c] == MINE) {
            visible[r][c] = EXPLODED;
            gameOver = true;
            win = false;
            return;
        }

        revealEmpty(r, c);

        if (openedCount == rows * cols - totalMines) {
            gameOver = true;
            win = true;
        }
    }

    void toggleFlag(int r, int c) {
        if (gameOver || !isValid(r, c)) return;
        if (visible[r][c] == HIDDEN) visible[r][c] = FLAG;
        else if (visible[r][c] == FLAG) visible[r][c] = HIDDEN;
    }

    void printVisible(bool revealAll = false) const {
        cout << "   ";
        for (int c = 0; c < cols; ++c) cout << setw(2) << c << " ";
        cout << "\n";
        for (int r = 0; r < rows; ++r) {
            cout << setw(2) << r << " ";
            for (int c = 0; c < cols; ++c) {
                if (visible[r][c] == EXPLODED) {
                    cout << " B ";
                } else if (revealAll && board[r][c] == MINE && visible[r][c] != FLAG) {
                    cout << " * ";
                } else if (visible[r][c] == HIDDEN) {
                    cout << " . ";
                } else if (visible[r][c] == FLAG) {
                    cout << " F ";
                } else if (visible[r][c] == 0) {
                    cout << "   ";
                } else {
                    cout << " " << visible[r][c] << " ";
                }
            }
            cout << "\n";
        }
        cout << "-------------------------------\n";
    }

    const vector<vector<int>>& getVisibleBoard() const { return visible; }
    bool isGameOver() const { return gameOver; }
    bool isWin() const { return win; }
    int getTotalMines() const { return totalMines; }
};

class Solver {
private:
    bool enableLevel2;

    bool isValid(int r, int c, int rows, int cols) {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    bool containsCell(const vector<pair<int, int>>& list, pair<int, int> target) {
        return find(list.begin(), list.end(), target) != list.end();
    }

public:
    Solver(bool useLvl2 = true) : enableLevel2(useLvl2) {}

    Move makeMove(const vector<vector<int>>& field, int totalMines) {
        int rows = field.size();
        int cols = field[0].size();

        bool isEmpty = true;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                if (field[r][c] != HIDDEN) isEmpty = false;

        if (isEmpty) {
            return {rows / 2, cols / 2, false};
        }

        vector<Constraint> constraints;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (field[r][c] <= 0) continue;

                int number = field[r][c];
                vector<pair<int, int>> hiddenNeighbors;
                int flagsCount = 0;

                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr == 0 && dc == 0) continue;
                        int nr = r + dr, nc = c + dc;
                        if (!isValid(nr, nc, rows, cols)) continue;

                        if (field[nr][nc] == HIDDEN) {
                            hiddenNeighbors.push_back({nr, nc});
                        } else if (field[nr][nc] == FLAG) {
                            flagsCount++;
                        }
                    }
                }

                if (hiddenNeighbors.empty()) continue;

                int remainingMines = number - flagsCount;
                if ((int)hiddenNeighbors.size() == remainingMines) {
                    return {hiddenNeighbors[0].first, hiddenNeighbors[0].second, true};
                }
                if (remainingMines == 0) {
                    return {hiddenNeighbors[0].first, hiddenNeighbors[0].second, false};
                }

                constraints.push_back({hiddenNeighbors, remainingMines});
            }
        }
        if (enableLevel2) {
            for (size_t i = 0; i < constraints.size(); ++i) {
                for (size_t j = 0; j < constraints.size(); ++j) {
                    if (i == j) continue;

                    const auto& A = constraints[i];
                    const auto& B = constraints[j];

                    if (A.cells.size() >= B.cells.size()) continue;

                    bool isSubset = true;
                    for (const auto& cell : A.cells) {
                        if (!containsCell(B.cells, cell)) {
                            isSubset = false;
                            break;
                        }
                    }

                    if (isSubset) {
                        vector<pair<int, int>> diff;
                        for (const auto& cell : B.cells) {
                            if (!containsCell(A.cells, cell)) {
                                diff.push_back(cell);
                            }
                        }

                        int diffMines = B.mines - A.mines;

                        if (diffMines == 0 && !diff.empty()) {
                            return {diff[0].first, diff[0].second, false};
                        }
                        if (diffMines == (int)diff.size() && !diff.empty()) {
                            return {diff[0].first, diff[0].second, true};
                        }
                    }
                }
            }
        }

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (field[r][c] == HIDDEN) {
                    return {r, c, false};
                }
            }
        }

        return {0, 0, false};
    }
};

double runBenchmark(int rows, int cols, int mines, bool useLevel2, int gamesCount = 1000) {
    int wins = 0;
    for (int i = 0; i < gamesCount; ++i) {
        Minesweeper game(rows, cols, mines);
        Solver bot(useLevel2);

        while (!game.isGameOver()) {
            Move m = bot.makeMove(game.getVisibleBoard(), game.getTotalMines());
            if (m.isFlag) game.toggleFlag(m.r, m.c);
else game.open(m.r, m.c);
}
if (game.isWin()) wins++;
}
return (wins * 100.0) / gamesCount;
}
void runVisualGame() {
Minesweeper game(9, 9, 10);
Solver bot(true);
int step = 1;
while (!game.isGameOver()) {
game.printVisible();
Move m = bot.makeMove(game.getVisibleBoard(), game.getTotalMines());
cout << "Ход #" << step++ << ": ";
if (m.isFlag) {
cout << "Ставлю ФЛАГ на (" << m.r << ", " << m.c << ")\n";
game.toggleFlag(m.r, m.c);
} else {
cout << "ОТКРЫВАЮ клетку (" << m.r << ", " << m.c << ")\n";
game.open(m.r, m.c);
}
}
game.printVisible(!game.isWin());
if (game.isWin()) {
cout << "ПОБЕДА! Все безопасные клетки открыты.\n";
} else {
cout << "ПОРАЖЕНИЕ! Взрыв на клетке 'B' (остальные мины отмечены '*').\n";
}
}
int main() {
SetConsoleOutputCP(CP_UTF8);
cout << "Выберите режим работы:\n";
cout << "1 - Наглядная одиночная игра (Новичок 9x9)\n";
cout << "2 - Тест статистики (1000 игр: сравнение Уровня 1 и Уровня 2)\n";
cout << "Ваш выбор: ";
int choice;
cin >> choice;
cout << "\n";
if (choice == 1) {
runVisualGame();
} else if (choice == 2) {
int games = 1000;
cout << "Запуск симуляции (" << games << " игр на каждый режим)...\n\n";
cout << fixed << setprecision(1);
cout << "1. НОВИЧОК (9x9, 10 мин):\n";
cout << "   Уровень 1 (базовый):      " << runBenchmark(9, 9, 10, false, games) << "% побед\n";
cout << "   Уровень 2 (пересечения):  " << runBenchmark(9, 9, 10, true, games) << "% побед\n\n";
cout << "2. ЛЮБИТЕЛЬ (16x16, 40 мин):\n";
cout << "   Уровень 1 (базовый):      " << runBenchmark(16, 16, 40, false, games) << "% побед\n";
cout << "   Уровень 2 (пересечения):  " << runBenchmark(16, 16, 40, true, games) << "% побед\n\n";
cout << "3. ПРОФЕССИОНАЛ (16x30, 99 мин):\n";
cout << "   Уровень 1 (базовый):      " << runBenchmark(16, 30, 99, false, games) << "% побед\n";
cout << "   Уровень 2 (пересечения):  " << runBenchmark(16, 30, 99, true, games) << "% побед\n";
} else {
cout << "Неверный выбор.\n";
}
return 0;
}