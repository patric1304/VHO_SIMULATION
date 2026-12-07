//
// The model of a sub-network: course Lecture 8, slide "Example: the model of a
// sub-network" (datbuffer, dlay, loop, genLoadCond, genRadioCond), and paper
// Fig. 2. The cell itself is a UMTS cell (course slide "The model of an UMTS
// cell", paper section II-D).
//
//   datbuffer    - stores the file that is going to be transmitted
//   dlay         - delay of one IP packet:
//                    delay_IP = length_IP_packet / (1000 * transfer_rate)
//                  with transfer_rate = min(available cell capacity,
//                                           rate allowed by radio conditions)
//   loop         - decreases the file length with the length of an IP packet;
//                  when it reaches zero the file goes to dest, otherwise back
//                  to datbuffer for the next IP packet
//   genLoadCond  - load conditions generator (a MS enters / leaves the cell)
//   genRadioCond - radio conditions generator (quality of the radio link of
//                  the modelled MS)
//
module UmtsNetwork
{
    parameters:
        double capacity @unit(kbps) = default(1024kbps);    // maximum cell capacity (course: 1 Mb/s)
        double initialLoad @unit(kbps) = default(512kbps);  // load of the cell at t=0 (course: e.g. 512 kb/s)
        @display("i=misc/cloud;bgb=440,240");

    gates:
        input in;
        output out;
        output adv;      // the cell advertises its free capacity (to alg)

    submodules:
        genLoadCond: GenLoadCond {
            parameters:
                capacity = parent.capacity;
                initialLoad = parent.initialLoad;
                @display("p=100,60");
        }
        dlay: Dlay {
            @display("p=220,60");
        }
        genRadioCond: GenRadioCond {
            @display("p=340,60");
        }
        datbuffer: Datbuffer {
            @display("p=100,170");
        }
        loop: Loop {
            @display("p=340,170");
        }

    connections:
        in --> datbuffer.in;
        datbuffer.out --> dlay.in;
        genLoadCond.out --> dlay.loadIn;
        genLoadCond.advOut --> adv;
        genRadioCond.out --> dlay.radioIn;
        dlay.out --> loop.in;
        loop.back --> datbuffer.loopIn;
        loop.out --> out;
}
