package vho;

import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.node.ethernet.*;
import inet.node.inet.StandardHost;
import inet.node.inet.WirelessHost;
import inet.node.wireless.AccessPoint;
import inet.physicallayer.wireless.ieee80211.packetlevel.Ieee80211ScalarRadioMedium;
import inet.visualizer.canvas.integrated.IntegratedCanvasVisualizer;

network VHONetwork
{
    parameters:
        @display("bgb=900,400");
    submodules:
        visualizer: IntegratedCanvasVisualizer {
            @display("p=50,30");
        }
        configurator: Ipv4NetworkConfigurator {
            // one flat subnet for everyone, otherwise the server gets no
            // route to the phone once it roams to the other AP
            assignDisjunctSubnetAddresses = false;
            @display("p=50,80");
        }
        radioMedium: Ieee80211ScalarRadioMedium {
            @display("p=50,130");
        }
        // the phone, starts at the Wi-Fi AP and walks towards the "LTE" cell
        mobileNode: WirelessHost {
            @display("p=100,250;i=device/cellphone");
        }
        wifiAP: AccessPoint {
            @display("p=100,200;i=device/accesspoint");
        }
        // INET has no LTE model, so this is a 2nd AP with a bigger range
        // (see PLAN_PERSON_A.md, open question about Simu5G)
        lteBS: AccessPoint {
            @display("p=700,200;i=device/accesspoint");
        }
        // one switch so both APs and the server share a single IP subnet.
        // that way the phone keeps its address when it roams between them.
        switch: EthernetSwitch {
            @display("p=450,180;i=device/switch");
        }
        server: StandardHost {
            @display("p=450,280;i=device/server");
        }
    connections:
        wifiAP.ethg++ <--> Eth100M <--> switch.ethg++;
        lteBS.ethg++ <--> Eth100M <--> switch.ethg++;
        switch.ethg++ <--> Eth100M <--> server.ethg++;
}
