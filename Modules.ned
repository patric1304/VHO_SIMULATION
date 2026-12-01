//
// Simple modules of the VHO model. Behaviour is in the .cc file with the same name.
//

//
// gen: data generator. Creates OMNeT++ messages ('files') at certain time
// intervals. File lengths are in bits; the default is the 200 kB file of the
// paper, 1696480 bits including headers.
//
simple Gen
{
    parameters:
        volatile double interArrivalTime @unit(s) = default(exponential(60s));
        volatile int fileLength = default(1696480);   // [bits]
        int maxFiles = default(-1);                   // -1 = no limit
        @display("i=block/source");
    gates:
        output out;
}

//
// svr: server. Stores in a queue the files created by gen and transmits one
// file at a time on the sub-network chosen by alg. dest informs it when a file
// has been completely transmitted, so that it can transmit the next file.
//
simple Svr
{
    parameters:
        @display("i=block/queue;q=queue");
    gates:
        input in;        // from gen
        input destIn;    // from dest: "file completely transmitted"
        input algIn;     // from alg: chosen network
        output algOut;   // to alg: selection request / file done
        output out[];    // to the sub-networks
}

//
// alg: the algorithm that selects the sub-network for each file.
//   "random" - random cell selection (each network with equal probability)
//   "cs"     - consumer surplus algorithm (paper, section III-A)
//
simple Alg
{
    parameters:
        string algorithm = default("random");    // "random" or "cs"

        // --- consumer surplus parameters (only used when algorithm = "cs") ---
        // Rate advertised by each network, used while there are no measured
        // delays yet. 384 kb/s = highest UMTS rate of a MS (course slide 36).
        string advertisedRates = default("384 384");   // [kbps], one per network
        string prices = default("1 1");                // cost per Mbit, one per network
        double utilityMax = default(30);               // paper: maximum utility 30
        double tc1 @unit(s) = default(5s);             // end of the satisfaction zone
        double tc2 @unit(s) = default(10s);            // maximum tolerated delay (paper: 10 s)
        @display("i=block/dispatch");
    gates:
        input in;
        output out;
}

//
// dest: sink. Collects statistics, deletes the messages and informs the
// server that the file has been completely transmitted.
//
simple Dest
{
    parameters:
        double toleratedDelay @unit(s) = default(10s);  // paper: a 'late file' exceeds 10 s
        @display("i=block/sink");
    gates:
        input in[];
        output svrOut;
}

//
// datbuffer: stores the file that is going to be transmitted on this
// sub-network. Hands one file at a time to dlay; a partially sent file that
// comes back from loop is put in front, so a file is sent completely before
// the next one.
//
simple Datbuffer
{
    parameters:
        @display("i=block/buffer;q=queue");
    gates:
        input in;        // new files from svr
        input loopIn;    // file returned by loop (or "fileSent" notice)
        output out;      // to dlay
}

//
// dlay: models the delay of one IP packet in this sub-network:
//     delay_IP = length_IP_packet / (1000 * transfer_rate)
// (length in bits, transfer_rate in kb/s). transfer_rate is the minimum between
// the capacity left in the cell (genLoadCond) and the rate allowed by the radio
// conditions (genRadioCond); it stays unchanged during one IP packet.
//
simple Dlay
{
    parameters:
        int ipPacketLength = default(8000);                 // [bits] 1000 bytes, as in the paper
        double minTransferRate @unit(kbps) = default(8kbps); // paper: user is never dropped, gets at least 8 kb/s
        @display("i=block/delay");
    gates:
        input in;
        input loadIn;
        input radioIn;
        output out;
}

//
// loop: each time the file arrives, its length is decreased with the length
// of an IP packet. When it reaches zero the file has been completely
// transmitted and goes to dest; otherwise it goes back to datbuffer.
//
simple Loop
{
    parameters:
        @display("i=block/circle");
    gates:
        input in;
        output back;     // to datbuffer: next IP packet / "fileSent"
        output out;      // to dest
}

//
// genLoadCond: load conditions generator for a UMTS cell (course slide 36).
// At random intervals a MS enters or leaves the cell: the load changes with one
// of the UMTS transfer rates, positive (MS enters) or negative (MS leaves),
// without exceeding the maximum capacity of the cell (and without going below 0).
//
// We avoid the situation when the cell runs out of resources: the other MSs
// can use at most (capacity - minFreeCapacity), so the modelled MS always has
// at least minFreeCapacity (default: 32 kb/s, the smallest UMTS rate).
// Set minFreeCapacity = 0kbps to let the load reach the full capacity.
//
simple GenLoadCond
{
    parameters:
        double capacity @unit(kbps);
        double initialLoad @unit(kbps);
        double minFreeCapacity @unit(kbps) = default(32kbps);
        volatile double changeInterval @unit(s) = default(exponential(20s));  // course: "several tens of seconds"
        string loadChanges = default("-384 -320 -256 -192 -128 -112 -96 -80 -64 -48 -32 32 48 64 80 96 112 128 192 256 320 384"); // [kbps]
        @display("i=block/cogwheel");
    gates:
        output out;
}

//
// genRadioCond: radio conditions generator for a UMTS cell (course slide 36).
// Randomly generates one of the UMTS transfer rates; this is the rate the
// modelled MS could get with the current radio conditions.
// Radio conditions change more often than the cell load.
//
simple GenRadioCond
{
    parameters:
        volatile double changeInterval @unit(s) = default(0.4s);
        string transferRates = default("32 48 64 80 96 112 128 192 256 320 384"); // [kbps]
        @display("i=block/cogwheel");
    gates:
        output out;
}
