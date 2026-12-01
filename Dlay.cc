//
// dlay: delay element of a sub-network (see Modules.ned).
//
// Course, slide "The model of a sub-network":
//     delay_IP = length_IP_packet / (1000 * transfer_rate)
// Course, slide "The model of an UMTS cell":
//     transfer_rate = min(capacity left for the MS, rate from genRadioCond)
// Paper, section III-B: when the cell is congested the user is not dropped,
// it still gets a minimum transfer rate (8 kb/s).
//
#include <omnetpp.h>
#include <algorithm>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Dlay : public cSimpleModule
{
  private:
    int64_t ipPacketLength = 8000;  // [bits]
    double minTransferRate = 8;     // [kbps]
    double availableCapacity = -1;  // [kbps] last value from genLoadCond
    double radioRate = -1;          // [kbps] last value from genRadioCond
    long packetsAtMinRate = 0;

    cOutVector transferRateVector;
    cStdDev transferRateStats;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
};

Define_Module(Dlay);

void Dlay::initialize()
{
    ipPacketLength = par("ipPacketLength").intValue();
    minTransferRate = par("minTransferRate");
    if (ipPacketLength <= 0 || minTransferRate <= 0)
        throw cRuntimeError("dlay: ipPacketLength and minTransferRate must be positive");
    transferRateVector.setName("transferRate");
    transferRateStats.setName("transferRate");
    WATCH(availableCapacity);
    WATCH(radioRate);
}

void Dlay::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        // the IP packet has been transmitted
        send(msg, "out");
        return;
    }

    if (msg->getArrivalGate() == gate("loadIn")) {
        availableCapacity = check_and_cast<CondUpdate *>(msg)->getValue();
        delete msg;
        return;
    }
    if (msg->getArrivalGate() == gate("radioIn")) {
        radioRate = check_and_cast<CondUpdate *>(msg)->getValue();
        delete msg;
        return;
    }

    VhoFile *file = check_and_cast<VhoFile *>(msg);
    if (availableCapacity < 0 || radioRate < 0)
        throw cRuntimeError("dlay: file arrived before the load/radio conditions were known");

    // transfer rate of the modelled MS, unchanged during this IP packet
    double rate = std::min(availableCapacity, radioRate);
    if (rate < minTransferRate) {
        rate = minTransferRate;
        packetsAtMinRate++;
    }

    // the last packet of a file can be shorter
    int64_t packet = std::min(ipPacketLength, file->getRemaining());
    double delay = packet / (1000.0 * rate);   // [s]
    file->setPacketLength(packet);

    transferRateVector.record(rate);
    transferRateStats.collect(rate);
    EV << "dlay: " << file->getName() << " IP packet of " << packet << " bits, available capacity "
       << availableCapacity << " kbps, radio " << radioRate << " kbps -> rate " << rate
       << " kbps, delay " << delay << " s\n";

    scheduleAt(simTime() + delay, file);
}

void Dlay::finish()
{
    transferRateStats.record();
    recordScalar("packetsAtMinRate", packetsAtMinRate);
}

} // namespace vho
