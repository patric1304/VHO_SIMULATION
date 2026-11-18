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
            @display("p=50,80");
        }
        radioMedium: Ieee80211ScalarRadioMedium {
            @display("p=50,130");
        }
        // the phone, starts at the Wi-Fi AP and walks towards the "LTE" cell
        mobileNode: WirelessHost {
            @display("p=100,300;i=device/cellphone");
        }
        wifiAP: AccessPoint {
            @display("p=200,100;i=device/accesspoint");
        }
        // INET has no LTE model, so this is a 2nd AP with a bigger range
        // (see PLAN_PERSON_A.md, open question about Simu5G)
        lteBS: AccessPoint {
            @display("p=700,100;i=device/accesspoint");
        }
        server: StandardHost {
            @display("p=450,250;i=device/server");
        }
    connections:
        server.ethg++ <--> Eth100M <--> wifiAP.ethg++;
        server.ethg++ <--> Eth100M <--> lteBS.ethg++;
}
