#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include "API.h"

using namespace std;

// ==========================================
// PHẦN 1: CẤU HÌNH CƠ BẢN & TRẠNG THÁI
// ==========================================

const int dx[4] = {0, 1, 0, -1};
const int dy[4] = {1, 0, -1, 0};

struct State {
    int x, y, orient;
};

bool walls[16][16][4] = {false};
int flood[16][16]; 

// BẢN VÁ LỖI: Thêm mảng đánh dấu các ô đã đi qua
bool visited[16][16] = {false}; 

const int MAZE_SIZE = 16;
queue<pair<int, int>> updateQueue;

enum Phase { SEARCH_IN, SEARCH_OUT, SPEED_RUN };
Phase currentPhase = SEARCH_IN;

// ==========================================
// PHẦN 2: QUẢN LÝ BẢN ĐỒ
// ==========================================

bool isCurrentGoal(int x, int y, Phase phase) {
    if (phase == SEARCH_IN || phase == SPEED_RUN) {
        return (x == 7 && y == 7) || (x == 7 && y == 8) || 
               (x == 8 && y == 7) || (x == 8 && y == 8);
    } else {
        return (x == 0 && y == 0);
    }
}

void initWalls() {
    for (int i = 0; i < MAZE_SIZE; i++) {
        for (int j = 0; j < MAZE_SIZE; j++) {
             if (i == 0) walls[i][j][3] = true;
             if (i == MAZE_SIZE - 1) walls[i][j][1] = true;
             if (j == 0) walls[i][j][2] = true;
             if (j == MAZE_SIZE - 1) walls[i][j][0] = true;
        }
    }
}

void updateWalls(State s) {
    if (API::wallLeft()) {
        int wallDir = (s.orient + 3) % 4;
        if (!walls[s.x][s.y][wallDir]) {
            walls[s.x][s.y][wallDir] = true;
            updateQueue.push({s.x, s.y});
            int nx = s.x + dx[wallDir];
            int ny = s.y + dy[wallDir];
            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                walls[nx][ny][(wallDir + 2) % 4] = true;
                updateQueue.push({nx, ny});
            }
            API::setWall(s.x, s.y, (wallDir == 0 ? 'n' : (wallDir == 1 ? 'e' : (wallDir == 2 ? 's' : 'w'))));
        }
    }
    if (API::wallRight()) {
        int wallDir = (s.orient + 1) % 4;
        if (!walls[s.x][s.y][wallDir]) { 
            walls[s.x][s.y][wallDir] = true;
            updateQueue.push({s.x, s.y}); 
            int nx = s.x + dx[wallDir];
            int ny = s.y + dy[wallDir];
            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                walls[nx][ny][(wallDir + 2) % 4] = true;
                updateQueue.push({nx, ny}); 
            }
            API::setWall(s.x, s.y, (wallDir == 0 ? 'n' : (wallDir == 1 ? 'e' : (wallDir == 2 ? 's' : 'w'))));
        }
    }
    if (API::wallFront()) {
        int wallDir = s.orient;
        if (!walls[s.x][s.y][wallDir]) { 
            walls[s.x][s.y][wallDir] = true;
            updateQueue.push({s.x, s.y}); 
            int nx = s.x + dx[wallDir];
            int ny = s.y + dy[wallDir];
            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                walls[nx][ny][(wallDir + 2) % 4] = true;
                updateQueue.push({nx, ny}); 
            }
            API::setWall(s.x, s.y, (wallDir == 0 ? 'n' : (wallDir == 1 ? 'e' : (wallDir == 2 ? 's' : 'w'))));
        }
    }
}

// ==========================================
// PHẦN 3: THUẬT TOÁN ĐIỀU HƯỚNG DÒNG CHẢY
// ==========================================

void recalculateFloodFill(Phase phase) {
    for(int x=0; x<MAZE_SIZE; x++)
        for(int y=0; y<MAZE_SIZE; y++)
            flood[x][y] = -1;

    queue<pair<int, int>> q;

    if (phase == SEARCH_IN || phase == SPEED_RUN) {
        vector<pair<int,int>> goals = {{7,7}, {7,8}, {8,7}, {8,8}};
        for (auto p : goals) {
            flood[p.first][p.second] = 0;
            q.push(p);
        }
    } else if (phase == SEARCH_OUT) {
        flood[0][0] = 0;
        q.push({0, 0});
    }

    while (!q.empty()) {
        pair<int, int> curr = q.front();
        q.pop();
        int cx = curr.first;
        int cy = curr.second;
        int dist = flood[cx][cy];

        for (int i = 0; i < 4; i++) {
            if (walls[cx][cy][i]) continue;
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                // BẢN VÁ LỖI: Tránh đi vào vùng chưa khám phá khi đang Speed Run
                if (phase == SPEED_RUN && !visited[nx][ny]) continue;

                if (flood[nx][ny] == -1) {
                    flood[nx][ny] = dist + 1;
                    q.push({nx, ny});
                }
            }
        }
    }
}

