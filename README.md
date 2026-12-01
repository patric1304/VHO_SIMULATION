# Vertical handover (VHO) simulation in OMNeT++

A high-level OMNeT++ model of network selection for vertical handover. It
follows two sources:

- **Course**: *Network simulation, Lecture 8* (`course8_cad.pdf`), slides 30–36
- **Paper**: D. Todinca, C. Cernazanu-Glavan, *OMNeT++ Framework for Efficient
  Simulation of Vertical Handover Decision Algorithms*, SACI 2013
  (`vho_paper.pdf`, slides in `vho_presentation.pdf`)

The model has two UMTS cells, one with a **bigger** and one with a **smaller**
capacity. For every file, a selection algorithm (**random**, or the paper's
**consumer surplus**) picks the cell the file is sent on.

Data is sent at IP-packet level. A file is one OMNeT++ message. Its length goes
down by one IP packet (1000 bytes) each time it passes through `loop`. Radio and
load conditions stay the same for the duration of one IP packet.

## Structure

System level (`VhoNetwork.ned`), as in the course figure *"Modelling a
heterogeneous network"*:

```
          +--> network1 (UMTS, 1024 kb/s) --+
gen --> svr                                  +--> dest
         ^ \-> network2 (UMTS,  512 kb/s) --+       |
         |                                          |
        alg              (dest informs svr) <-------+
```

| Module | Role | Source |
|---|---|---|
| `gen` | creates files at random intervals | course slide 32, paper II-B.1 |
| `svr` | stores files in a queue and sends one at a time to the chosen network; sends the next file when `dest` says the current one has arrived | course slide 32, paper II-B.2 |
| `alg` | picks the network for each file: `random` or `cs` (consumer surplus) | course slide 32, paper II-B.3 and III-A |
| `dest` | sink: collects statistics, deletes messages, informs `svr` | course slide 32, paper II-B.4 |
| `network1`, `network2` | UMTS cells (`UmtsNetwork.ned`) | course slides 33–36, paper II-C, II-D |

Each sub-network (`UmtsNetwork.ned`), as in the course figure *"Example: the
model of a sub-network"*:

| Module | Role |
|---|---|
| `datbuffer` | stores the file to transmit; a half-sent file returns here and goes first |
| `dlay` | delay of one IP packet: `delay_IP = length_IP_packet / (1000 * transfer_rate)`, where `transfer_rate = min(capacity left in the cell, rate allowed by the radio)` |
| `loop` | subtracts one IP packet from the file; at 0 the file goes to `dest`, otherwise back to `datbuffer` |
| `genLoadCond` | cell load: at random intervals a MS enters (+) or leaves (−) the cell |
| `genRadioCond` | radio conditions: picks one of the UMTS rates at random |

The paper puts the `min(...)` in a separate `extCondAnlyzr` module. Following
the course figure, `genLoadCond` and `genRadioCond` connect straight to `dlay`,
and `dlay` computes the minimum itself.

## How the teacher's notes are implemented

