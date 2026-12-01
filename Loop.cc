//
// loop: decreases the file length with the length of an IP packet (see Modules.ned).
//
#include <omnetpp.h>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Loop : public cSimpleModule
{
  protected:
    virtual void handleMessage(cMessage *msg) override;
};

Define_Module(Loop);

void Loop::handleMessage(cMessage *msg)
{
    VhoFile *file = check_and_cast<VhoFile *>(msg);
    file->setRemaining(file->getRemaining() - file->getPacketLength());
    file->setNumPackets(file->getNumPackets() + 1);

    if (file->getRemaining() <= 0) {
        // completely transmitted: the file goes to dest
        EV << "loop: " << file->getName() << " completely sent (" << file->getNumPackets() << " IP packets)\n";
        send(file, "out");
        send(new cMessage("fileSent"), "back");   // datbuffer can send the next file
    }
    else {
        send(file, "back");   // next IP packet
    }
}

} // namespace vho
