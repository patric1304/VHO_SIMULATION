//
// alg: the network selection algorithm (see Modules.ned).
//
#include <omnetpp.h>
#include <vector>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Alg : public cSimpleModule
{
  private:
    bool advertisedMode = true;
    std::vector<double> advertised;
    std::vector<long> timesChosen;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
    int chooseAdvertised(int numNetworks);
};

Define_Module(Alg);

void Alg::initialize()
{
    std::string name = par("algorithm").stdstringValue();
    if (name != "advertised" && name != "random")
        throw cRuntimeError("alg: unknown algorithm '%s' (use \"advertised\" or \"random\")", name.c_str());
    advertisedMode = (name == "advertised");
    advertised.assign(gateSize("advIn"), -1);
}

void Alg::handleMessage(cMessage *msg)
{
    if (msg->arrivedOn("advIn")) {
        advertised[msg->getArrivalGate()->getIndex()] = check_and_cast<CondUpdate *>(msg)->getValue();
        delete msg;
        return;
    }

    SelRequest *request = check_and_cast<SelRequest *>(msg);
    int numNetworks = request->getNumNetworks();
    delete request;

    if ((int)timesChosen.size() < numNetworks)
        timesChosen.resize(numNetworks, 0);
    int index;
    if (advertisedMode)
        index = chooseAdvertised(numNetworks);
    else {
        index = intuniform(0, numNetworks - 1);
        EV << "alg (random): chose network" << index + 1 << "\n";
    }
    timesChosen[index]++;

    SelReply *reply = new SelReply("selReply");
    reply->setNetworkIndex(index);
    send(reply, "out");
}

int Alg::chooseAdvertised(int numNetworks)
{
    if ((int)advertised.size() < numNetworks)
        throw cRuntimeError("alg: %d networks but only %d advertisement gates", numNetworks, (int)advertised.size());

    std::vector<int> best;
    for (int i = 0; i < numNetworks; i++) {
        EV << "alg (advertised): network" << i + 1 << " announces " << advertised[i] << " kbps free\n";
        if (best.empty() || advertised[i] > advertised[best[0]])
            best = {i};
        else if (advertised[i] == advertised[best[0]])
            best.push_back(i);
    }
    int index = best[intuniform(0, best.size() - 1)];
    EV << "alg (advertised): chose network" << index + 1 << "\n";
    return index;
}

void Alg::finish()
{
    for (int i = 0; i < (int)timesChosen.size(); i++) {
        char name[48];
        snprintf(name, sizeof(name), "network%d.timesChosen", i + 1);
        recordScalar(name, timesChosen[i]);
    }
}

} // namespace vho
