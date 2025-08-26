#ifndef INFERENCE_H
#define INFERENCE_H

// Cpp native
#include <fstream>
#include <vector>
#include <string>
#include <random>

// OpenCV / DNN / Inference
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/core/cuda.hpp>


#include "common/types.h"



using namespace std;


class Inference
{
public:
    Inference(
        const std::string &onnxModelPath, 
        const cv::Size2f &modelInputShape, 
        const std::string &classesTxtFile, 
        const bool &runWithCuda = true
    ) {
        modelPath = onnxModelPath;
        modelShape = modelInputShape;
        classesPath = classesTxtFile;
        cudaEnabled = runWithCuda;

        loadOnnxNetwork();
        loadClassesFromFile();
    }
    
    std::vector<types::Detection> runInference(const cv::Mat &modelInput)
    {
        // Run inference
        auto outputs = runNetworkInference(modelInput);

        // Parse network outputs
        auto [rows, dimensions, data, yolov8] = parseNetworkOutput(outputs[0]);

        // Extract detections
        auto [boxes, confidences, class_ids] = extractDetections(
            data, rows, dimensions, yolov8, modelInput
        );

        // Apply NMS and create final detections
        return createFinalDetections(boxes, confidences, class_ids);
    }

private:
    int count = 0;
    std::vector<cv::Mat> runNetworkInference(const cv::Mat &modelInput)
    {
        cv::Mat blob;
        cv::dnn::blobFromImage(modelInput, blob, 1.0/255.0, modelShape, cv::Scalar(), true, false);
        net.setInput(blob);
        
        std::vector<cv::Mat> outputs;
        net.forward(outputs, net.getUnconnectedOutLayersNames());
        return outputs;
    }
    
    struct NetworkOutput {
        int rows;
        int dimensions;
        float* data;
        bool isYolov8;
    };
    
    NetworkOutput parseNetworkOutput(cv::Mat &output)
    {
        int rows = output.size[1];
        int dimensions = output.size[2];
        bool yolov8 = dimensions > rows;
        
        if (yolov8) {
            std::swap(rows, dimensions);
            output = output.reshape(1, dimensions);
            cv::transpose(output, output);
        }
        
        return {rows, dimensions, reinterpret_cast<float*>(output.data), yolov8};
    }
    
    struct DetectionData {
        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> class_ids;
    };
    
    DetectionData extractDetections(float* data, int rows, int dimensions, 
                                   bool yolov8, const cv::Mat &modelInput)
    {
        const float x_factor = static_cast<float>(modelInput.cols) / modelShape.width;
        const float y_factor = static_cast<float>(modelInput.rows) / modelShape.height;
        
        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> class_ids;
        
        // Reserve space to avoid reallocations
        boxes.reserve(rows / 10);  // Estimate 10% detection rate
        confidences.reserve(rows / 10);
        class_ids.reserve(rows / 10);
        
        const int num_classes = static_cast<int>(classes.size());
        
        for (int i = 0; i < rows; ++i) {
            if (yolov8) {
                processYolov8Detection(data, confidences, class_ids, boxes, 
                                     x_factor, y_factor, num_classes);
            } else {
                processYolov5Detection(data, confidences, class_ids, boxes, 
                                     x_factor, y_factor, num_classes);
            }
            data += dimensions;
        }
        
        return {std::move(boxes), std::move(confidences), std::move(class_ids)};
    }
    
    void processYolov8Detection(float* data, std::vector<float> &confidences,
                               std::vector<int> &class_ids, std::vector<cv::Rect> &boxes,
                               float x_factor, float y_factor, int num_classes)
    {
        const float* classes_scores = data + 4;
        
        auto [max_score, class_id] = findMaxScore(classes_scores, num_classes);
        
        if (max_score > modelScoreThreshold) {
            confidences.push_back(max_score);
            class_ids.push_back(class_id);
            boxes.push_back(createBoundingBox(data, x_factor, y_factor));
        }
    }
    
