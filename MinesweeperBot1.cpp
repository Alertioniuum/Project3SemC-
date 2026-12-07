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
    int getRows() const { return rows; }
    int getCols() const { return cols; }
    int getTotalMines() const { return totalMines; }
};

class Solver {
private:
    bool isValid(int r, int c, int rows, int cols) {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

public:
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

                if ((int)hiddenNeighbors.size() + flagsCount == number) {
                    return {hiddenNeighbors[0].first, hiddenNeighbors[0].second, true};
                }

                if (flagsCount == number) {
                    return {hiddenNeighbors[0].first, hiddenNeighbors[0].second, false};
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

int main() {
    SetConsoleOutputCP(CP_UTF8);

    Minesweeper game(9, 9, 10);
    Solver bot;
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

    return 0;
}