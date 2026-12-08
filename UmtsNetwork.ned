//
// A sub-network (UMTS cell): course slide 33, paper Fig. 2.
// The submodules are described in Modules.ned.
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
        output adv;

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
