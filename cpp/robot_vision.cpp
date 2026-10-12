#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <cstdio>
#include <chrono>
#include <thread>

using namespace std;
using json = nlohmann::json;


enum Direction {
    NORTH,
    EAST,
    SOUTH,
    WEST
};

class Robot {
private:
    int x;
    int y;
    int battery;
    int visionRange;
    int previousPersonX;
    bool personVisibleLastScan;
    
    Direction direction;
    vector<vector<char>> map;

public: // Constructor
    explicit Robot(vector<vector<char>> world){
        map = world;

        x = 2;
        y = 3;
        battery = 100;
        direction = NORTH;

        visionRange = 4;
        previousPersonX = -1;
        personVisibleLastScan = false;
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

    string getDirectionName() const {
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

    bool hasBattery() const {
        return battery > 0;
    }

    void writeRobotState() const {
        json state = {
            {"x", x},
            {"y", y},
            {"direction", getDirectionName()},
            {"battery", battery}
        };

        ofstream file("robot_state.tmp");
        if (!file.is_open()) {
            cout << "Could not write robot_state.tmp!" << endl;
            return;
        }

        file << state.dump(4);
        file.close();
        std::remove("robot_state.json");
        if (std::rename("robot_state.tmp", "robot_state.json") != 0)
            cout << "Could not update robot_state.json!" << endl;
    }

    void followPerson(const string& position) {
        if (position == "LEFT") {
            cout << "Action: Turn left toward the person." << endl;
            turnLeft();
            moveForward();
        }
        else if (position == "RIGHT") {
            cout << "Action: Turn right toward the person." << endl;
            turnRight();
            moveForward();
        }
        else {
            cout << "Action: Move forward toward the person." << endl;
            moveForward();
        }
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
void scanCameraData() {
    ifstream file("detections.json");

    if (!file.is_open()) {
        cout << "Could not open detections.json!" << endl;
        return;
    }

    json detections;

    try {
        file >> detections;
    }
    catch (const exception& e) {
        cout << "JSON read error: " << e.what() << endl;
        return;
    }

    file.close();

    if (!detections.is_array() || detections.empty()) {
        cout << "No objects detected. Robot is waiting." << endl;
        return;
    }

    struct CameraState {
        bool nearLeft = false;
        bool nearCenter = false;
        bool nearRight = false;
        bool targetLeft = false;
        bool targetCenter = false;
        bool targetRight = false;
        bool personDetected = false;
        bool personMovingLeft = false;
        bool personMovingRight = false;
        bool personStationary = false;
        string personPosition;
        string personDistance;
    } state;

    cout << "\nCAMERA ANALYSIS" << endl;

    for (const auto& object : detections) {
        try {
            string color =
                object.at("color").get<string>();
            string type =
                object.value("type", "OBJECT");
            string position =
                object.at("horizontal_position").get<string>();
            string distance =
                object.at("distance").get<string>();
            int centerX = object.value("center_x", -1);

            cout << type << " (" << color << ") | "
                 << position << " | "
                 << distance << endl;

            if (type == "PERSON" && centerX >= 0) {
                state.personDetected = true;
                state.personPosition = position;
                state.personDistance = distance;

                if (personVisibleLastScan && previousPersonX >= 0) {
                    if (centerX > previousPersonX)
                        state.personMovingRight = true;
                    else if (centerX < previousPersonX)
                        state.personMovingLeft = true;
                    else
                        state.personStationary = true;
                }
                previousPersonX = centerX;
                personVisibleLastScan = true;
                continue;
            }

            // Treat nearby objects as obstacles.
            if (distance == "NEAR") {
                if (position == "LEFT")
                    state.nearLeft = true;
                else if (position == "CENTER")
                    state.nearCenter = true;
                else if (position == "RIGHT")
                    state.nearRight = true;
            }
            else {
                // Treat distant objects as target candidates.
                if (position == "LEFT")
                    state.targetLeft = true;
                else if (position == "CENTER")
                    state.targetCenter = true;
                else if (position == "RIGHT")
                    state.targetRight = true;
            }
        }
        catch (const exception& e) {
            cout << "Invalid object data skipped." << endl;
        }
    }

    if (!state.personDetected) {
        previousPersonX = -1;
        personVisibleLastScan = false;
    }

    if (state.personDetected && !state.personMovingLeft &&
        !state.personMovingRight && !state.personStationary) {
        cout << "Movement: Person detected; waiting for movement data." << endl;
    }
    else if (state.personMovingRight) {
        cout << "Movement: Person moving right." << endl;
    }
    else if (state.personMovingLeft) {
        cout << "Movement: Person moving left." << endl;
    }
    else if (state.personStationary) {
        cout << "Movement: Person stationary." << endl;
    }

    cout << "\nROBOT DECISION" << endl;

    bool personActionTaken = false;

    // Follow a visible person before handling unrelated objects.
    if (state.personDetected &&
        (state.personPosition != "CENTER" ||
         state.personDistance != "NEAR")) {
        string followPosition = state.personPosition;

        if (state.personMovingLeft)
            followPosition = "LEFT";
        else if (state.personMovingRight)
            followPosition = "RIGHT";

        followPerson(followPosition);
        personActionTaken = true;
    }

    // Avoid nearby objects when no person-following action was taken.
    if (!personActionTaken && state.nearCenter) {
        cout << "Decision: Center path is blocked." << endl;

        if (!state.nearLeft) {
            cout << "Action: Turn left to avoid obstacle." << endl;
            turnLeft();
        }
        else if (!state.nearRight) {
            cout << "Action: Turn right to avoid obstacle." << endl;
            turnRight();
        }
        else {
            cout << "Action: Stop. Path is blocked." << endl;
        }
    }
    // Priority 2: Avoid obstacles on either side.
    else if (!personActionTaken && state.nearLeft && state.nearRight) {
        cout << "Action: Stop. Both sides have nearby obstacles." << endl;
    }
    else if (!personActionTaken && state.nearLeft) {
        cout << "Action: Turn right to avoid left obstacle." << endl;
        turnRight();
    }
    else if (!personActionTaken && state.nearRight) {
        cout << "Action: Turn left to avoid right obstacle." << endl;
        turnLeft();
    }

    // Move toward a distant target when no person or nearby object requires action.
    else if (!personActionTaken && state.targetCenter) {
        cout << "Action: Move forward toward center target." << endl;
        moveForward();
    }
    else if (!personActionTaken && state.targetLeft) {
        cout << "Action: Turn left toward target." << endl;
        turnLeft();
    }
    else if (!personActionTaken && state.targetRight) {
        cout << "Action: Turn right toward target." << endl;
        turnRight();
    }
    else if (!personActionTaken) {
        cout << "Action: No suitable target. Waiting." << endl;
    }

    showStatus();
    writeRobotState();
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

    Robot robot(world);

    cout << "Live camera scan started. Stop with Ctrl+C." << endl;
    while (true) {
        if (!robot.hasBattery()) {
            cout << "Battery is empty. Robot stopped." << endl;
            break;
        }

        robot.scanCameraData();

        if (!robot.hasBattery()) {
            cout << "Battery is empty. Robot stopped." << endl;
            break;
        }

        this_thread::sleep_for(chrono::milliseconds(200));
    }

    return 0;
}