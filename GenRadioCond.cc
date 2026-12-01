//
// genRadioCond: radio conditions generator of a UMTS cell (see Modules.ned).
//
// Course, slide "The model of an UMTS cell": the radio condition generator
// randomly generates one of the UMTS rates {32, ..., 384} kb/s, which limits
// the transfer rate of the modelled MS.
//
#include <omnetpp.h>
#include <vector>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class GenRadioCond : public cSimpleModule
{
  private:
    cMessage *timer = nullptr;
    std::vector<double> transferRates;   // [kbps]
    double currentRate = 0;
    cOutVector rateVector;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;

  public:
    virtual ~GenRadioCond() override { cancelAndDelete(timer); }
};

Define_Module(GenRadioCond);

void GenRadioCond::initialize()
{
    transferRates = cStringTokenizer(par("transferRates").stringValue()).asDoubleVector();
    if (transferRates.empty())
        throw cRuntimeError("genRadioCond: transferRates is empty");
    rateVector.setName("radioRate");
    WATCH(currentRate);

    timer = new cMessage("radioChange");
    scheduleAt(simTime(), timer);   // first radio condition at t=0
}

void GenRadioCond::handleMessage(cMessage *msg)
{
    ASSERT(msg == timer);

    currentRate = transferRates[intuniform(0, transferRates.size() - 1)];
    rateVector.record(currentRate);

    CondUpdate *update = new CondUpdate("radioRate");
    update->setValue(currentRate);
    send(update, "out");

    scheduleAt(simTime() + par("changeInterval").doubleValue(), timer);
}

} // namespace vho
