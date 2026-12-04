// -------------------------------------------------------------------------
// myFP2E32Dev STATION CONFIGURATION
// © Robert Brown 2020-2026. All Rights Reserved.
// /defines/station_defines.h
// -------------------------------------------------------------------------


// -------------------------------------------------------------------------
// EXISTING WiFi NETWORK SSID/PASSWORD
// -------------------------------------------------------------------------
// This is the Name and Password credentials used to log on to your
// WiFi network. You will need to change these.
// Password length must be 8 digits minimum and 63 digits maximum 


char mySSID[64] = "myHomeWifi";
char myPASSWORD[64] = "xz43k3BsVF";

// ALTERNATIVE NETWORK CREDENTIALS
char mySSID_1[64]     = "FireFox";            
char myPASSWORD_1[64] = "ClintE79";   


// -------------------------------------------------------------------------
// STATIC TCP/IP ADDRESS CONFIGURATION
// -------------------------------------------------------------------------
// If using a static TCP/IP address, define the TCP/IP configuration here

// If connecting to your local WiFi network, the 192.168.2 portion 
// of the values below will need changing

// Static TCP/IP address for controller as STATION
IPAddress station_ip(192, 168, 0, 142); 
// Your local network gateway - normally address of your router
IPAddress station_gateway(192, 168, 0, 1); 
IPAddress station_subnet(255, 255, 255, 0);  
IPAddress station_dns1(192, 168, 0, 1);
IPAddress station_dns2(192, 168, 0, 1);
