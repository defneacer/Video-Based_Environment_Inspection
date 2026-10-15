#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <map>
#include <fstream>
#include <cstdlib>
#include <cstdio>
#include <chrono>
#include <cstdint>
#include <thread>
#include <filesystem>
#include <stdexcept>

#include <nlohmann/json.hpp>
using json = nlohmann::json;
using namespace std;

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
    int movesSinceBatteryDrain;
    int previousPersonX;
    bool personVisibleLastScan;
    string lastFrameSession;
    int64_t lastFrameId;
    chrono::steady_clock::time_point lastDecisionTime;
    
    Direction direction;
    vector<vector<char>> map;
    vector<vector<bool>> cleaned;
    int totalCleanableCells;
    int cleanedCellCount;
    vector<json> objectSummary;
    std::map<string, size_t> objectSummaryIndex;

    void drainBattery() {
        if (++movesSinceBatteryDrain == 10) {
            --battery;
            movesSinceBatteryDrain = 0;
        }
    }

    static filesystem::path findDataFile(const string& fileName) {
        for (const auto& path : {filesystem::current_path() / fileName,
                                 filesystem::current_path() / "cpp" / fileName})
            if (filesystem::is_regular_file(path)) return path;
        return {};
    }

    void markCurrentCellClean() {
        if (!cleaned[y][x]) {
            cleaned[y][x] = true;
            ++cleanedCellCount;
        }
    }

    void recordObservation(const string& type, const string& color,
                          const string& position, const string& distance) {
        const string key = type + "|" + color;
        auto found = objectSummaryIndex.find(key);
        if (found == objectSummaryIndex.end()) {
            const size_t index = objectSummary.size();
            objectSummaryIndex[key] = index;
            objectSummary.push_back({
                {"type", type}, {"color", color}, {"frames_observed", 0}
            });
            found = objectSummaryIndex.find(key);
        }
        json& summary = objectSummary[found->second];
        summary["frames_observed"] = summary["frames_observed"].get<int>() + 1;
        summary["last_position"] = position;
        summary["last_distance"] = distance;
    }

public: // Constructor
    explicit Robot(vector<vector<char>> world){
        map = world;
        cleaned.assign(map.size(), vector<bool>(map[0].size(), false));
        totalCleanableCells = 0;
        cleanedCellCount = 0;
        for (const auto& row : map)
            for (char cell : row)
                if (cell != '#') ++totalCleanableCells;

        x = 2;
        y = 3;
        battery = 100;
        movesSinceBatteryDrain = 0;
        direction = NORTH;

        previousPersonX = -1;
        personVisibleLastScan = false;
        lastFrameId = 0;
        markCurrentCellClean();
    }

    bool isValidPosition(int newX, int newY) const {

        if (map.empty() || map[0].empty())
            return false;

        if (newY < 0 ||
            newY >= static_cast<int>(map.size()) ||
            newX < 0 ||
            newX >= static_cast<int>(map[0].size()))
            return false;

        return map[newY][newX] != '#';
    }

    bool isPathClearAfterTurn(bool left) const {
        const Direction nextDirection = static_cast<Direction>(
            (direction + (left ? 3 : 1)) % 4);
        int nextX = x;
        int nextY = y;
        if (nextDirection == NORTH) --nextY;
        else if (nextDirection == EAST) ++nextX;
        else if (nextDirection == SOUTH) ++nextY;
        else --nextX;
        return isValidPosition(nextX, nextY);
    }

    bool findNextDirection(Direction& nextDirection) const {
        const int dx[] = {0, 1, 0, -1};
        const int dy[] = {-1, 0, 1, 0};
        vector<vector<bool>> visited(map.size(), vector<bool>(map[0].size(), false));
        vector<vector<int>> firstStep(map.size(), vector<int>(map[0].size(), -1));
        queue<pair<int, int>> pending;
        pending.push({x, y});
        visited[y][x] = true;

        while (!pending.empty()) {
            const auto [currentX, currentY] = pending.front();
            pending.pop();

            if (!(currentX == x && currentY == y) && !cleaned[currentY][currentX]) {
                nextDirection = static_cast<Direction>(firstStep[currentY][currentX]);
                return true;
            }

            for (int step = 0; step < 4; ++step) {
                const int nextX = currentX + dx[step];
                const int nextY = currentY + dy[step];
                if (!isValidPosition(nextX, nextY) || visited[nextY][nextX]) continue;

                visited[nextY][nextX] = true;
                firstStep[nextY][nextX] =
                    currentX == x && currentY == y ? step : firstStep[currentY][currentX];

                pending.push({nextX, nextY});
            }
        }
        return false;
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
        const bool alreadyCleaned = cleaned[y][x];
        markCurrentCellClean();
        drainBattery();
        cout << "Robot moved forward." << endl;
        if (!alreadyCleaned)
            cout << "Cleaned cell (" << x << ", " << y << ")." << endl;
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
            drainBattery();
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
        cout << "Cleaning coverage: " << cleanedCellCount << "/"
             << totalCleanableCells << " cells" << endl;
    }

    bool hasBattery() const {
        return battery > 0;
    }

    bool isCleaningComplete() const {
        return cleanedCellCount == totalCleanableCells;
    }


