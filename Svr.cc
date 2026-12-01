//
// svr: the server (see Modules.ned).
//
// For every file: take it from the queue, ask alg which sub-network to use,
// send the file there, then wait until dest says the file has arrived before
// sending the next one. The whole file is sent on the same network.
//
#include <omnetpp.h>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Svr : public cSimpleModule
{
  private:
    cQueue queue;
    VhoFile *pending = nullptr;  // file taken from the queue, waiting for alg's decision
    bool busy = false;           // a file is being transmitted on one of the sub-networks
    long filesDispatched = 0;

    cOutVector queueLengthVector;
    cStdDev waitingTimeStats;    // time spent by a file in the svr queue

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
    void tryDispatch();

  public:
    virtual ~Svr() override { delete pending; }
};

Define_Module(Svr);

void Svr::initialize()
{
    queue.setName("queue");
    queueLengthVector.setName("queueLength");
    waitingTimeStats.setName("waitingTime");
    WATCH(busy);
    WATCH(filesDispatched);
}

void Svr::handleMessage(cMessage *msg)
{
    if (VhoFile *file = dynamic_cast<VhoFile *>(msg)) {
        // new file from gen
        file->setTimestamp();   // moment it entered the queue
        queue.insert(file);
        queueLengthVector.record(queue.getLength());
        EV << "svr: stored " << file->getName() << ", queue length " << queue.getLength() << "\n";
        tryDispatch();
    }
    else if (SelReply *reply = dynamic_cast<SelReply *>(msg)) {
        int index = reply->getNetworkIndex();
        delete reply;
        if (pending == nullptr)
            throw cRuntimeError("svr: got a network selection but no file is waiting");
        if (index < 0 || index >= gateSize("out"))
            throw cRuntimeError("svr: alg chose invalid network index %d", index);

        pending->setNetworkIndex(index);
        pending->setSendTime(simTime());
        EV << "svr: sending " << pending->getName() << " on "
           << gate("out", index)->getNextGate()->getOwnerModule()->getFullName() << "\n";
        send(pending, "out", index);
        pending = nullptr;
        busy = true;
        filesDispatched++;
    }
    else if (FileDone *done = dynamic_cast<FileDone *>(msg)) {
        // dest: the file has been completely transmitted, the server can send the next one.
        // Forward the notice to alg, so that it can learn the networks' transfer rates.
        busy = false;
        send(done, "algOut");
        tryDispatch();
    }
    else {
        throw cRuntimeError("svr: unexpected message '%s'", msg->getName());
    }
}

void Svr::tryDispatch()
{
    if (busy || pending != nullptr || queue.isEmpty())
        return;

    pending = check_and_cast<VhoFile *>(queue.pop());
    queueLengthVector.record(queue.getLength());
    waitingTimeStats.collect(simTime() - pending->getTimestamp());

    SelRequest *request = new SelRequest("selRequest");
    request->setNumNetworks(gateSize("out"));
    request->setFileLength(pending->getFileLength());
    send(request, "algOut");
}

void Svr::finish()
{
    recordScalar("filesDispatched", filesDispatched);
    recordScalar("filesLeftInQueue", queue.getLength());
    waitingTimeStats.record();
}

} // namespace vho
