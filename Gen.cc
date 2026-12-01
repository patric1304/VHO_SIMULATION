//
// gen: the data generator (see Modules.ned).
//
#include <omnetpp.h>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Gen : public cSimpleModule
{
  private:
    cMessage *genTimer = nullptr;
    int numGenerated = 0;
    int maxFiles = -1;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

  public:
    virtual ~Gen() override { cancelAndDelete(genTimer); }
};

Define_Module(Gen);

void Gen::initialize()
{
    maxFiles = par("maxFiles");
    genTimer = new cMessage("genTimer");
    WATCH(numGenerated);
    scheduleAt(simTime() + par("interArrivalTime").doubleValue(), genTimer);
}

void Gen::handleMessage(cMessage *msg)
{
    ASSERT(msg == genTimer);

    int64_t length = par("fileLength").intValue();
    if (length <= 0)
        throw cRuntimeError("fileLength must be positive, got %" PRId64, length);

    char name[32];
    snprintf(name, sizeof(name), "file-%d", numGenerated);
    VhoFile *file = new VhoFile(name);
    file->setFileId(numGenerated);
    file->setFileLength(length);
    file->setRemaining(length);
    file->setGenTime(simTime());
    numGenerated++;

    EV << "gen: created " << name << ", length " << length << " bits\n";
    send(file, "out");

    if (maxFiles < 0 || numGenerated < maxFiles)
        scheduleAt(simTime() + par("interArrivalTime").doubleValue(), genTimer);
}

void Gen::finish()
{
    recordScalar("filesGenerated", numGenerated);
}

} // namespace vho
