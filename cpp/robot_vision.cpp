#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;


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

struct Object {
    string type;
    string color;
    Position position;
};

class Robot {
private:
    int x;
    int y;
    int battery;
    int visionRange;
    int visionAngle;
    
    Direction direction;
    vector<vector<char>> map;
    vector<Object> objects;

public: // Constructor
    Robot(vector<vector<char>> world, vector<Object> environmentObjects){
        map = world;
        objects = environmentObjects;

        x = 2;
        y = 3;
        battery = 100;
        direction = NORTH;

        visionRange = 4;
        visionAngle = 90;   
    }

    bool isObjectVisible(Object object) {

        int dx = object.position.x - x;
        int dy = object.position.y - y;

        int distance = abs(dx) + abs(dy);

        if (distance > visionRange)
            return false;

        if (direction == NORTH) {

            if (dy >= 0)
                return false;
            if (abs(dx) > abs(dy))
                return false;
        }

        else if (direction == EAST) {
            if (dx <= 0)
                return false;
            if (abs(dy) > abs(dx))
                return false;
        }

        else if (direction == SOUTH) {
            if (dy <= 0)
                return false;
            if (abs(dx) > abs(dy))
                return false;
        }

        else if (direction == WEST) {
            if (dx >= 0)
                return false;
            if (abs(dy) > abs(dx))
                return false;
        }
        return true;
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
            cout << "Obstacle detected." << endl;
            return false;
        }
        return true;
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
        cout << "\nRobot Status" << endl;
        cout << "Position: (" << x << "," << y << ")" << endl;
        cout << "Direction: " << getDirectionName() << endl;
        cout << "Battery: " << battery << "%" << endl;
        cout << "Vision Range: "<< visionRange<< endl;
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
    int calculateDistance(Object object) {
        return abs(object.position.x - x) + abs(object.position.y - y);
    }
    string getObjectDirection(Object object) {
        int dx = object.position.x - x;
        int dy = object.position.y - y;

        if (dx == 0 && dy == 0)
            return "SAME POSITION";
        if (abs(dy) >= abs(dx) && dy < 0)
            return "NORTH";
        if (abs(dy) >= abs(dx) && dy > 0)
            return "SOUTH";
        if (abs(dx) > abs(dy) && dx > 0)
            return "EAST";
        if (abs(dx) > abs(dy) && dx < 0)
            return "WEST";

        return "UNKNOWN";
    }

    void scanObjects() {

        cout << "\nVISION SENSOR" << endl;

        bool objectDetected = false;
        for (
            size_t i = 0;
            i < objects.size();
            i++
        ) {
            Object object = objects[i];

            if (!isObjectVisible(object))
                continue;
            objectDetected = true;
            int distance =
                calculateDistance(object);
            string objectDirection =
                getObjectDirection(object);

            cout << "\nObject detected!"<< endl;

            cout << "Type: " << object.type<< endl;
            cout << "Color: "<< object.color<< endl;
            cout << "Position: (" << object.position.x << "," << object.position.y << ")" << endl;
            cout << "Distance: " << distance << endl;
            cout << "Direction: "<< objectDirection << endl;
        }
        if (!objectDetected) {
            cout<< "No objects detected." << endl;
        }
    }
    
    void scanCameraData() {

        ifstream file("./detections.json");

        if (!file.is_open()) {
            cout << "detections.json is not opened." << endl;
            return;
        }

        json detections;
        file >> detections;

        file.close();

        cout << "\nCamera Vision" << endl;

        if (detections.empty()) {
            cout << "No objects detected." << endl;
            return;
        }

        for (const auto& object : detections) {

            string color = object["color"];
            string position = object["horizontal_position"];
            string distance = object["distance"];

            cout << "\nObject detected!" << endl;
            cout << "Color: " << color << endl;
            cout << "Position: " << position << endl;
            cout << "Distance: " << distance << endl;

            if (position == "LEFT") {
                cout << "Decision: Turn left." << endl;
            }
            else if (position == "RIGHT") {
                cout << "Decision: Turn right." << endl;
            }
            else {
                cout << "Decision: Object is in front." << endl;
            }

            if (distance == "NEAR") {
                cout << "Warning: Object is near!" << endl;
            }
        }
    }


    void scanEnvironment() {
           cout << "\nENV SCAN" << endl;
           Direction originalDirection = direction;

           int frontX;
           int frontY;
           getFrontPosition(frontX, frontY);
           cout << "Front: " << (isValidPosition(frontX, frontY) ? "CLEAR" : "OBSTACLE") << endl;

           direction = static_cast<Direction>((originalDirection + 1) % 4);
           int rightX;
           int rightY;
           getFrontPosition(rightX, rightY);
           cout << "Right: " << (isValidPosition(rightX, rightY) ? "CLEAR" : "OBSTACLE") << endl;

           direction = static_cast<Direction>((originalDirection + 3) % 4);
           int leftX;
           int leftY;
           getFrontPosition(leftX, leftY);
           cout << "Left: " << (isValidPosition(leftX, leftY) ? "CLEAR" : "OBSTACLE") << endl;

           direction = static_cast<Direction>((originalDirection + 2) % 4);
           int backX;
           int backY;
           getFrontPosition(backX, backY);
           cout << "Back: " << (isValidPosition(backX, backY) ? "CLEAR" : "OBSTACLE") << endl;

           direction = originalDirection;
           scanObjects();
        }
};

int main(){
    vector<vector<char>> world = {
        {'.', '.', '.', '.', '.', '.', '.'},
        {'.', '#', '#', '.', '.', '.', '.'},
        {'.', '.', '.', '.', '#', '.', '.'},
        {'.', '.', '.', '.', '.', '.', '.'},
        {'.', '.', '#', '.', '.', '.', '.'},
        {'.', '.', '.', '.', '.', '#', 'B'},
        {'.', '.', '.', '.', '.', '.', '.'}
    };

    vector<Object> objects = {
        {"BOX", "RED", {4, 2}},
        {"BOTTLE", "BLUE", {5, 3}},
        {"CHAIR", "GREEN", {1, 5}}
    };

    Robot robot(world, objects);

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
        cout << "O: Detect Objects" << endl;
        cout << "V: Camera Vision" << endl;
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
        else if (command == 'O' || command == 'o'){
            robot.scanObjects();
        }
        else if (command == 'V' || command == 'v'){
        robot.scanCameraData();
        }
        else if (command == 'Q' || command == 'q'){
            cout << "Exit" << endl;
            break;
        }
        else{
            cout << "Invalid command." << endl;
        }
    
    }
return 0;
}