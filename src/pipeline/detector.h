#include <opencv2/opencv.hpp>
#include <nlohmann/json.hpp>

#include "common/stage.h"
#include "common/types.h"
#include "common/inference.h"



using namespace std;
using namespace cv;
using namespace types;
using json = nlohmann::json;



class ObjectDetector : public PipelineStage
{
public:
    static constexpr const char* MODEL_PATH = "/source/models/yolov5s.onnx";
    static constexpr const char* CLASSES_PATH = "/source/classes/classes.txt";
    static constexpr bool RUN_ON_GPU = true;

    ObjectDetector(
        const string& project_base_path, 
        int width, 
        int height, 
        const string& outputFilePath = "./traces/obj_detection/"
    ) : PROJECT_BASE_PATH(project_base_path), MODEL_SIZE(width, height),
        inf(PROJECT_BASE_PATH + MODEL_PATH, MODEL_SIZE, PROJECT_BASE_PATH + CLASSES_PATH, RUN_ON_GPU),
        outputFilePath(outputFilePath),
        frameCounter(0)
    {}
    
    ~ObjectDetector()
    {}
    
    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        auto output = inf.runInference(*frame);

        for (const auto& detection: output) {
            Rect box = detection.box;
            Scalar color = detection.color;

            rectangle(*frame, box, color, 2);

            string classString = detection.className + ' ' + to_string(detection.confidence).substr(0, 4);
            Size textSize = cv::getTextSize(classString, FONT_HERSHEY_DUPLEX, 1, 2, 0);
            Rect textBox(box.x, box.y - 40, textSize.width + 10, textSize.height + 20);

            rectangle(*frame, textBox, color, cv::FILLED);
            putText(*frame, classString, Point(box.x + 5, box.y - 10), FONT_HERSHEY_DUPLEX, 1, Scalar(0, 0, 0), 2, 0);
        }

        // saveDetectionsToFile(output, *frame);

        return frame;
    }

    void saveDetectionsToFile(const vector<Detection>& detections, const Mat& frame) {
        json frameJson;
        for (const auto& detection : detections) {
            json detectionJson;
            detectionJson["class"] = detection.className;
            detectionJson["confidence"] = detection.confidence;
            detectionJson["box"] = {
                {"x", detection.box.x},
                {"y", detection.box.y},
                {"width", detection.box.width},
                {"height", detection.box.height}
            };
            frameJson.push_back(detectionJson);
        }
        
        // string jsonString = frameJson.dump();

        // ofstream outputFile(
        //     outputFilePath + 
        //     to_string(frameCounter) + 
        //     "_avc1_" + 
        //     to_string(frame.rows) + 
        //     "p.json"
        // );
        // if (outputFile.is_open()) {
        //     outputFile << jsonString; // Pretty print with 4 spaces indentation
        //     outputFile.close();
        // } else {
        //     cerr << "Failed to open output file: " << outputFilePath << endl;
        // }

        // ofstream sizeFile(
        //     "./traces/result_sizes_avc1_" + to_string(frame.rows) + "p.csv", 
        //     ios::app
        // );
        // if (sizeFile.is_open()) {
        //     sizeFile << jsonString.size() << endl;
        //     sizeFile.close();
        // } else {
        //     cerr << "Failed to open size file: " << outputFilePath << "sizes.txt" << endl;
        // }

        frameCounter++;
    }

private:
    string PROJECT_BASE_PATH;
    Size MODEL_SIZE;
    Inference inf;

    int frameCounter = 0;      // Tracks the current frame number
    string outputFilePath;           // Path to the output JSON file

};