    void processYolov5Detection(float* data, std::vector<float> &confidences,
                               std::vector<int> &class_ids, std::vector<cv::Rect> &boxes,
                               float x_factor, float y_factor, int num_classes)
    {
        const float confidence = data[4];
        
        if (confidence >= modelConfidenseThreshold) {
            const float* classes_scores = data + 5;
            
            auto [max_score, class_id] = findMaxScore(classes_scores, num_classes);
            
            if (max_score > modelScoreThreshold) {
                confidences.push_back(confidence);
                class_ids.push_back(class_id);
                boxes.push_back(createBoundingBox(data, x_factor, y_factor));
            }
        }
    }
    
    std::pair<float, int> findMaxScore(const float* scores, int num_classes)
    {
        float max_score = scores[0];
        int max_index = 0;
        
        for (int i = 1; i < num_classes; ++i) {
            if (scores[i] > max_score) {
                max_score = scores[i];
                max_index = i;
            }
        }
        
        return {max_score, max_index};
    }
    
    cv::Rect createBoundingBox(const float* data, float x_factor, float y_factor)
    {
        const float x = data[0];
        const float y = data[1];
        const float w = data[2];
        const float h = data[3];
        
        const int left = static_cast<int>((x - 0.5f * w) * x_factor);
        const int top = static_cast<int>((y - 0.5f * h) * y_factor);
        const int width = static_cast<int>(w * x_factor);
        const int height = static_cast<int>(h * y_factor);
        
        return cv::Rect(left, top, width, height);
    }
    
    std::vector<types::Detection> createFinalDetections(
        const std::vector<cv::Rect> &boxes,
        const std::vector<float> &confidences,
        const std::vector<int> &class_ids)
    {
        std::vector<int> nms_indices;
        cv::dnn::NMSBoxes(boxes, confidences, modelScoreThreshold, 
                         modelNMSThreshold, nms_indices);
        
        std::vector<types::Detection> detections;
        detections.reserve(nms_indices.size());
        
        // Move color generation outside the loop for better performance
        static thread_local std::mt19937 gen(std::random_device{}());
        static thread_local std::uniform_int_distribution<int> dis(100, 255);
        
        for (int idx : nms_indices) {
            types::Detection detection;
            detection.class_id = class_ids[idx];
            detection.confidence = confidences[idx];
            detection.color = cv::Scalar(dis(gen), dis(gen), dis(gen));
            detection.className = classes[detection.class_id];
            detection.box = boxes[idx];
            
            detections.push_back(std::move(detection));
        }
        
        return detections;
    }

    void loadClassesFromFile()
    {
        std::ifstream inputFile(classesPath);
        if (inputFile.is_open())
        {
            std::string classLine;
            while (std::getline(inputFile, classLine))
                classes.push_back(classLine);
            inputFile.close();
        }
    }
 
    void loadOnnxNetwork()
    {
        net = cv::dnn::readNetFromONNX(modelPath);
        if (cudaEnabled)
        {
            std::cout << "\nRunning on CUDA" << std::endl;
            net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
            net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
        }
        else
        {
            std::cout << "\nRunning on CPU" << std::endl;
            net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
        }
    }

    cv::Mat formatToSquare(const cv::Mat &source)
    {
        int col = source.cols;
        int row = source.rows;
        int _max = MAX(col, row);
        cv::Mat result = cv::Mat::zeros(_max, _max, CV_8UC3);
        source.copyTo(result(cv::Rect(0, 0, col, row)));
        return result;
    }


    std::string modelPath{};
    std::string classesPath{};
    bool cudaEnabled{};

    std::vector<std::string> classes{};
    cv::Size2f modelShape{};

    float modelConfidenseThreshold {0.25};
    float modelScoreThreshold      {0.45};
    float modelNMSThreshold        {0.50};

    bool letterBoxForSquare = true;

    cv::dnn::Net net;
};

#endif // INFERENCE_H
