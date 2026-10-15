#include <iostream>
#include <fstream>
#include "nlohmann/json.hpp"

using namespace std;
using json = nlohmann::json;

int main() {

    ifstream file("./detections.json");

    if (!file.is_open()) {
        cout << "detections.json is not opened." << endl;
        return 1;
    }

    json detections;
    file >> detections;

    file.close();

    if (detections.is_object() && detections.contains("detections"))
        detections = detections["detections"];

    if (!detections.is_array()) {
        cerr << "Invalid detections.json format." << endl;
        return 1;
    }

    cout << "Detected Objects" << endl;

    for (const auto& object : detections) {

        cout << "Color: "<< object["color"] << endl;
        cout << "Position: "<< object["horizontal_position"] << endl;
        cout << "Distance: "<< object["distance"] << endl;
        cout << "Center X: " << object["center_x"] << endl;
        cout << "Center Y: " << object["center_y"] << endl;
    }
    return 0;
}
