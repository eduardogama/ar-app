#ifndef IOCOMM_H
#define IOCOMM_H

#include <uvgrtp/lib.hh>

#include "common/inference.h"



using namespace std;



class RTPSender
{
public:
    RTPSender() 
    : stream(nullptr), 
      SND_BUF_SIZE(20 * 1000 * 1000), 
      PKT_MAX_DELAY(500)
    {}

    RTPSender(std::string addr, int sendEvenPort) 
    : SND_BUF_SIZE(20 * 1000 * 1000), 
      PKT_MAX_DELAY(500)
    {
        init(addr, sendEvenPort);
    }

    ~RTPSender()
    {}

    void init(std::string addr, int sendEvenPort)
    {
        rtpSession = rtpContext.create_session(addr);
        if (rtpSession == nullptr)
        {
            debug_print("fail to create rtpSession");
            return;
        }

        stream = rtpSession->create_stream(
            sendEvenPort, 
            RTP_FORMAT_GENERIC, 
            RCE_FRAGMENT_GENERIC | RCE_SEND_ONLY
        );

        if (stream == nullptr)
        {
            debug_print("fail to create rtpStream");
            return;
        }

        stream->configure_ctx(RCC_UDP_SND_BUF_SIZE, SND_BUF_SIZE);
        stream->configure_ctx(RCC_PKT_MAX_DELAY, PKT_MAX_DELAY);
    }

    void close()
    {
        if (stream != nullptr)
            rtpSession->destroy_stream(stream);
        if (rtpSession != nullptr)
            rtpContext.destroy_session(rtpSession);

        stream = nullptr;
        rtpSession = nullptr;
    }

    bool sendMsg(uint8_t *data, uint32_t size)
    {
        if (stream->push_frame(data, size, RTP_NO_FLAGS) != RTP_OK)
        {
            debug_print("RTP push_frame failed..");
            return false;
        }        
        
        debug_print("RTP push_frame success..  size(%d)", size);
        return true;
    }

    RTPSender& operator=(const RTPSender& other)
    {
        if (this != &other) {
            rtpContext = other.rtpContext;
            rtpSession = other.rtpSession;
            stream = other.stream;
        }
        return *this;
    }

private:
    uvg_rtp::context rtpContext;
    uvg_rtp::session *rtpSession;
    uvg_rtp::media_stream *stream;

    const int SND_BUF_SIZE;
    const int PKT_MAX_DELAY;
};

class RTPReceiver
{
public:
    RTPReceiver() 
    : rtpSession(nullptr), 
      stream(nullptr), 
      SND_BUF_SIZE(10 * 1000 * 1000), 
      PKT_MAX_DELAY(500)
    {}

    RTPReceiver(std::string addr, int recvEvenPort)
    : SND_BUF_SIZE(10 * 1000 * 1000), 
      PKT_MAX_DELAY(500)
    {
        init(addr, recvEvenPort);
    }

    ~RTPReceiver()
    {}

    void init(std::string addr, int recvEvenPort)
    {
        rtpSession = rtpContext.create_session(addr);
        if (rtpSession == nullptr)
        {
            debug_print("fail to create rtpSession");
            return;
        }

        stream = rtpSession->create_stream(recvEvenPort, RTP_FORMAT_GENERIC, RCE_FRAGMENT_GENERIC | RCE_RECEIVE_ONLY);
        if (stream == nullptr)
        {
            debug_print("fail to create rtpStream");
            return;
        }

        stream->configure_ctx(RCC_UDP_RCV_BUF_SIZE, SND_BUF_SIZE);
        stream->configure_ctx(RCC_PKT_MAX_DELAY, PKT_MAX_DELAY);
    }

    void close()
    {
        if (stream != nullptr)
            rtpSession->destroy_stream(stream);
        if (rtpSession != nullptr)
            rtpContext.destroy_session(rtpSession);

        stream = nullptr;
        rtpSession = nullptr;
    }
    
    bool receiveMsg(uint8_t *&outBuffer, uint32_t &outSize, bool inBlock)
    {
        uvg_rtp::frame::rtp_frame *frame = nullptr;

        if (outBuffer != nullptr) {
            delete outBuffer;
            outBuffer = nullptr;
        }

        if (inBlock) {
            frame = stream->pull_frame();
        } else {
            frame = stream->pull_frame(1);
        }

        if (frame != nullptr) {
            outSize = frame->payload_len;
            outBuffer = std::move(frame->payload);

            return true;
        }

        return false;
    }

    bool sendMsg(uint8_t *data, uint32_t size, std::string addr, int port)
    {
        if (senders.find(addr) == senders.end()) {
            senders[addr] = std::make_unique<RTPSender>(addr, port);
        }

        return senders[addr]->sendMsg(data, size);
    }
    

private:
    uvg_rtp::context rtpContext;
    uvg_rtp::session *rtpSession;
    uvg_rtp::media_stream *stream;

    mutable std::unordered_map<string, std::unique_ptr<RTPSender>> senders;

    const int SND_BUF_SIZE;
    const int PKT_MAX_DELAY;
};

class UDPReceiver
{
public:
    UDPReceiver()
    {}

    ~UDPReceiver()
    {}

private:
    
};

#endif // IOCOMM_H