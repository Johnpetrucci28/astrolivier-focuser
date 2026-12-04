// -------------------------------------------------------------------------
// myFP2E32Dev ACCESSPOINT-SOFTAP CONFIGURATION
// © Robert Brown 2020-2026. All Rights Reserved.
// /defines/accesspoint_defines.h
// -------------------------------------------------------------------------


// -------------------------------------------------------------------------
// CONTROLLER TCP/IP ADDRESS WHEN IN ACCESSPOINT MODE
// Change the network address if there is a conflict 
// with your local network settings.
// -------------------------------------------------------------------------
IPAddress ap_ip(192, 168, 4, 1);	// AccessPoint TCP/IP address
IPAddress ap_dns(192, 168, 4, 1);	  // set to the same as ap_ip
IPAddress ap_gateway(192, 168, 4, 1); // set to the same as ap_ip
IPAddress ap_subnet(255, 255, 255, 0);


// -------------------------------------------------------------------------
// CONTROLLER WIFI NETWORK CONFIGURATION
// -------------------------------------------------------------------------
// This is the default WiFi network name (SSID) and password 
// credentials for the ACCESSPOINT. Password length must be 
// 8 digits minimum and 63 digits maximum
char myAPSSID[64] = "myfp2esp32ap";
char myAPPASSWORD[64] = "myfp2esp32ap";
