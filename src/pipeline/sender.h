// TODO
#pragma once

#include <iostream>
#include <memory>  // Add this line to include the shared_ptr definition
#include <fstream> // Add this line to include the ofstream definition

#include "common/stage.h"
#include "common/rtp_port.h"
#include "common/types.h"



using namespace std;

class RTPSender : public PipelineStage {

public:
    RTPSender(string addr, int port) 
    : SND_BUF_SIZE(20 * 1000 * 1000), 
      PKT_MAX_DELAY(500)
    {
        init(addr, port);
    }

    ~RTPSender()
    {}

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        if (!session) {
            return frame;
        }
        
        return frame;
    }
    
private:

    void init(string addr, int port)
    {
        this->session = this->context.create_session(addr);
        if (this->session == nullptr) {
            debug_print("fail to create rtpSession");
            return;
        }

        stream = this->session->create_stream(
            port,
            RTP_FORMAT_GENERIC,
            RCE_SEND_ONLY
        );

        if (stream == nullptr) {
            debug_print("fail to create rtpStream");
            return;
        }

        stream->configure_ctx(RCC_UDP_SND_BUF_SIZE, 20 * 1000 * 1000);
    }

    bool sendMsg(uint8_t *data, uint32_t size)
    {
        if (this->stream->push_frame(data, size, RTP_NO_FLAGS) != RTP_OK)
        {
            debug_print("RTP push_frame failed..");
            return false;
        }
        
        debug_print("RTP push_frame success..");
        return true;
    }

    int iter;

    uvg_rtp::context context;
    uvg_rtp::session *session;
    uvg_rtp::media_stream *stream;

};