void writeRobotState() const {
    json state = {
        {"x", x},
        {"y", y},
        {"direction", getDirectionName()},
        {"battery", battery}
    };

    const filesystem::path statePath = findDataFile("robot_state.json");
    const filesystem::path stateDirectory =
        statePath.empty() ? filesystem::current_path() : statePath.parent_path();
    const filesystem::path tempPath = stateDirectory / "robot_state.tmp";

    const string tempPathString = tempPath.string();
    const string statePathString =
        statePath.empty() ? (stateDirectory / "robot_state.json").string()
                          : statePath.string();

    ofstream file(tempPathString);
    if (!file.is_open()) {
        cerr << "Could not write " << tempPathString << endl;
        return;
    }

    file << state.dump(4);
    file.close();

    if (!file) {
        cerr << "Failed to write robot state." << endl;
        return;
    }

    // Replace the old state file after writing the new one.
    std::remove(statePathString.c_str());

    if (std::rename(tempPathString.c_str(), statePathString.c_str()) != 0) {
        cerr << "Could not update " << statePathString << endl;
    }
}

void writeEnvironmentAnalysis() const {
    json cleanedPositions = json::array();
    for (int row = 0; row < static_cast<int>(cleaned.size()); ++row) {
        for (int column = 0; column < static_cast<int>(cleaned[row].size()); ++column) {
            if (cleaned[row][column])
                cleanedPositions.push_back({{"x", column}, {"y", row}});
        }
    }

    const bool complete = cleanedCellCount == totalCleanableCells;
    json analysis = {
        {"mission", "clean_and_analyze"},
        {"status", complete ? "complete" : "in_progress"},
        {"cleaned_cells", cleanedCellCount},
        {"total_cleanable_cells", totalCleanableCells},
        {"coverage_percent", totalCleanableCells == 0 ? 0 :
            (100 * cleanedCellCount) / totalCleanableCells},
        {"current_position", {{"x", x}, {"y", y}}},
        {"cleaned_positions", cleanedPositions},
        {"object_categories", objectSummary}
    };

    const filesystem::path detectionsPath = findDataFile("detections.json");
    const filesystem::path directory = detectionsPath.empty()
        ? filesystem::current_path() : detectionsPath.parent_path();
    const filesystem::path outputPath = directory / "environment_analysis.json";
    const filesystem::path tempPath = directory / "environment_analysis.tmp";

    ofstream file(tempPath);
    if (!file) {
        cerr << "Could not write environment_analysis.json." << endl;
        return;
    }
    file << analysis.dump(2);
    file.close();
    if (!file) {
        cerr << "Failed to write environment analysis." << endl;
        return;
    }

    std::remove(outputPath.string().c_str());
    if (std::rename(tempPath.string().c_str(), outputPath.string().c_str()) != 0)
        cerr << "Could not update environment_analysis.json." << endl;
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
    json frame;
    {
        ifstream file(findDataFile("detections.json"));
        if (!file) {
            cout << "Could not open detections.json!" << endl;
            return;
        }

        try {
            frame = json::parse(file);
        }
        catch (const exception& e) {
            cout << "JSON read error: " << e.what() << endl;
            return;
        }
    }

    if (!frame.is_object() || !frame.contains("session_id") ||
        !frame.contains("frame_id") || !frame.contains("captured_at_ms") ||
        !frame.contains("detections") || !frame["detections"].is_array() ||
        !frame["session_id"].is_string() ||
        !frame["frame_id"].is_number_integer() ||
        !frame["captured_at_ms"].is_number_integer()) {
        cout << "Waiting for a valid camera frame." << endl;
        return;
    }

    const string sessionId = frame["session_id"].get<string>();
    const int64_t frameId = frame["frame_id"].get<int64_t>();
    const int64_t capturedAtMs = frame["captured_at_ms"].get<int64_t>();
    const int64_t nowMs = chrono::duration_cast<chrono::milliseconds>(
        chrono::system_clock::now().time_since_epoch()).count();
    const auto nowSteady = chrono::steady_clock::now();

    if (sessionId == lastFrameSession && frameId <= lastFrameId)
        return;
    if ((lastDecisionTime.time_since_epoch().count() != 0 &&
         nowSteady - lastDecisionTime < chrono::milliseconds(100)) ||
        frameId < 1 || capturedAtMs > nowMs + 1000 || nowMs - capturedAtMs > 1000) {
        return;
    }

    lastFrameSession = sessionId;
    lastFrameId = frameId;
    lastDecisionTime = nowSteady;
    const json& detections = frame["detections"];

    if (detections.empty()) {
        // A missing person breaks the tracking sequence; do not compare a
        // later detection with a stale camera position.
        previousPersonX = -1;
        personVisibleLastScan = false;
        cout << "No objects detected in this fresh frame." << endl;
    }

    struct CameraState {
        bool nearLeft = false;
        bool nearCenter = false;
        bool nearRight = false;
        bool personDetected = false;
        bool personMovingLeft = false;
        bool personMovingRight = false;
        bool personStationary = false;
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
                recordObservation(type, color, position, distance);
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

            recordObservation(type, color, position, distance);

            // Treat nearby objects as obstacles.
            if (distance == "NEAR") {
                if (position == "LEFT")
                    state.nearLeft = true;
                else if (position == "CENTER")
                    state.nearCenter = true;
                else if (position == "RIGHT")
                    state.nearRight = true;
            }
            // Distant objects are reported but do not block the robot.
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

    // A person always has priority: stop moving and wait until the next scan.
    // Normal obstacle avoidance resumes automatically after the person leaves.
    if (state.personDetected) {
        cout << "Decision: Person detected. Robot stopped for analysis; "
                "waiting until the person leaves view." << endl;
    }
    else if (state.nearCenter) {
        cout << "Decision: Center path is blocked." << endl;

        if (!state.nearLeft && isPathClearAfterTurn(true)) {
            cout << "Action: Turn left and move through the clear route." << endl;
            turnLeft();
            moveForward();
        }
        else if (!state.nearRight && isPathClearAfterTurn(false)) {
            cout << "Action: Turn right and move through the clear route." << endl;
            turnRight();
            moveForward();
        }
        else {
            cout << "Action: Stop. Path is blocked." << endl;
        }
    }
    else {
        Direction nextDirection;
        if (!findNextDirection(nextDirection)) {
            cout << "Decision: All reachable cells are clean. Cleaning is complete." << endl;
        }
        else {
            cout << "Planned next direction: "
                 << (nextDirection == NORTH ? "NORTH" : nextDirection == EAST ? "EAST" :
                     nextDirection == SOUTH ? "SOUTH" : "WEST") << endl;
            const int turn = (nextDirection - direction + 4) % 4;
            if (turn == 0) {
                cout << "Action: Follow the planned route forward." << endl;
                moveForward();
            }
            else if (turn == 1 || turn == 2) {
                cout << "Action: Turn right to align with the planned route." << endl;
                turnRight();
            }
            else {
                cout << "Action: Turn left to align with the planned route." << endl;
                turnLeft();
            }
        }
    }

    showStatus();
    writeRobotState();
    writeEnvironmentAnalysis();
}
};

