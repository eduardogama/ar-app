#pragma once

#include <iostream>
#include <memory>  // Add this line to include the shared_ptr definition
#include <fstream> // Add this line to include the ofstream definition

#include "common/stage.h"
#include "common/rtp_port.h"
#include "common/types.h"


using namespace std;
using namespace types;


class Renderer : public PipelineStage {
public:
    Renderer() : iter(0) 
    {}

    Renderer(shared_ptr<RtpPort> session, bool isBlocking = false)
        : session(session), 
        isBlocking(isBlocking), 
        serData(nullptr), 
        serDataSize(0), 
        serVector(nullptr), 
        serVectorSize(0)
    {
        ofstream file;
        file.open("./logs/round_frame.log", ios::app); // Open in append mode
        file.close();
    }

    ~Renderer()
    {}

    void DeserializeResults(uint8_t *serData, uint32_t serDataSize) 
    {
        uint8_t *ptr = serData;

        // Read sequence number
        seq = *reinterpret_cast<uint32_t*>(ptr);
        ptr += sizeof(uint32_t);

        // Read timestamp
        ts = *reinterpret_cast<double*>(ptr);
        ptr += sizeof(double);

        // Read data size
        dataSize = *reinterpret_cast<uint32_t*>(ptr);
        ptr += sizeof(uint32_t);

        WriteFrameToFile("./logs/round_frame.log");

        string buffer(reinterpret_cast<char*>(ptr), dataSize);
        stringstream ss(buffer);
        string line;

        while (getline(ss, line, '\n')) {
            receivedObjects.push_back(Detection::deserialize(line));
        }
    }

    void DrawDetections(Mat &frame, vector<Detection> &detections)
    {
        for (const Detection& detection : detections) {
            Rect box = detection.box;
            Scalar color = detection.color;

            rectangle(frame, box, color, 2);

            string classString = detection.className + ' ' + to_string(detection.confidence).substr(0, 4);
            Size textSize = cv::getTextSize(classString, FONT_HERSHEY_DUPLEX, 1, 2, 0);
            Rect textBox(box.x, box.y - 40, textSize.width + 10, textSize.height + 20);

            rectangle(frame, textBox, color, FILLED);
            putText(
                frame, 
                classString, 
                Point(box.x + 5, box.y - 10), 
                FONT_HERSHEY_DUPLEX, 
                1, 
                Scalar(0, 0, 0), 
                2, 
                0
            );
        }

        return;
    }

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        if (!session) {
            return frame;
        }

        if (session->receiveMsg(isBlocking, serData, serDataSize)) {
            
            DeserializeResults(serData, serDataSize);
            
            if (!receivedObjects.empty()) {
                DrawDetections(*frame, receivedObjects);
            }

            receivedObjects.clear();
        }

        if (serData != nullptr) {
            delete[] serData;
            serData = nullptr;
        }

        debug_print("Received RTP msg: seq(%u), ts(%f)", seq, ts);
        
        return frame;
    }

private:
    void WriteFrameToFile(const string &filename) {
        ofstream file;
        file.open(filename, ios::app); // Open in append mode
        if (file.is_open()) {
            file << fixed << seq << " " << ((double) getNow() - ts) << endl;
            file.close();
        } else {
            cerr << "Unable to open file: " << filename << endl;
        }
    }

    uint8_t *serData;
    uint32_t serDataSize;
    int iter;

    shared_ptr<RtpPort> session;
    bool isBlocking;

    uint8_t *serVector;
    uint32_t serVectorSize;

    vector<Detection> receivedObjects;
    uint32_t seq, dataSize;
    double ts;
};