//
// System level: course slide 31, paper Fig. 1.
// network1 is the cell with the bigger capacity, network2 the smaller one.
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

        network1.adv --> alg.advIn++;
        network2.adv --> alg.advIn++;
}
