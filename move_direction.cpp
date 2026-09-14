#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;


enum Direction {
    NORTH,
    EAST,
    SOUTH,
    WEST
};

struct Position {
    int x;
    int y;
};

class Robot {
private:
    int x;
    int y;
    int battery;
    Direction direction;
    vector<vector<char>> map;

public: // Constructor
    Robot(vector<vector<char>> world){
        map = world;

        x = 2;
        y = 3;
        battery = 100;
        direction = NORTH;
    }
    // Get the position in front of the robot
    void getFrontPosition(int& newX, int& newY) {

        newX = x;
        newY = y;

        if (direction == NORTH)
            newY--;

        else if (direction == EAST)
            newX++;

        else if (direction == SOUTH)
            newY++;

        else if (direction == WEST)
            newX--;
    }

    bool isValidPosition(int newX, int newY) {

        if (map.empty() || map[0].empty())
            return false;

        if (newY < 0 ||
            newY >= static_cast<int>(map.size()) ||
            newX < 0 ||
            newX >= static_cast<int>(map[0].size()))
            return false;

        return map[newY][newX] != '#';
    }

    // Env control
    bool isPathClear() {

        int newX;
        int newY;

        getFrontPosition(newX, newY);

        if (!isValidPosition(newX, newY)) {

            cout << "Obstacle or boundary detected!" << endl;
            return false;
        }

        return true;
    }

    // Move forward
    void moveForward() {

        if (battery <= 0) {
            cout << "Battery is empty!" << endl;
            return;
        }

        if (!isPathClear()) {
            cout << "Robot cannot move." << endl;
            return;
        }

        int newX;
        int newY;

        getFrontPosition(newX, newY);

        x = newX;
        y = newY;

        battery--;

        cout << "Robot moved forward." << endl;
    }

    // Move back
    void moveBackward() {

        if (battery <= 0) {
            cout << "Battery is empty!" << endl;
            return;
        }

        Direction originalDirection = direction;

        // temporary
        direction = static_cast<Direction>((direction + 2) % 4);

        if (isPathClear()) {

            int newX;
            int newY;

            getFrontPosition(newX, newY);

            x = newX;
            y = newY;

            battery--;

            cout << "Robot moved backward." << endl;
        }
        else {
            cout << "Robot cannot move backward." << endl;
        }

        // restore original direction
        direction = originalDirection;
    }

    // Turn Right
    void turnRight(){
        direction = static_cast<Direction>((direction + 1) % 4);
        
        cout << "Robot turned right." << endl;
    }

    // Turn Left
    void turnLeft(){
        direction = static_cast<Direction>((direction + 3) % 4);

        cout << "Robot turned left." << endl;
    }

    string getDirectionName() {

        if (direction == NORTH)
            return "NORTH";
        else if (direction == EAST)
            return "EAST";
        else if (direction == SOUTH)
            return "SOUTH";
        else
            return "WEST";
    }

    void showStatus(){
        cout << "\n -- Robot Status --" << endl;
        cout << "Position:(" << x << "," << y << ")" << endl;
        cout << "Direction:" << getDirectionName() << endl;
        cout << "Battery:" << battery << "%" << endl;

    }

    void showMap(){
        cout << "\nMap" << endl;

        for (size_t row = 0; row < map.size(); row++){
            for(size_t col = 0; col < map[row].size(); col++){
                if(static_cast<int>(row) == y && static_cast<int>(col) == x)
                    cout << "R";
                else
                    cout << map[row][col];
            }

            cout << endl;
        }
    }

        void scanEnvironment() {

           cout << "\n-- Environment Scan --" << endl;

           Direction originalDirection = direction;

           int frontX;
           int frontY;
           getFrontPosition(frontX, frontY);
           cout << "Front: "
               << (isValidPosition(frontX, frontY) ? "CLEAR" : "OBSTACLE")
               << endl;

           direction = static_cast<Direction>((originalDirection + 1) % 4);
           int rightX;
           int rightY;
           getFrontPosition(rightX, rightY);
           cout << "Right: "
               << (isValidPosition(rightX, rightY) ? "CLEAR" : "OBSTACLE")
               << endl;

           direction = static_cast<Direction>((originalDirection + 3) % 4);
           int leftX;
           int leftY;
           getFrontPosition(leftX, leftY);
           cout << "Left: "
               << (isValidPosition(leftX, leftY) ? "CLEAR" : "OBSTACLE")
               << endl;

           direction = static_cast<Direction>((originalDirection + 2) % 4);
           int backX;
           int backY;
           getFrontPosition(backX, backY);
           cout << "Back: "
               << (isValidPosition(backX, backY) ? "CLEAR" : "OBSTACLE")
               << endl;

           direction = originalDirection;
        }