| Note | Implementation |
|---|---|
| Network load generator: see the course | `genLoadCond` follows course slides 34 and 36: at random intervals of several tens of seconds (`exponential(20s)`), one MS enters or leaves, and the load never exceeds the maximum |
| Ignore (E)GPRS; one 3G network and the other one also on the UMTS cell model | two `UmtsNetwork` cells, no EGPRS |
| One network with bigger capacity, the other with smaller | `network1`: 1024 kb/s (course: 1 Mb/s), initial load 512. `network2`: 512 kb/s, initial load 256 |
| Random cell selection algorithm | `alg.algorithm = "random"` (default). The paper's consumer surplus is also available as `"cs"` |
| Avoid the case when the cell runs out of resources | other users can use at most `capacity − minFreeCapacity` (32 kb/s, the smallest UMTS rate), so our MS always gets something. The paper's 8 kb/s minimum rate stays as a safety net and never triggers (`packetsAtMinRate = 0`) |
| Transfer rates: array from course page 36, + and − | `genLoadCond.loadChanges = "-384 … -32 32 … 384"`; `genRadioCond.transferRates = "32 48 64 80 96 112 128 192 256 320 384"` |
| Radio conditions change more often than cell load | radio every 0.4 s (paper's value); load every ~20 s on average |
| Final block indicator at the sink: leave as is | not implemented. `loop` sends the whole file message to `dest` once all packets are done |

### Values that are my own choices (not given in the course or paper)

- `network2` capacity 512 kb/s and initial load 256 kb/s
- `minFreeCapacity = 32kbps` (set it to `0kbps` for the course's literal "load ≤ capacity")
- File inter-arrival time: ~30 kb/s of offered traffic, so the `svr` queue stays stable
- Consumer surplus: `tc1 = 5 s`, prices `1 1` per Mbit, advertised rates `384 384` kb/s.
  The paper gives `Umax = 30` and the tolerated delay `tc2 = 10 s`.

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
opp_runall -j8 ./VHO_CAD -u Cmdenv -c Random
opp_runall -j8 ./VHO_CAD -u Cmdenv -c ConsumerSurplus
python analysis/summarize.py --plot       # tables + results/file_delay.png, results/late_files.png
```

| Config | What it does |
|---|---|
| `General` | one run, 200 kB files, random selection, 100000 s (as in the paper); vectors on, for the GUI |
| `Deterministic` | no randomness: radio always 128 kb/s, constant load. Each 200 kB file takes exactly `1696480 / 128000 = 13.25375 s` (213 IP packets) |
| `Random` | the paper's six file lengths (10–200 kB) × 10 runs, random selection |
| `ConsumerSurplus` | same, with the consumer surplus algorithm |

## Results (100000 s per run, average of 10 runs)

Mean file delay (svr → dest), late files (> 10 s), and the number of files sent
on each network:

**Random selection**

| File (bits) | ~kB | network1 delay [s] | late % | network2 delay [s] | late % |
|---:|---:|---:|---:|---:|---:|
| 85280 | 10 | 0.78 | 0.00 | 0.88 | 0.00 |
| 170080 | 20 | 1.45 | 0.00 | 1.70 | 0.00 |
| 424480 | 50 | 3.49 | 1.35 | 4.06 | 2.40 |
| 678880 | 80 | 5.54 | 4.69 | 6.43 | 9.37 |
| 848480 | 100 | 6.97 | 8.71 | 7.98 | 16.12 |
| 1696480 | 200 | 13.54 | 89.00 | 15.54 | 93.64 |

Files are split about 50/50 between the networks.

**Consumer surplus**

| File (bits) | network1 delay [s] | late % | files | network2 delay [s] | late % | files |
|---:|---:|---:|---:|---:|---:|---:|
| 85280 | 0.76 | 0.00 | 33189 | 0.84 | 0.00 | 2007 |
| 424480 | 3.48 | 1.03 | 5483 | 4.87 | 11.37 | 1594 |
| 1696480 | 13.38 | 88.47 | 1223 | 19.41 | 94.53 | 536 |

Consumer surplus learns that the bigger cell is faster and sends most files
there. The smaller cell is used when the bigger cell's recent measured rate drops.

The bigger cell is faster at every file length, and the gap grows with file
length, as in the paper's Fig. 4. Absolute delays are higher than the paper's
"good" cell (7.57 s for 200 kB). The paper draws radio rates from a normal
distribution with mean 256 kb/s. Here they are drawn uniformly from the course's
UMTS rate array (mean 156 kb/s), as the teacher asked.

## Files

```
VhoNetwork.ned      system level (gen, svr, alg, dest, network1, network2)
UmtsNetwork.ned     sub-network / UMTS cell (datbuffer, dlay, loop, genLoadCond, genRadioCond)
Modules.ned         simple module declarations and parameters
*.cc                behaviour of each simple module
VhoMessages.msg     file, selection request/reply, file-done, condition-update messages
omnetpp.ini         configurations
analysis/summarize.py   averages the sweeps (paper Fig. 4 and 5)
```
