//
// genLoadCond: load conditions generator of a UMTS cell (see Modules.ned).
//
// Course, slide "The model of an UMTS cell":
//   - the cell has a maximum capacity (1 Mb/s) and starts from an initial load
//   - at intervals of several tens of seconds a MS enters or leaves the cell,
//     so the cell load increases or decreases with one of the UMTS rates
//     {32, ..., 384} kb/s, without exceeding the maximum capacity
//   - the remaining capacity may be allocated to the modelled MS
//
// The array 'loadChanges' holds those rates with + (MS enters) and
// - (MS leaves). A change that would take the load above the allowed maximum
// (cell full) or below 0 (no such MS in the cell) does not happen.
//
// To avoid the case when the cell runs out of resources, the allowed maximum
// is at most capacity - minFreeCapacity: the modelled MS always keeps some capacity.
// The load stays between minLoad and maxLoad (set by the scenario).
//
#include <omnetpp.h>
#include <vector>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class GenLoadCond : public cSimpleModule
{
  private:
    cMessage *timer = nullptr;
    double capacity = 0;          // [kbps]
    double minLoad = 0;           // [kbps] lowest load allowed (scenario)
    double maxLoad = 0;           // [kbps] highest load allowed (scenario)
    double load = 0;              // [kbps] capacity used by the other MSs in the cell
    std::vector<double> loadChanges;
    bool first = true;

    long acceptedChanges = 0, rejectedChanges = 0;
    double loadTimeIntegral = 0;  // for the time-average of the load
    simtime_t lastChange;
    cOutVector loadVector;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
    void sendAvailableCapacity();

  public:
    virtual ~GenLoadCond() override { cancelAndDelete(timer); }
};

Define_Module(GenLoadCond);

void GenLoadCond::initialize()
{
    capacity = par("capacity");
    minLoad = par("minLoad");
    maxLoad = par("maxLoad");
    load = par("initialLoad");
    loadChanges = cStringTokenizer(par("loadChanges").stringValue()).asDoubleVector();
    if (capacity <= 0 || maxLoad > capacity - par("minFreeCapacity").doubleValue())
        throw cRuntimeError("genLoadCond: need capacity > 0 and maxLoad <= capacity - minFreeCapacity");
    if (minLoad < 0 || load < minLoad || load > maxLoad)
        throw cRuntimeError("genLoadCond: need 0 <= minLoad <= initialLoad <= maxLoad");
    if (loadChanges.empty())
        throw cRuntimeError("genLoadCond: loadChanges is empty");

    loadVector.setName("cellLoad");
    lastChange = simTime();
    WATCH(load);
    WATCH(acceptedChanges);
    WATCH(rejectedChanges);

    timer = new cMessage("loadChange");
    scheduleAt(simTime(), timer);   // announce the initial load to dlay at t=0
}

void GenLoadCond::handleMessage(cMessage *msg)
{
    ASSERT(msg == timer);

    if (first) {
        first = false;
        loadVector.record(load);
        sendAvailableCapacity();
    }
    else {
        double change = loadChanges[intuniform(0, loadChanges.size() - 1)];
        double newLoad = load + change;
        if (newLoad >= minLoad && newLoad <= maxLoad) {
            loadTimeIntegral += load * (simTime() - lastChange).dbl();
            lastChange = simTime();
            load = newLoad;
            acceptedChanges++;
            loadVector.record(load);
            EV << "genLoadCond: " << (change > 0 ? "a MS entered the cell" : change < 0 ? "a MS left the cell" : "no change")
               << " (" << change << " kbps), load " << load << " / " << capacity << " kbps\n";
            sendAvailableCapacity();
        }
        else {
            rejectedChanges++;
            EV << "genLoadCond: change " << change << " kbps ignored (load would be "
               << newLoad << ", allowed " << minLoad << ".." << maxLoad << " kbps)\n";
        }
    }

    scheduleAt(simTime() + par("changeInterval").doubleValue(), timer);
}

void GenLoadCond::sendAvailableCapacity()
{
    CondUpdate *update = new CondUpdate("availableCapacity");
    update->setValue(capacity - load);
    send(update->dup(), "advOut");   // the cell advertises its free capacity
    send(update, "out");
}

void GenLoadCond::finish()
{
    loadTimeIntegral += load * (simTime() - lastChange).dbl();
    double duration = simTime().dbl();
    recordScalar("meanCellLoad", duration > 0 ? loadTimeIntegral / duration : load);
    recordScalar("acceptedLoadChanges", acceptedChanges);
    recordScalar("rejectedLoadChanges", rejectedChanges);
}

} // namespace vho