    vector<Position> findPath() {

        if (map.empty() || map[0].empty()) {
            cout << "Map is empty." << endl;
            return {};
        }

        Position start = {x, y};
        Position target = {-1, -1};

        for (int row = 0; row < static_cast<int>(map.size()); row++) {
            for (int col = 0; col < static_cast<int>(map[row].size()); col++) {
                if (map[row][col] == 'B') {
                    target = {col, row};
                    break;
                }
            }
            if (target.x != -1)
                break;
        }

        if (target.x == -1) {
            cout << "Target not found!" << endl;
            return {};
        }

        queue<Position> positions;
        positions.push(start);

        vector<vector<bool>> visited(
            map.size(), vector<bool>(map[0].size(), false));
        vector<vector<Position>> parent(
            map.size(), vector<Position>(map[0].size(), {-1, -1}));

        visited[start.y][start.x] = true;

        const int dx[] = {0, 1, 0, -1};
        const int dy[] = {-1, 0, 1, 0};

        while (!positions.empty()) {
            Position current = positions.front();
            positions.pop();

            if (current.x == target.x && current.y == target.y)
                break;

            for (int i = 0; i < 4; i++) {
                int nextX = current.x + dx[i];
                int nextY = current.y + dy[i];

                if (!isValidPosition(nextX, nextY) ||
                    visited[nextY][nextX])
                    continue;

                visited[nextY][nextX] = true;
                parent[nextY][nextX] = current;
                positions.push({nextX, nextY});
            }
        }

        if (!visited[target.y][target.x]) {
            cout << "No path to target!" << endl;
            return {};
        }

        vector<Position> path;
        Position current = target;

        while (!(current.x == start.x && current.y == start.y)) {
            path.push_back(current);
            current = parent[current.y][current.x];
        }

        path.push_back(start);
        reverse(path.begin(), path.end());
        return path;
    }

    void moveToPosition(Position next) {

        int deltaX = next.x - x;
        int deltaY = next.y - y;
        Direction targetDirection;

        if (deltaX == 1)
            targetDirection = EAST;
        else if (deltaX == -1)
            targetDirection = WEST;
        else if (deltaY == 1)
            targetDirection = SOUTH;
        else
            targetDirection = NORTH;

        while (direction != targetDirection) {
            int currentDirection = static_cast<int>(direction);
            int desiredDirection = static_cast<int>(targetDirection);
            int rightTurns = (desiredDirection - currentDirection + 4) % 4;
            int leftTurns = (currentDirection - desiredDirection + 4) % 4;

            if (rightTurns <= leftTurns)
                turnRight();
            else
                turnLeft();
        }

        moveForward();
    }

    void goToTarget() {

        vector<Position> path = findPath();

        if (path.empty())
            return;

        cout << "\nPath found!" << endl;
        cout << "Number of steps: " << path.size() - 1 << endl;

        for (size_t i = 1; i < path.size(); i++) {
            if (battery <= 0) {
                cout << "Robot stopped: Battery empty!" << endl;
                return;
            }

            moveToPosition(path[i]);
        }

        cout << "\nRobot reached the target!" << endl;
    }

};

int main(){
    vector<vector<char>> world = {
        {'.', '.', '.', '.', '.', '.', '.'},
        {'.', '#', '#', '.', '.', '.', '.'},
        {'.', '.', '.', '.', '#', '.', '.'},
        {'.', '.', 'R', '.', '.', '.', '.'},
        {'.', '.', '#', '.', '.', '.', '.'},
        {'.', '.', '.', '.', '.', '#', 'B'},
        {'.', '.', '.', '.', '.', '.', '.'}
    };

    Robot robot(world);

    char command;

    cout << "TEST ENV" << endl;
    while (true){
        cout << "\nW: Forward" << endl;
        cout << "S: Backward" << endl;
        cout << "A: Turn Left" << endl;
        cout << "D: Turn Right" << endl;
        cout << "P: Show Status" << endl;
        cout << "M: Show Map" << endl;
        cout << "E: Scan Environment" << endl;
        cout << "F: Find Target" << endl;
        cout << "Q: Quit" << endl;

        cout << "\nCommand: ";
        cin >> command;

        if (command == 'W' || command == 'w'){
            robot.moveForward();
        }
        else if (command == 'S' || command == 's'){
            robot.moveBackward();
        }
        else if (command == 'A' || command == 'a'){
            robot.turnLeft();
        }
        else if (command == 'D' || command == 'd'){
            robot.turnRight();
        }
        else if (command == 'P' || command == 'p'){
            robot.showStatus();
        }
        else if (command == 'M' || command == 'm'){
            robot.showMap();
        }
        else if (command == 'E' || command == 'e'){
            robot.scanEnvironment();
        }
        else if (command == 'F' || command == 'f'){
            robot.goToTarget();
        }
        else if (command == 'Q' || command == 'q'){
            cout << "Exit" << endl;
            break;
        }
        else{
            cout << "Invalid command!" << endl;
        }
    
    }
return 0;
}