#include <iostream>
#include <fstream>
#include "nlohmann/json.hpp"

using namespace std;
using json = nlohmann::json;

int main() {
    ifstream file("detections.json");

    if (!file.is_open()) {
        cout << "Detection dosyasi acilamadi!" << endl;
        return 1;
    }

    json detections;
    file >> detections;
    file.close();

    if (detections.empty()) {
        cout << "Robotun gorebildigi nesne yok." << endl;
        return 0;
    }

    for (const auto& object : detections) {
        string color = object.at("color").get<string>();
        string position = object.at("horizontal_position").get<string>();
        string distance = object.at("distance").get<string>();

        cout << "\nAlgilanan nesne: " << color << endl;
        cout << "Konum: " << position << endl;
        cout << "Mesafe: " << distance << endl;

        // Basit karar mekanizmasi
        if (position == "LEFT") {
            cout << "Robot karari: Sola don." << endl;
        }
        else if (position == "RIGHT") {
            cout << "Robot karari: Saga don." << endl;
        }
        else {
            cout << "Robot karari: Nesne karsinda." << endl;
        }

        if (distance == "NEAR") {
            cout << "Uyari: Nesne yakin, dikkatli hareket et!" << endl;
        }
    }

    return 0;
}