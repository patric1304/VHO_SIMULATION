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
        output algOut;   // to alg: selection request
        output out[];    // to the sub-networks
}

//
// alg: the algorithm that selects the sub-network for each file.
//   "advertised" - every cell advertises its free capacity (capacity - load);
//                  the cell that announces the most free capacity is chosen
//   "random"     - random cell selection, each network with equal probability
//                  (kept as a reference)
//
simple Alg
{
    parameters:
        string algorithm = default("advertised");   // "advertised" or "random"
        @display("i=block/dispatch");
    gates:
        input in;        // from svr: selection request
        output out;      // to svr: chosen network
        input advIn[];   // from the cells: advertised free capacity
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
        int ipPacketLength = default(12000);                // [bits] L_IP = 1500 bytes x 8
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
//
// The load moves between minLoad and maxLoad. This is how a scenario sets a
// medium or a high load: with thousands of random changes over a long run,
// the initial load alone is soon forgotten.
//
simple GenLoadCond
{
    parameters:
        double capacity @unit(kbps);
        double initialLoad @unit(kbps);
        double minFreeCapacity @unit(kbps) = default(32kbps);
        double minLoad @unit(kbps) = default(0kbps);
        double maxLoad @unit(kbps) = default(capacity - minFreeCapacity);
        volatile double changeInterval @unit(s) = default(exponential(20s));  // course: "several tens of seconds"
        // a random number -4..4 picks the change: 0 -> 0, 1 -> 32, 2 -> 48, 3 -> 64, 4 -> 128 (and - for -1..-4)
        string loadChanges = default("-128 -64 -48 -32 0 32 48 64 128"); // [kbps]
        @display("i=block/cogwheel");
    gates:
        output out;      // to dlay: free capacity
        output advOut;   // the same value, advertised to alg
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
        // a random number 1..5 picks the max transfer rate: 1 -> 32, 2 -> 48, 3 -> 64, 4 -> 128, 5 -> 256
        string transferRates = default("32 48 64 128 256"); // [kbps]
        @display("i=block/cogwheel");
    gates:
        output out;
}
