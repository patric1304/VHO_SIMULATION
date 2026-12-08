//
// Messages of the VHO model. A 'file' is one message; loop decreases its
// length by one IP packet each time it passes.
//
namespace vho;

//
// A 'file' created by gen. It can model a real file, an IP packet or a WWW page.
// All lengths are in bits.
//
message VhoFile
{
    int fileId;
    int64_t fileLength;      // total length of the file [bits]
    int64_t remaining;       // bits not transmitted yet
    int64_t packetLength;    // length of the IP packet currently being sent [bits] (set by dlay)
    int numPackets;          // IP packets transmitted so far
    int networkIndex = -1;   // sub-network chosen by alg (0 = network1, 1 = network2)
    simtime_t genTime;       // moment when gen created the file
    simtime_t sendTime;      // moment when svr sent the file into a sub-network
}

//
// svr -> alg: "on which sub-network should I send the next file?"
//
message SelRequest
{
    int numNetworks;
    int64_t fileLength;      // [bits]
}

//
// alg -> svr: the chosen sub-network.
//
message SelReply
{
    int networkIndex;
}

//
// dest -> svr: a file has been completely transmitted, so the server can
// transmit the next file.
//
message FileDone
{
    int networkIndex;
    int64_t fileLength;      // [bits]
    simtime_t transferDelay; // time from svr to dest
}

//
// genLoadCond / genRadioCond -> dlay: new load or radio condition.
//   from genLoadCond:  capacity still available in the cell [kbps]
//   from genRadioCond: possible transfer rate given by the radio link [kbps]
//
message CondUpdate
{
    double value;            // [kbps]
}
