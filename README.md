# Vertical handover (VHO) simulation in OMNeT++

A high-level OMNeT++ model of network selection for vertical handover. It
follows two sources:

- **Course**: *Network simulation, Lecture 8* (`course8_cad.pdf`), slides 30–36
- **Paper**: D. Todinca, C. Cernazanu-Glavan, *OMNeT++ Framework for Efficient
  Simulation of Vertical Handover Decision Algorithms*, SACI 2013
  (`vho_paper.pdf`, slides in `vho_presentation.pdf`)

The model has two UMTS cells, one with a **bigger** and one with a **smaller**
capacity. Every cell **advertises** its free capacity (capacity − load of the
other users), and for every file the mobile picks the cell that announces the
most. The teacher asked us to choose between random and advertised selection;
the paper's consumer surplus was removed. Random selection is still available
(`alg.algorithm = "random"`) and is run only as a reference for the plots.

Data is sent at IP-packet level. A file is one OMNeT++ message. Its length goes
down by one IP packet (L_IP = 1500 bytes = 12000 bits) each time it passes through `loop`. Radio and
load conditions stay the same for the duration of one IP packet.

## Structure

System level (`VhoNetwork.ned`), as in the course figure *"Modelling a
heterogeneous network"*:

```
          +--> network1 (UMTS, 1024 kb/s) --+
gen --> svr                                  +--> dest
         ^ \-> network2 (UMTS,  512 kb/s) --+       |
         |        |  (cells advertise              |
        alg <-----+   their free capacity)         |
                         (dest informs svr) <-------+
```

| Module | Role | Source |
|---|---|---|
| `gen` | creates files at random intervals | course slide 32, paper II-B.1 |
| `svr` | stores files in a queue and sends one at a time to the chosen network; sends the next file when `dest` says the current one has arrived | course slide 32, paper II-B.2 |
| `alg` | picks the network for each file: the cell that advertises the most free capacity (`advertised`), or at random (`random`, reference) | course slide 32, paper II-B.3 |
| `dest` | sink: collects statistics, deletes messages, informs `svr` | course slide 32, paper II-B.4 |
| `network1`, `network2` | UMTS cells (`UmtsNetwork.ned`) | course slides 33–36, paper II-C, II-D |

Each sub-network (`UmtsNetwork.ned`), as in the course figure *"Example: the
model of a sub-network"*:

| Module | Role |
|---|---|
| `datbuffer` | stores the file to transmit; a half-sent file returns here and goes first |
| `dlay` | delay of one IP packet: `delay_IP = length_IP_packet / (1000 * transfer_rate)`, where `transfer_rate = min(capacity left in the cell, rate allowed by the radio)` |
| `loop` | subtracts one IP packet from the file; at 0 the file goes to `dest`, otherwise back to `datbuffer` |
| `genLoadCond` | cell load: at random intervals a random number −4..4 changes the load by 0, ±32, ±48, ±64 or ±128 kb/s, within the scenario's load range. Sends the free capacity to `dlay` and advertises it to `alg` |
| `genRadioCond` | radio conditions: a random number 1..5 gives the max transfer rate 32, 48, 64, 128 or 256 kb/s |

The paper puts the `min(...)` in a separate `extCondAnlyzr` module. Following
the course figure, `genLoadCond` and `genRadioCond` connect straight to `dlay`,
and `dlay` computes the minimum itself.

## How the teacher's notes are implemented

