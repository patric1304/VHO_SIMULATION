//
// datbuffer: data buffer of a sub-network (see Modules.ned).
//
#include <omnetpp.h>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Datbuffer : public cSimpleModule
{
  private:
    cQueue queue;
    bool busy = false;   // a file is in dlay/loop (one IP packet in transfer)

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
};

Define_Module(Datbuffer);

void Datbuffer::initialize()
{
    queue.setName("queue");
    WATCH(busy);
}

void Datbuffer::handleMessage(cMessage *msg)
{
    if (msg->getArrivalGate() == gate("loopIn")) {
        busy = false;
        if (VhoFile *file = dynamic_cast<VhoFile *>(msg)) {
            // file not finished yet: it goes first, so that it is sent completely
            if (queue.isEmpty())
                queue.insert(file);
            else
                queue.insertBefore(queue.front(), file);
        }
        else {
            delete msg;   // "fileSent": loop has sent the file to dest
        }
    }
    else {
        VhoFile *file = check_and_cast<VhoFile *>(msg);
        EV << "datbuffer: stored " << file->getName() << "\n";
        queue.insert(file);
    }

    if (!busy && !queue.isEmpty()) {
        send(check_and_cast<cMessage *>(queue.pop()), "out");
        busy = true;
    }
}

} // namespace vho