vector<vector<char>> loadWorldMap() {
    auto path = filesystem::current_path();
    if (!filesystem::is_regular_file(path / "world_map.json")) path /= "cpp";
    ifstream file(path / "world_map.json");
    if (!file) throw runtime_error("Could not open world_map.json");

    json rows;
    file >> rows;
    if (!rows.is_array() || rows.empty())
        throw runtime_error("world_map.json must contain a non-empty row array");

    vector<vector<char>> world;
    for (const auto& row : rows) {
        const string cells = row.get<string>();
        if (cells.empty() || (!world.empty() && cells.size() != world[0].size()) ||
            cells.find_first_not_of(".#B") != string::npos)
            throw runtime_error("Invalid row in world_map.json");
        world.emplace_back(cells.begin(), cells.end());
    }
    return world;
}

int main(){
    Robot robot(loadWorldMap());

    cout << "Live camera scan started. Stop with Ctrl+C." << endl;
    while (true) {
        if (!robot.hasBattery()) {
            cout << "Battery is empty. Robot stopped." << endl;
            break;
        }

        robot.scanCameraData();

        if (robot.isCleaningComplete()) {
            cout << "Cleaning and environment analysis are complete." << endl;
            break;
        }

        if (!robot.hasBattery()) {
            cout << "Battery is empty. Robot stopped." << endl;
            break;
        }

        this_thread::sleep_for(chrono::milliseconds(25));
    }

    return 0;
}
