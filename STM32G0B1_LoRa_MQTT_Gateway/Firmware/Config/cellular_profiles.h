#ifndef CELLULAR_PROFILES_H
#define CELLULAR_PROFILES_H
/*
 * A SIM card does not change the MQTT payload or LoRa protocol. It changes
 * how the modem authenticates and reaches the packet-data network.
 * Copy the operator-supplied APN/user/password into app_config.h.
 * Do not commit real APN credentials to public source control.
 */
#define SIM_PROFILE_GUIDE_NORMAL \
    "Consumer SIM: operator APN may be automatic or documented by the operator; public Internet may be behind CGNAT."
#define SIM_PROFILE_GUIDE_IOT \
    "IoT SIM: may require a private APN, credentials, VPN route, static/private addressing or portal activation."
#endif
