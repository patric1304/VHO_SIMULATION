//
// dest: the sink (see Modules.ned).
//
// Statistics, per sub-network and in total:
//   - file transfer delay: from svr to dest (time spent in the sub-network);
//     this is the 'file delay' of the paper (Fig. 4)
//   - total file delay: from gen to dest (includes the waiting time in svr)
//   - late files: files whose transfer delay exceeds toleratedDelay
//     (paper Fig. 5; a late file is still accepted, only counted)
//
#include <omnetpp.h>
#include <string>
#include <vector>
#include "VhoMessages_m.h"

using namespace omnetpp;

namespace vho {

class Dest : public cSimpleModule
{
  private:
    simtime_t toleratedDelay;
    int numNetworks = 0;
    std::vector<std::string> labels;          // "network1", "network2"
    std::vector<cStdDev> transferDelay;       // per network
    std::vector<cStdDev> totalDelay;          // per network
    std::vector<long> lateFiles;              // per network
    std::vector<cOutVector *> delayVectors;   // per network
    cStdDev allTransferDelay;
    long allLateFiles = 0;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

  public:
    virtual ~Dest() override { for (auto v : delayVectors) delete v; }
};

Define_Module(Dest);

void Dest::initialize()
{
    toleratedDelay = par("toleratedDelay");
    numNetworks = gateSize("in");
    for (int i = 0; i < numNetworks; i++) {
        // name of the sub-network connected to in[i], e.g. "network1"
        std::string label = gate("in", i)->getPreviousGate()->getOwnerModule()->getFullName();
        labels.push_back(label);
        transferDelay.emplace_back((label + ".fileDelay").c_str());
        totalDelay.emplace_back((label + ".totalFileDelay").c_str());
        lateFiles.push_back(0);
        delayVectors.push_back(new cOutVector((label + ".fileDelay").c_str()));
    }
    allTransferDelay.setName("fileDelay");
    WATCH(allLateFiles);
}

void Dest::handleMessage(cMessage *msg)
{
    VhoFile *file = check_and_cast<VhoFile *>(msg);
    int i = msg->getArrivalGate()->getIndex();

    simtime_t transfer = simTime() - file->getSendTime();
    simtime_t total = simTime() - file->getGenTime();
    bool late = transfer > toleratedDelay;

    EV << "dest: " << file->getName() << " (" << file->getFileLength() << " bits, "
       << file->getNumPackets() << " IP packets) arrived from " << labels[i]
       << ", file delay " << transfer << " s" << (late ? " -> LATE" : "") << "\n";

    transferDelay[i].collect(transfer);
    totalDelay[i].collect(total);
    delayVectors[i]->record(transfer);
    allTransferDelay.collect(transfer);
    if (late) {
        lateFiles[i]++;
        allLateFiles++;
    }

    // inform the server that the file has been completely transmitted
    FileDone *done = new FileDone("fileDone");
    done->setNetworkIndex(file->getNetworkIndex());
    done->setFileLength(file->getFileLength());
    done->setTransferDelay(transfer);
    send(done, "svrOut");

    delete file;
}

void Dest::finish()
{
    for (int i = 0; i < numNetworks; i++) {
        long n = transferDelay[i].getCount();
        recordScalar((labels[i] + ".files").c_str(), n);
        recordScalar((labels[i] + ".lateFiles").c_str(), lateFiles[i]);
        recordScalar((labels[i] + ".lateFilesPercent").c_str(), n > 0 ? 100.0 * lateFiles[i] / n : 0.0);
        transferDelay[i].record();
        totalDelay[i].record();

        EV_INFO << labels[i] << ": " << n << " files, mean file delay "
                << (n > 0 ? transferDelay[i].getMean() : 0.0) << " s, late files "
                << lateFiles[i] << "\n";
    }
    long n = allTransferDelay.getCount();
    recordScalar("files", n);
    recordScalar("lateFilesPercent", n > 0 ? 100.0 * allLateFiles / n : 0.0);
    allTransferDelay.record();
}

} // namespace vho