void modifiedFloodFill(Phase phase) {
    while (!updateQueue.empty()) {
        pair<int, int> curr = updateQueue.front();
        updateQueue.pop();
        int cx = curr.first;
        int cy = curr.second;

        if (isCurrentGoal(cx, cy, phase)) continue;

        int minNeighbor = 9999; 
        for (int i = 0; i < 4; i++) {
            if (!walls[cx][cy][i]) { 
                int nx = cx + dx[i];
                int ny = cy + dy[i];
                if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                    // Nếu đang Speed Run, bỏ qua các ô chưa khám phá
                    if (phase == SPEED_RUN && !visited[nx][ny]) continue;

                    if (flood[nx][ny] != -1 && flood[nx][ny] < minNeighbor) {
                        minNeighbor = flood[nx][ny];
                    }
                }
            }
        }

        if (flood[cx][cy] != minNeighbor + 1 && minNeighbor != 9999) {
            flood[cx][cy] = minNeighbor + 1; 
            for (int i = 0; i < 4; i++) {
                if (!walls[cx][cy][i]) {
                    int nx = cx + dx[i];
                    int ny = cy + dy[i];
                    if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                        if (phase == SPEED_RUN && !visited[nx][ny]) continue;
                        updateQueue.push({nx, ny});
                    }
                }
            }
        }
    }
    
    for(int x=0; x<MAZE_SIZE; x++) {
        for(int y=0; y<MAZE_SIZE; y++) {
             if (flood[x][y] != -1)
                 API::setText(x, y, to_string(flood[x][y]));
        }
    }
}

void drawFastestPath() {
    API::log("Dang ve duong dua Speed Run an toan...");
    int cx = 0, cy = 0; 

    for (int step = 0; step < 256; step++) {
        API::setColor(cx, cy, 'y'); 
        
        if (isCurrentGoal(cx, cy, SPEED_RUN)) break;

        int bestDir = -1;
        int minVal = 9999;

        for (int i = 0; i < 4; i++) {
            if (walls[cx][cy][i]) continue;
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                if (flood[nx][ny] != -1 && flood[nx][ny] < minVal) {
                    minVal = flood[nx][ny];
                    bestDir = i;
                }
            }
        }
        
        if (bestDir != -1) {
            cx += dx[bestDir];
            cy += dy[bestDir];
        } else {
            break; // Không tìm được đường
        }
    }
}

// ==========================================
// PHẦN 4: VÒNG LẶP CHÍNH CỦA ROBOT
// ==========================================

int main() {
    API::log("Khoi dong chien binh Micromouse...");
    initWalls();
    
    currentPhase = SEARCH_IN;
    recalculateFloodFill(currentPhase);
    
    State mouse = {0, 0, 0}; 
    visited[0][0] = true; // BẢN VÁ LỖI: Đánh dấu điểm xuất phát đã được đi qua
    
    while (true) {
        if (currentPhase != SPEED_RUN) {
            updateWalls(mouse);
        }
        
        modifiedFloodFill(currentPhase);

        // KIỂM TRA CHUYỂN GIAI ĐOẠN
        if (currentPhase == SEARCH_IN && isCurrentGoal(mouse.x, mouse.y, SEARCH_IN)) {
            API::log("=> Da tim thay Tam! Bat dau quay ve...");
            currentPhase = SEARCH_OUT;
            recalculateFloodFill(currentPhase);
            while(!updateQueue.empty()) updateQueue.pop(); 
        } 
        else if (currentPhase == SEARCH_OUT && isCurrentGoal(mouse.x, mouse.y, SEARCH_OUT)) {
            API::log("=> Da ve nha an toan! Chuan bi but toc SPEED RUN!");
            currentPhase = SPEED_RUN;
            recalculateFloodFill(currentPhase);
            while(!updateQueue.empty()) updateQueue.pop();
            
            API::clearAllColor(); 
            drawFastestPath();    
        }
        else if (currentPhase == SPEED_RUN && isCurrentGoal(mouse.x, mouse.y, SPEED_RUN)) {
            API::log("=> CHAMPION! HOAN THANH SPEED RUN!");
            API::setColor(mouse.x, mouse.y, 'g');
            break; 
        }

        // QUYẾT ĐỊNH ĐƯỜNG ĐI
        int bestDir = -1;
        int minVal = 9999;

        vector<int> dirsToCheck = {mouse.orient, (mouse.orient + 1)%4, (mouse.orient + 3)%4, (mouse.orient + 2)%4};

        for (int dir : dirsToCheck) {
            if (walls[mouse.x][mouse.y][dir]) continue;

            int nx = mouse.x + dx[dir];
            int ny = mouse.y + dy[dir];

            if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE) {
                // CHỈ CHỌN ĐƯỜNG MÀ NƯỚC ĐÃ CHẢY TỚI ĐƯỢC
                if (flood[nx][ny] != -1 && flood[nx][ny] < minVal) {
                    minVal = flood[nx][ny];
                    bestDir = dir;
                }
            }
        }

        // DI CHUYỂN
        if (bestDir != -1) {
            if (bestDir == mouse.orient) {
                API::moveForward();
            } else if (bestDir == (mouse.orient + 1) % 4) {
                API::turnRight();
                mouse.orient = (mouse.orient + 1) % 4;
                API::moveForward();
            } else if (bestDir == (mouse.orient + 3) % 4) { 
                API::turnLeft();
                mouse.orient = (mouse.orient + 3) % 4;
                API::moveForward();
            } else { 
                API::turnRight();
                API::turnRight();
                mouse.orient = (mouse.orient + 2) % 4;
                API::moveForward();
            }

            // BẢN VÁ LỖI: Cập nhật tọa độ và đánh dấu đã đi qua
            mouse.x += dx[mouse.orient];
            mouse.y += dy[mouse.orient];
            visited[mouse.x][mouse.y] = true; 
            
            if (currentPhase == SEARCH_IN) API::setColor(mouse.x, mouse.y, 'b'); 
            if (currentPhase == SEARCH_OUT) API::setColor(mouse.x, mouse.y, 'o'); 
            if (currentPhase == SPEED_RUN) API::setColor(mouse.x, mouse.y, 'c'); 

        } else {
            API::log("Loi: Robot bi ket hoac khong tim duoc duong an toan!");
            break;
        }
    }
}