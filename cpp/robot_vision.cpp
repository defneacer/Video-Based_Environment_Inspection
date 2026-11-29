#include <fstream>
#include <iostream>
#include <deque>
#include <set>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {
constexpr double kMinimumConfidence = 0.50;
constexpr std::size_t kDecisionWindow = 5;
constexpr std::size_t kVotesToActivate = 2;
const std::set<std::string> kPossibleObstacles = {
    "chair", "couch", "dining table", "bed", "suitcase", "backpack",
    "handbag", "bottle", "cup", "book", "bowl", "vase", "person"
};

bool hasSensorInput(const json& report) {
    if (!report.contains("robot_state") || !report["robot_state"].is_object())
        return false;
    const auto& state = report["robot_state"];
    if (!state.contains("pose") || !state["pose"].is_object() ||
        !state.contains("range_m") || !state["range_m"].is_object())
        return false;

    const auto& pose = state["pose"];
    const auto& ranges = state["range_m"];
    for (const char* key : {"x_m", "y_m", "heading_rad"})
        if (!pose.contains(key) || !pose[key].is_number()) return false;
    for (const char* key : {"front", "left", "right"})
        if (!ranges.contains(key) || !ranges[key].is_number() ||
            ranges[key].get<double>() < 0.0) return false;
    return true;
}

std::string displayRecommendation(const std::string& recommendation) {
    if (recommendation == "STOP_AND_INSPECT") return "check ahead";
    if (recommendation == "SLOW_AND_INSPECT") return "possible obstacle nearby";
    return "no alert";
}

json makeDecision(const json& report) {
    if (!report.is_object() || !report.contains("detections") ||
        !report["detections"].is_array() || !report.contains("image_size") ||
        !report["image_size"].is_object() ||
        !report["image_size"].contains("height")) {
        throw std::runtime_error("Report needs image_size.height and a detections array.");
    }

    const int imageHeight = report["image_size"]["height"].get<int>();
    json candidates = json::array();
    bool centerCandidate = false;

    for (const auto& detection : report["detections"]) {
        if (!detection.is_object() || !detection.contains("type") ||
            !detection.contains("confidence") ||
            !detection.contains("horizontal_position")) {
            continue;
        }

        const std::string type = detection["type"].get<std::string>();
        const double confidence = detection["confidence"].get<double>();
        if (kPossibleObstacles.count(type) == 0 ||
            confidence < kMinimumConfidence) {
            continue;
        }

        const std::string position =
            detection["horizontal_position"].get<std::string>();
        const json box = detection.value("bounding_box", json::object());
        bool reachesLowerImageArea = false;
        if (box.is_object() && box.contains("y2") && imageHeight > 0) {
            reachesLowerImageArea =
                box["y2"].get<int>() >= imageHeight * 0.65;
        }
        centerCandidate = centerCandidate || position == "CENTER";

        candidates.push_back({
            {"type", type},
            {"confidence", confidence},
            {"horizontal_position", position},
            {"lower_image_area", reachesLowerImageArea},
            {"bounding_box", box}
        });
    }

    std::string recommendation = "MONITOR";
    if (centerCandidate) {
        recommendation = "STOP_AND_INSPECT";
    } else if (!candidates.empty()) {
        recommendation = "SLOW_AND_INSPECT";
    }

    return {
        {"source_image", report.value("source_image", "")},
        {"source_video", report.value("source_video", "")},
        {"source_camera", report.value("source_camera", -1)},
        {"frame_id", report.value("frame_id", 0)},
        {"status", candidates.empty() ? "no_candidate_detected" : "review_required"},
        {"raw_recommendation", recommendation},
        {"recommendation", recommendation},
        {"candidate_count", candidates.size()},
        {"minimum_confidence", kMinimumConfidence},
        {"sensor_data_received", hasSensorInput(report)},
        {"robot_state", report.value("robot_state", json::object())},
        {"motion_permitted", false},
        {"reason", "This tool reviews images. It does not control a robot."},
        {"candidates", candidates}
    };
}

bool runStream() {
    std::deque<std::string> history;
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            const json report = json::parse(line);
            json decision = makeDecision(report);
            history.push_back(decision["raw_recommendation"].get<std::string>());
            if (history.size() > kDecisionWindow) history.pop_front();

            std::size_t stopVotes = 0;
            std::size_t slowVotes = 0;
            for (const auto& item : history) {
                if (item == "STOP_AND_INSPECT") ++stopVotes;
                else if (item == "SLOW_AND_INSPECT") ++slowVotes;
            }
            std::string stableRecommendation = "MONITOR";
            if (stopVotes >= kVotesToActivate)
                stableRecommendation = "STOP_AND_INSPECT";
            else if (slowVotes >= kVotesToActivate)
                stableRecommendation = "SLOW_AND_INSPECT";

            decision["recommendation"] = stableRecommendation;
            decision["decision_window_frames"] = history.size();
            decision["stop_votes"] = stopVotes;
            decision["slow_votes"] = slowVotes;
            std::cout << decision.dump() << std::endl;
        } catch (const std::exception& error) {
            std::cout << json({{"error", error.what()}}).dump() << std::endl;
        }
    }
    return true;
}

bool runReport(const std::string& inputPath) {
    std::ifstream input(inputPath);
    if (!input) {
        std::cerr << "Could not open the detection file: " << inputPath << '\n';
        return false;
    }

    try {
        const json report = json::parse(input);
        const json decision = makeDecision(report);
        const std::string outputPath = inputPath.substr(0, inputPath.size() - 5) +
                                       "_decision.json";
        std::ofstream output(outputPath);
        if (!output) {
            std::cerr << "Could not save the decision file: " << outputPath << '\n';
            return false;
        }
        output << decision.dump(2) << '\n';
        std::cout << outputPath << ": found " << decision["candidate_count"]
                  << " possible object(s); "
                  << displayRecommendation(decision["recommendation"].get<std::string>())
                  << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Could not process the detection file: " << error.what() << '\n';
        return false;
    }
    return true;
}
}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--stream") {
        return runStream() ? 0 : 1;
    }
    if (argc == 2) {
        return runReport(argv[1]) ? 0 : 1;
    }

    std::cerr << "Use: robot_vision.exe <detections.json> or --stream\n";
    return 2;
}
