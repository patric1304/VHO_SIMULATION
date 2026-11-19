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
| 8 | Tune so the handover lands mid-run | 2 | **blocked - see below** |
| 9 | Run the 3 configs, collect results | 3 | ready once 8 is settled |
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

Phone starts next to the Wi-Fi AP and walks 600 m east towards the LTE cell
over 120 s. Server streams 400 kbps of UDP to it.

    t=0..48s    400 kbps, associated to WIFI
    t=48..120s  0 kbps, connection dead

It holds Wi-Fi perfectly, then falls off the edge of Wi-Fi coverage and
**never switches to LTE**.

## The main finding: INET will not do the handover for us

`Ieee80211AgentSta` (the thing that associates a station to an AP) works like
this, from its own source:

- at startup it scans, and picks the AP with the highest `rxPower`
- after that it **only rescans if the beacon is completely lost**
  (`Ieee80211AgentSta.cc`, "beacon lost, starting scanning again")

There is no RSSI threshold, no hysteresis, no dwell timer, no periodic
re-evaluation. So the phone clings to a dying Wi-Fi link while a perfectly
good LTE cell is in range.

That gap *is* the project. It is exactly what Person B's `HandoverDecision`
module has to supply. Worth saying out loud in the presentation: the default
stack has no vertical handover logic, which is why we are writing one.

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
