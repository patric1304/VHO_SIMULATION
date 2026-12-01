//
// alg: the network selection algorithm (see Modules.ned).
//
// "random": random cell selection, every network with the same probability.
//
// "cs": consumer surplus algorithm (Ormond et al., as described in section
// III-A of the paper). For each candidate network:
//   - predicted rate = weighted average of the rates measured for the last
//     five files sent on that network; weights 5, 10, 15, 20, 30 from the oldest
//     to the newest file. With no measurements yet, the advertised rate is used.
//   - predicted delay = fileLength / predicted rate
//   - utility U: utilityMax if delay <= tc1, 0 if delay >= tc2, linear between
//   - cost C = price * fileLength (price per Mbit)
//   - consumer surplus = U - C
// The network with the biggest surplus is chosen (ties: the one with the
// higher predicted rate).
//
#include <omnetpp.h>
#include <deque>
#include <vector>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Alg : public cSimpleModule
{
  private:
    enum Algorithm { RANDOM, CONSUMER_SURPLUS };
    Algorithm algorithm = RANDOM;

    static constexpr int HISTORY = 5;
    const double weights[HISTORY] = {5, 10, 15, 20, 30};   // oldest ... newest

    std::vector<double> advertisedRates;          // [kbps]
    std::vector<double> prices;                   // per Mbit
    double utilityMax = 30;
    double tc1 = 5, tc2 = 10;                     // [s]
    std::vector<std::deque<double>> history;      // measured rates [kbps], oldest first
    std::vector<long> timesChosen;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

    int selectNetwork(int numNetworks, int64_t fileLength);
    int consumerSurplus(int numNetworks, int64_t fileLength);
    double predictedRate(int network) const;
    double utility(double delay) const;
};

Define_Module(Alg);

void Alg::initialize()
{
    std::string name = par("algorithm").stdstringValue();
    if (name == "random")
        algorithm = RANDOM;
    else if (name == "cs")
        algorithm = CONSUMER_SURPLUS;
    else
        throw cRuntimeError("alg: unknown algorithm '%s' (use \"random\" or \"cs\")", name.c_str());

    advertisedRates = cStringTokenizer(par("advertisedRates").stringValue()).asDoubleVector();
    prices = cStringTokenizer(par("prices").stringValue()).asDoubleVector();
    utilityMax = par("utilityMax");
    tc1 = par("tc1");
    tc2 = par("tc2");
    if (tc1 >= tc2)
        throw cRuntimeError("alg: tc1 must be smaller than tc2");
}

void Alg::handleMessage(cMessage *msg)
{
    if (SelRequest *request = dynamic_cast<SelRequest *>(msg)) {
        int numNetworks = request->getNumNetworks();
        int index = selectNetwork(numNetworks, request->getFileLength());
        delete request;

        SelReply *reply = new SelReply("selReply");
        reply->setNetworkIndex(index);
        send(reply, "out");
    }
    else if (FileDone *done = dynamic_cast<FileDone *>(msg)) {
        // measured rate of this file on its network
        int index = done->getNetworkIndex();
        double delay = done->getTransferDelay().dbl();
        if (index >= 0 && index < (int)history.size() && delay > 0) {
            double rate = done->getFileLength() / 1000.0 / delay;   // [kbps]
            history[index].push_back(rate);
            if ((int)history[index].size() > HISTORY)
                history[index].pop_front();
        }
        delete done;
    }
    else {
        throw cRuntimeError("alg: unexpected message '%s'", msg->getName());
    }
}

int Alg::selectNetwork(int numNetworks, int64_t fileLength)
{
    if ((int)history.size() < numNetworks) {
        history.resize(numNetworks);
        timesChosen.resize(numNetworks, 0);
    }

    int index;
    if (algorithm == RANDOM) {
        index = intuniform(0, numNetworks - 1);
        EV << "alg (random): chose network" << index + 1 << "\n";
    }
    else {
        index = consumerSurplus(numNetworks, fileLength);
    }
    timesChosen[index]++;
    return index;
}

int Alg::consumerSurplus(int numNetworks, int64_t fileLength)
{
    if ((int)advertisedRates.size() < numNetworks || (int)prices.size() < numNetworks)
        throw cRuntimeError("alg: advertisedRates and prices need one value per network (%d)", numNetworks);

    int best = -1;
    double bestSurplus = 0, bestRate = 0;
    for (int i = 0; i < numNetworks; i++) {
        double rate = predictedRate(i);                     // [kbps]
        double delay = fileLength / 1000.0 / rate;          // [s]
        double cost = prices[i] * fileLength / 1e6;
        double surplus = utility(delay) - cost;
        EV << "alg (cs): network" << i + 1 << " predicted rate " << rate << " kbps, delay "
           << delay << " s, utility " << utility(delay) << ", cost " << cost
           << ", surplus " << surplus << "\n";
        if (best < 0 || surplus > bestSurplus + 1e-9
                || (std::fabs(surplus - bestSurplus) <= 1e-9 && rate > bestRate)) {
            best = i;
            bestSurplus = surplus;
            bestRate = rate;
        }
    }
    EV << "alg (cs): chose network" << best + 1 << "\n";
    return best;
}

double Alg::predictedRate(int network) const
{
    const std::deque<double>& h = history[network];
    if (h.empty())
        return advertisedRates[network];

    // the k stored values get the k newest weights
    int k = h.size();
    double sum = 0, weightSum = 0;
    for (int j = 0; j < k; j++) {
        double w = weights[HISTORY - k + j];
        sum += w * h[j];
        weightSum += w;
    }
    return sum / weightSum;
}

double Alg::utility(double delay) const
{
    if (delay <= tc1)
        return utilityMax;
    if (delay >= tc2)
        return 0;
    return utilityMax * (tc2 - delay) / (tc2 - tc1);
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
