# Person A plan (VHO simulation)

Source: `VHO_Project_Guide.pdf`, Section 3 (Person A tasks only).

Toolchain actually in use: **OMNeT++ 6.5.0 + INET 4.7.0** (the guide says 6.4 + 4.5).
INET lives in `C:\Users\Patri\omnettpp\omnetpp-6.5.0\samples\inet-4.7.0`.

## Status

| # | Task | Phase | Status |
|---|------|-------|--------|
| 1 | `.gitignore` (Claude files, build output, results) | setup | done |
| 2 | `package.ned` | 1 | done |
| 3 | `VHONetwork.ned` (phone, Wi-Fi AP, "LTE" cell, switch, server) | 1 | done, runs |
| 4 | `omnetpp.ini`: mobility, radio, traffic, recording | 2 | done, runs |
| 5 | Slow / Medium / Fast configs | 3 | done |
| 6 | Make it actually run against INET | 1-2 | done |
| 7 | Phone moves, traffic flows, results recorded | 2 | done |
| 8 | Tune so the handover lands mid-run | 2 | done, handover at x=344m |
| 9 | Run the 3 configs, collect results | 3 | done, results/{Slow,Medium,Fast} |
| 10 | Report sections 3, 4a, 5 | 4 | not started |

## How to run it

In the OMNeT++ IDE: import the folder as an OMNeT++ project, tick `inet`
under Project References, build, then run `omnetpp.ini` with Qtenv.

From a shell (this is what was used for all the testing above):

    cd C:\Users\Patri\omnettpp\omnetpp-6.5.0
    opp_shell.cmd
    cd /c/Users/Patri/PROJECTS/VHO_CAD
    I=C:/Users/Patri/omnettpp/omnetpp-6.5.0/samples/inet-4.7.0
    opp_run -u Cmdenv -n ".;$I/src" -l "$I/src/libINET.dll" -c General

Swap `-u Cmdenv` for `-u Qtenv` to get the GUI.

## What the simulation does right now

Phone starts next to the Wi-Fi AP and walks east towards the LTE cell.
Server streams 400 kbps of UDP down to it, phone sends a small keepalive up.

Medium config (5 m/s, 160 s), downlink:

    t=0..48.8s     400 kbps on WIFI
    t=48.8..50.5s  0 kbps   <- the handover
    t=50.5..160s   400 kbps on LTE

    delivered 7910 / 8001 packets = 98.9%  (1.1% loss)
    mean throughput 395.5 kbps

### Baseline handover latency: 1.7 s

The handover always happens at x~344 m, where Wi-Fi coverage ends, and it
always costs **1.7 seconds** of dead air, at every walking speed:

| config | speed   | handover at | gap   |
|--------|---------|-------------|-------|
| Slow   | 2 m/s   | t=121.7s    | 1.7 s |
| Medium | 5 m/s   | t=48.8s     | 1.7 s |
| Fast   | 10 m/s  | t=24.5s     | 1.7 s |

(There is also a 2.0 s outage at t=0.1 s in every run. That is the initial
scan and association at startup, not a handover - do not report it as one.)

The 1.7 s is reactive: 0.35 s to notice the beacon is gone
(`MAX_BEACONS_MISSED` 3.5 x 0.1 s beacon interval, hardcoded in
`Ieee80211MgmtSta.cc`), then a full 5-channel scan, then auth + association.

**That is the number the project has to beat.** The guide says users notice
anything over ~150 ms, so the baseline is about 11x worse than acceptable.
A threshold + hysteresis algorithm that starts the switch *before* the link
dies is what closes that gap.

## Finding 1: INET will not do the handover for us

`Ieee80211AgentSta` (the thing that associates a station to an AP) works like
this, from its own source:

- at startup it scans, and picks the AP with the highest `rxPower`
- after that it **only rescans if the beacon is completely lost**
  (`Ieee80211AgentSta.cc`, "beacon lost, starting scanning again")

There is no RSSI threshold, no hysteresis, no dwell timer, no periodic
re-evaluation. So the phone clings to a dying Wi-Fi link while a perfectly
good LTE cell is in range.

It is purely reactive: it waits for the link to die, then looks for a new
one. That gap *is* the project, and it is what Person B's `HandoverDecision`
module has to supply. Worth saying out loud in the presentation: the default
stack has no vertical handover decision logic, which is why we are writing one.

## Finding 2: most of the "radio" problem was actually the ethernet switch

Before the uplink keepalive existed, the handover gap measured **73 seconds**,
and it looked like a radio or association failure. It was not.

The phone was only a UDP *sink*, so it transmitted nothing. An ethernet
switch learns which port a MAC lives on by watching frames arrive from it.
With the phone silent, the switch never learned that the phone had moved to
the other access point, and kept posting all downlink traffic to the old one
until the entry aged out - `MacForwardingTable.agingTime`, default **120 s**.

The giveaway was that every config recovered at t=122 s no matter how fast
the phone was walking. A signal-driven event cannot do that; a fixed timer can.

Adding a 100 B/100 ms uplink flow from the phone fixed it, and took the gap
from 73 s to 1.7 s. Lesson: when a number does not move with the thing it
should depend on, look for a timer.

## Traps that cost real time (do not re-discover these)

1. **Node positions come from the `@display` strings in the .ned file**, not
   from `initialX`/`initialY` in the ini, unless you set
   `**.mobility.initFromDisplayString = false`. Without that line the
   geometry is silently whatever the pixel coordinates happen to be, and the
   phone can end up closer to the wrong cell.
2. **`**.result-recording-modes = default,+vector` crashes the run.** Some
   INET signals carry objects, not numbers, and the vector recorder cannot
   convert them. Switch vectors on per statistic instead.
3. **The server needs a route to the phone.** Two APs on two ethernet links
   are two subnets, and the server drops everything with
   `packetDropNoRouteFound`. Fix: one `EthernetSwitch` plus
   `assignDisjunctSubnetAddresses = false` on the configurator.
4. **Uplink and downlink have to be comparable.** With the phone at 2 mW and
   the LTE cell at 20 mW, the phone hears the far cell, tries to associate,
   and cannot be heard back - it spins in a scan/associate loop and delivers
   ~22% of packets. Equal tx power fixed it.
5. Two APs relaying the same broadcast need
   `*.radioMedium.sameTransmissionStartTimeCheck = "ignore"` and
   `**.analogModel.ignorePartialInterference = true`.
6. **There is no RSSI statistic in INET 4.7.** Nothing named rssi, and no
   received-power statistic on the radio. `minSnir` is the closest built-in
   thing. Real RSSI has to be read from the radio medium in C++ - another
   thing Person B's module will have to do.

## Open questions for the teacher

- LTE is not in INET. Right now `lteBS` is a second Wi-Fi AP with a longer
  range. Is that acceptable, or is Simu5G expected?
- Is 6.5 + INET 4.7 acceptable where the guide says 6.4 + 4.5?
- How is handover latency defined - from the signal dropping below threshold,
  or from the old link actually going down?

## Git rules for this work

Commit on `main` only when asked; never push. No Claude co-author trailer,
so Claude is not counted as a contributor.
