# Person A plan (VHO simulation)

Source: `VHO_Project_Guide.pdf`, Section 3 (Person A tasks only).

## Status

| # | Task | Phase | Status |
|---|------|-------|--------|
| 1 | `.gitignore` (Claude files, OMNeT++ build output, results) | setup | done |
| 2 | `package.ned` | 1 | done (written, not compiled yet) |
| 3 | `VHONetwork.ned` (phone, Wi-Fi AP, "LTE" cell, server, configurator, visualizer) | 1 | done (written, not compiled yet) |
| 4 | `omnetpp.ini`: LinearMobility, radio channels/power, traffic, recording | 2 | done (written, not run yet) |
| 5 | `omnetpp.ini`: Slow / Medium / Fast configs | 3 | done |
| 6 | Install OMNeT++ 6.4 + INET 4.5, run `opp_makemake`, commit `Makefile` | 1 | **blocked on install** |
| 7 | Compile and run, confirm phone moves and RSSI is logged | 2 | blocked on 6 |
| 8 | Tune the walk (speed/start position) so handover happens mid-run | 2 | blocked on 7 |
| 9 | Run the 3 configs, sort results into `results/` folders | 3 | blocked on 7 + Person B's module |
| 10 | Report sections 3, 4a, 5 | 4 | not started |

Tasks 1–5 are the "ASAP" part: all of Phase 1 for Person A plus the config side of Phase 2 and 3, so roughly 50%+ of the Person A work is in place before installation.

## Open questions / things to verify once INET is installed

- **LTE is not in INET.** The guide asks for an LTE base station. Right now `lteBS` is a second Wi-Fi AP with a different channel and a bigger distance. Options: keep the stand-in for the course, or install Simu5G for a real LTE model. Needs a decision with the team.
- **Signal name for RSSI.** `**.rssi.result-recording-modes` is a guess. Check the real statistic name in INET 4.5 (look at the radio/receiver module's signals) and fix the line.
- **Parameter names.** `UdpSourceApp` / `UdpSinkApp` `io.*` and `source.*` names, and whether `AccessPoint` has a `mobility` submodule, need to be checked against the INET 4.5 NED docs. Fix any error the first run prints.
- **AP ↔ server links.** The `Eth100M` channel and the `ethg++` gate names on `AccessPoint` need checking. Same for the `Eth100M` import path.
- **SSID / association.** Right now the phone only gets the channel and the AP positions. Person B's decision logic will need the phone to know both networks; this may need an SSID setting on both APs.

## Integration points (from the guide)

- End of week 1: show `VHONetwork.ned` in Qtenv to Person B and agree on module and parameter names.
- End of week 3: run the full simulation together with Person B's `HandoverDecision` module.

## Git rules for this work

- Commit on `main` only when asked; never push. Commits do not add a Co-Authored-By trailer, so Claude is not counted as a contributor.
