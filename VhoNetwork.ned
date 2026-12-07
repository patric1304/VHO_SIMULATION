//
// System level of the VHO model: course Lecture 8, slide "Modelling a
// heterogeneous network" (figure with gen, svr, alg, dest, network1, network2),
// and paper Fig. 1.
//
//   gen      - data generator, creates 'files' at certain time intervals
//   svr      - server: stores the files in a queue and transmits one file on
//              the sub-network chosen by alg
//   alg      - the algorithm that selects the sub-network
//   dest     - sink: collects statistics, deletes the messages and informs the
//              server when a file has been completely transmitted
//   network1 - UMTS cell with the bigger capacity
//   network2 - UMTS cell with the smaller capacity
//
network VhoNetwork
{
    parameters:
        @display("bgb=620,400");

    submodules:
        gen: Gen {
            @display("p=70,200");
        }
        svr: Svr {
            @display("p=230,200");
        }
        alg: Alg {
            @display("p=150,330");
        }
        network1: UmtsNetwork {
            @display("p=400,80");
        }
        network2: UmtsNetwork {
            @display("p=400,320");
        }
        dest: Dest {
            @display("p=550,200");
        }

    connections:
        gen.out --> svr.in;

        svr.algOut --> alg.in;
        alg.out --> svr.algIn;

        // index 0 = network1, index 1 = network2 (same order at dest)
        svr.out++ --> network1.in;
        svr.out++ --> network2.in;
        network1.out --> dest.in++;
        network2.out --> dest.in++;

        dest.svrOut --> svr.destIn;

        // each cell advertises its free capacity to alg (index 0 = network1)
        network1.adv --> alg.advIn++;
        network2.adv --> alg.advIn++;
}