| Note | Implementation |
|---|---|
| Drop consumer surplus; choose random or advertised | consumer surplus removed. We chose **advertised**: `alg` picks the cell that advertises the most free capacity (ties at random). Random stays as a reference |
| Cell: capacity 1 Mb/s, initial load 500 kb/s | `network1`: 1024 kb/s, initial load 500 kb/s. `network2`: 512 kb/s, initial load 250 kb/s |
| Load generator: a number −4..4 → 0, ±32, ±48, ±64, ±128 kb/s | `genLoadCond.loadChanges = "-128 -64 -48 -32 0 32 48 64 128"`: a uniform pick from this list is the same as a uniform number −4..4 |
| Radio generator: a number 1..5 → max transfer rate 32, 48, 64, 128, 256 kb/s | `genRadioCond.transferRates = "32 48 64 128 256"` |
| `transfer_rate = min(max_transfer_rate, cell capacity)` | `dlay`: `min(capacity − load, radio rate)` |
| L_IP = 1500 × 8 bits | `dlay.ipPacketLength = 12000` |
| Scenario 1: medium load in both cells; scenario 2: the 1024 kb/s cell has a higher load | configs `Scenario1` and `Scenario2` (see below) |
| Network load generator: see the course | `genLoadCond` changes the load at random intervals of several tens of seconds (`exponential(20s)`) |
| Ignore (E)GPRS; one 3G network and the other one also on the UMTS cell model | two `UmtsNetwork` cells, no EGPRS |
| Avoid the case when the cell runs out of resources | other users can use at most `capacity − minFreeCapacity` (32 kb/s, the smallest UMTS rate), so our MS always gets something. The paper's 8 kb/s minimum rate stays as a safety net and never triggers (`packetsAtMinRate = 0`) |
| Radio conditions change more often than cell load | radio every 0.4 s (paper's value); load every ~20 s on average |
| Final block indicator at the sink: leave as is | not implemented. `loop` sends the whole file message to `dest` once all packets are done |

### Values that are my own choices (not given in the course or paper)

- `network2` capacity 512 kb/s and initial load 250 kb/s
- `minFreeCapacity = 32kbps`: the other users never take the last 32 kb/s
- File inter-arrival time: ~30 kb/s of offered traffic, so the `svr` queue stays stable
- The load ranges of the scenarios. Over 100000 s the load makes thousands of random
  changes, so the initial load alone is forgotten after a few minutes. Each scenario
  therefore keeps the load inside a range (`genLoadCond.minLoad` / `maxLoad`):

  | | network1 (1024 kb/s) | network2 (512 kb/s) |
  |---|---|---|
  | Scenario 1, medium load | 300–700 kb/s | 150–350 kb/s |
  | Scenario 2, network1 loaded | 700–992 kb/s | 150–350 kb/s |

## Build and run

**OMNeT++ IDE** (6.x): *File → Import → General → Existing Projects into
Workspace*, then select this folder. Build the project, right-click
`omnetpp.ini` → *Run As → OMNeT++ Simulation*, and pick a configuration.

**Command line** (in the OMNeT++ shell, `mingwenv.cmd`):

```sh
opp_makemake -f --deep          # only if the Makefile is missing
make MODE=release
./VHO_CAD -u Cmdenv -c Deterministic      # hand-checkable run, prints the log
./VHO_CAD -c General                      # Qtenv GUI, one 100000 s run
opp_runall -j8 ./VHO_CAD -u Cmdenv -c Scenario1
opp_runall -j8 ./VHO_CAD -u Cmdenv -c Scenario2
opp_runall -j8 ./VHO_CAD -u Cmdenv -c Scenario1Random   # reference
opp_runall -j8 ./VHO_CAD -u Cmdenv -c Scenario2Random   # reference
python analysis/summarize.py --plot       # tables + results/*.png
```

| Config | What it does |
|---|---|
| `General` | one run, 200 kB files, medium load (scenario 1), advertised selection, 100000 s (as in the paper); vectors on, for the GUI |
| `Deterministic` | no randomness: radio always 128 kb/s, constant load. Each 200 kB file takes exactly `1696480 / 128000 = 13.25375 s` (142 IP packets) |
| `Scenario1` | medium load in both cells; the paper's six file lengths (10–200 kB) × 10 runs |
| `Scenario2` | same, but network1 (the bigger cell) is loaded at 70–97% |
| `Scenario1Random`, `Scenario2Random` | the same scenarios with random selection, only as a reference for the plots |

## Results (100000 s per run, average of 10 runs)

Mean file delay (svr → dest) and late files (> 10 s), all files, advertised
selection compared with random selection (reference):

| File (bits) | ~kB | Sc. 1 advertised [s] | late % | Sc. 1 random [s] | late % | Sc. 2 advertised [s] | late % | Sc. 2 random [s] | late % |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 85280 | 10 | 0.97 | 0.00 | 1.01 | 0.00 | 0.99 | 0.00 | 1.10 | 0.00 |
| 170080 | 20 | 1.86 | 0.00 | 1.91 | 0.00 | 1.90 | 0.00 | 2.12 | 0.00 |
| 424480 | 50 | 4.51 | 0.00 | 4.62 | 0.00 | 4.63 | 0.00 | 5.18 | 0.74 |
| 678880 | 80 | 7.18 | 2.46 | 7.34 | 3.06 | 7.37 | 3.12 | 8.20 | 15.09 |
| 848480 | 100 | 8.95 | 24.16 | 9.13 | 28.55 | 9.17 | 29.32 | 10.25 | 46.37 |
| 1696480 | 200 | 17.80 | 99.99 | 18.16 | 100.00 | 18.33 | 99.99 | 20.28 | 100.00 |

Files sent on each cell with advertised selection: scenario 1, 99% on network1;
scenario 2, ~23% on network1 and ~77% on network2.

- **Scenario 1**: network1 almost always advertises more free capacity (~524 vs
  ~262 kb/s on average), so nearly every file goes there. It helps only a little
  (17.8 s vs 18.2 s for 200 kB): both cells have more free capacity than the radio
  usually allows (mean 106 kb/s), so the radio link is the limit, and the cells do
  not advertise the radio quality.
- **Scenario 2**: network1 has only ~181 kb/s free on average, so the mobile moves
  most files to network2. Advertised is clearly better than random: 18.3 s vs
  20.3 s for 200 kB, and 29% vs 46% late files for 100 kB.
- A 200 kB file needs ~16 s even at the mean radio rate, so every 200 kB file is late.

## Files

```
VhoNetwork.ned      system level (gen, svr, alg, dest, network1, network2)
UmtsNetwork.ned     sub-network / UMTS cell (datbuffer, dlay, loop, genLoadCond, genRadioCond)
Modules.ned         simple module declarations and parameters
*.cc                behaviour of each simple module
VhoMessages.msg     file, selection request/reply, file-done, condition-update messages
omnetpp.ini         configurations
analysis/summarize.py   averages the sweeps (paper Fig. 4 and 5) and plots them
```
