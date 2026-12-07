#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <queue>
#include <iomanip>
#include <map>
#include <set>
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
                if (visible[r][c] == EXPLODED) cout << " B ";
                else if (revealAll && board[r][c] == MINE && visible[r][c] != FLAG) cout << " * ";
                else if (visible[r][c] == HIDDEN) cout << " . ";
                else if (visible[r][c] == FLAG) cout << " F ";
                else if (visible[r][c] == 0) cout << "   ";
                else cout << " " << visible[r][c] << " ";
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
    int solverLevel;
    bool isValid(int r, int c, int rows, int cols) {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    bool containsCell(const vector<pair<int, int>>& list, pair<int, int> target) {
        return find(list.begin(), list.end(), target) != list.end();
    }
    void backtrack(
        int idx,
        const vector<pair<int, int>>& cells,
        const vector<vector<int>>& cellToConstraints,
        vector<int>& reqMines,
        vector<int>& remUnassigned,
        vector<int>& currentAssign,
        vector<long long>& mineCounts,
        long long& totalSolutions,
        int minesPlacedSoFar,
        int maxMinesAllowed
    ) {
        if (minesPlacedSoFar > maxMinesAllowed) return;
        if (totalSolutions > 50000) return;

        if (idx == (int)cells.size()) {
            totalSolutions++;
            for (int i = 0; i < (int)cells.size(); ++i) {
                if (currentAssign[i] == 1) mineCounts[i]++;
            }
            return;
        }

        for (int val = 0; val <= 1; ++val) {
            if (minesPlacedSoFar + val > maxMinesAllowed) continue;

            bool possible = true;
            for (int cIdx : cellToConstraints[idx]) {
                int newReq = reqMines[cIdx] - val;
                int newRem = remUnassigned[cIdx] - 1;
                if (newReq < 0 || newReq > newRem) {
                    possible = false;
                    break;
                }
            }

            if (possible) {
                currentAssign[idx] = val;
                for (int cIdx : cellToConstraints[idx]) {
                    reqMines[cIdx] -= val;
                    remUnassigned[cIdx] -= 1;
                }

                backtrack(idx + 1, cells, cellToConstraints, reqMines, remUnassigned,
                          currentAssign, mineCounts, totalSolutions, minesPlacedSoFar + val, maxMinesAllowed);

                for (int cIdx : cellToConstraints[idx]) {
                    reqMines[cIdx] += val;
                    remUnassigned[cIdx] += 1;
                }
            }
        }
    }

public:
    Solver(int level = 3) : solverLevel(level) {}

    Move makeMove(const vector<vector<int>>& field, int totalMines) {
        int rows = field.size();
        int cols = field[0].size();

        bool isEmpty = true;
        int totalFlags = 0;
        int totalHidden = 0;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (field[r][c] != HIDDEN) isEmpty = false;
                if (field[r][c] == FLAG) totalFlags++;
                if (field[r][c] == HIDDEN) totalHidden++;
            }
        }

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

        if (solverLevel >= 2) {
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
        if (solverLevel >= 3 && !constraints.empty()) {
            vector<pair<int, int>> frontierCells;
            map<pair<int, int>, int> cellToId;

            for (const auto& con : constraints) {
                for (const auto& cell : con.cells) {
                    if (cellToId.find(cell) == cellToId.end()) {
                        cellToId[cell] = frontierCells.size();
                        frontierCells.push_back(cell);
                    }
                }
            }

            int nFrontier = frontierCells.size();
            vector<vector<int>> adj(nFrontier);
            for (const auto& con : constraints) {
                for (size_t i = 0; i < con.cells.size(); ++i) {
                    for (size_t j = i + 1; j < con.cells.size(); ++j) {
                        int u = cellToId[con.cells[i]];
                        int v = cellToId[con.cells[j]];
                        adj[u].push_back(v);
                        adj[v].push_back(u);
                    }
                }
            }

            vector<bool> visited(nFrontier, false);
            double bestProb = 2.0;
            pair<int, int> bestCell = {-1, -1};
            double expectedFrontierMines = 0.0;
            int remTotalMines = max(0, totalMines - totalFlags);

            for (int i = 0; i < nFrontier; ++i) {
                if (visited[i]) continue;

                vector<int> compIds;
                queue<int> q;
                q.push(i);
                visited[i] = true;
                while (!q.empty()) {
                    int u = q.front();
                    q.pop();
                    compIds.push_back(u);
                    for (int v : adj[u]) {
                        if (!visited[v]) {
                            visited[v] = true;
                            q.push(v);
                        }
                    }
                }

                vector<pair<int, int>> compCells;
                map<pair<int, int>, int> localId;
                for (int id : compIds) {
                    localId[frontierCells[id]] = compCells.size();
                    compCells.push_back(frontierCells[id]);
                }

                vector<int> reqMines;
                vector<int> remUnassigned;
                vector<vector<int>> cellToCons(compCells.size());

                for (const auto& con : constraints) {
                    if (localId.count(con.cells[0])) {
                        int cIdx = reqMines.size();
                        reqMines.push_back(con.mines);
                        remUnassigned.push_back(con.cells.size());
                        for (const auto& cell : con.cells) {
                            cellToCons[localId[cell]].push_back(cIdx);
                        }
                    }
                }

                vector<int> currentAssign(compCells.size(), 0);
                vector<long long> mineCounts(compCells.size(), 0);
                long long totalSolutions = 0;

                backtrack(0, compCells, cellToCons, reqMines, remUnassigned,
                          currentAssign, mineCounts, totalSolutions, 0, remTotalMines);

                if (totalSolutions > 0) {
                    for (size_t k = 0; k < compCells.size(); ++k) {
                        if (mineCounts[k] == totalSolutions) {
                            return {compCells[k].first, compCells[k].second, true};
                        }
                        if (mineCounts[k] == 0) {
                            return {compCells[k].first, compCells[k].second, false};
                        }

                        double prob = (double)mineCounts[k] / totalSolutions;
                        expectedFrontierMines += prob;
                        if (prob < bestProb) {
                            bestProb = prob;
                            bestCell = compCells[k];
                        }
                    }
                }
            }

            int nonFrontierHidden = totalHidden - nFrontier;
            if (nonFrontierHidden > 0) {
                double remUnassignedMines = max(0.0, remTotalMines - expectedFrontierMines);
                double nonFrontierProb = remUnassignedMines / nonFrontierHidden;

                if (nonFrontierProb < bestProb) {
                    vector<pair<int, int>> corners = {{0, 0}, {0, cols - 1}, {rows - 1, 0}, {rows - 1, cols - 1}};
                    for (auto [cr, cc] : corners) {
                        if (field[cr][cc] == HIDDEN && !cellToId.count({cr, cc})) {
                            return {cr, cc, false};
                        }
                    }
                    for (int r = 0; r < rows; ++r) {
                        for (int c = 0; c < cols; ++c) {
                            if (field[r][c] == HIDDEN && !cellToId.count({r, c})) {
                                return {r, c, false};
                            }
                        }
                    }
                }
            }

            if (bestCell.first != -1) {
                return {bestCell.first, bestCell.second, false};
            }
        }

        // Запасной вариант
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
double runBenchmark(int rows, int cols, int mines, int level, int gamesCount = 1000) {
    int wins = 0;
    for (int i = 0; i < gamesCount; ++i) {
        Minesweeper game(rows, cols, mines);
        Solver bot(level);

        while (!game.isGameOver()) {
            Move m = bot.makeMove(game.getVisibleBoard(), game.getTotalMines());
            if (m.isFlag) game.toggleFlag(m.r, m.c);
            else game.open(m.r, m.c);
        }

        if (game.isWin()) wins++;
    }
    return (wins * 100.0) / gamesCount;
}
void runVisualGame(int rows, int cols, int mines) {
    Minesweeper game(rows, cols, mines);
    Solver bot(3);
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

    cout << "=== РЕШАТЕЛЬ САПЁРА (УРОВЕНЬ 3) ===\n";
    cout << "Выберите режим работы:\n";
    cout << "1 - Наглядная одиночная игра (Новичок 9x9, Уровень 3)\n";
    cout << "2 - Наглядная одиночная игра (Любитель 16x16, Уровень 3)\n";
    cout << "3 - Тест статистики (1000 игр: сравнение Уровней 1, 2 и 3)\n";
    cout << "Ваш выбор: ";

    int choice;
    cin >> choice;
    cout << "\n";

    if (choice == 1) {
        runVisualGame(9, 9, 10);
    } else if (choice == 2) {
        runVisualGame(16, 16, 40);
    } else if (choice == 3) {
        int games = 1000;
        cout << "Запуск симуляции (" << games << " игр на каждый уровень)...\n\n";
        cout << fixed << setprecision(1);

        cout << "1. НОВИЧОК (9x9, 10 мин):\n";
        cout << "   Уровень 1 (базовый):              " << runBenchmark(9, 9, 10, 1, games) << "% побед\n";
        cout << "   Уровень 2 (пересечения):          " << runBenchmark(9, 9, 10, 2, games) << "% побед\n";
        cout << "   Уровень 3 (перебор + вероятность):   " << runBenchmark(9, 9, 10, 3, games) << "% побед\n\n";

        cout << "2. ЛЮБИТЕЛЬ (16x16, 40 мин):\n";
        cout << "   Уровень 1 (базовый):              " << runBenchmark(16, 16, 40, 1, games) << "% побед\n";
        cout << "   Уровень 2 (пересечения):          " << runBenchmark(16, 16, 40, 2, games) << "% побед\n";
        cout << "   Уровень 3 (перебор + вероятность):   " << runBenchmark(16, 16, 40, 3, games) << "% побед\n\n";

        cout << "3. ПРОФЕССИОНАЛ (16x30, 99 мин):\n";
        cout << "   Уровень 1 (базовый):              " << runBenchmark(16, 30, 99, 1, games) << "% побед\n";
        cout << "   Уровень 2 (пересечения):          " << runBenchmark(16, 30, 99, 2, games) << "% побед\n";
        cout << "   Уровень 3 (перебор + вероятнсть):   " << runBenchmark(16, 30, 99, 3, games) << "% побед\n";
    } else {
        cout << "Неверный выбор.\n";
    }

    return 0;
}