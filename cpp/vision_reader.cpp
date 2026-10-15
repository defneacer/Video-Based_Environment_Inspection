#include <iostream>
#include <fstream>
#include "nlohmann/json.hpp"

using namespace std;
using json = nlohmann::json;

int main() {
    ifstream file("detections.json");

    if (!file.is_open()) {
        cout << "Could not open the detection file!" << endl;
        return 1;
    }

    json detections;
    file >> detections;
    file.close();

    if (detections.is_object() && detections.contains("detections"))
        detections = detections["detections"];

    if (!detections.is_array() || detections.empty()) {
        cout << "There are no objects visible to the robot." << endl;
        return 0;
    }

    for (const auto& object : detections) {
        string color = object.at("color").get<string>();
        string position = object.at("horizontal_position").get<string>();
        string distance = object.at("distance").get<string>();

        cout << "\nDetected object: " << color << endl;
        cout << "Position: " << position << endl;
        cout << "Distance: " << distance << endl;

        // Simple decision mechanism
        if (position == "LEFT") {
            cout << "Robot decision: Turn left." << endl;
        }
        else if (position == "RIGHT") {
            cout << "Robot decision: Turn right." << endl;
        }
        else {
            cout << "Robot decision: The object is ahead." << endl;
        }

        if (distance == "NEAR") {
            cout << "Warning: The object is near; move carefully!" << endl;
        }
    }

    return 0;
}
