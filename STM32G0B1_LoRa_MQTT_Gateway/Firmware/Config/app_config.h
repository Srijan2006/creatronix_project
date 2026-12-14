#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Board / device identity */
#define DEVICE_ID                   "gw01"
#define MODBUS_DEVICE_ADDRESS       1u

/* Cellular SIM profile: choose exactly one and fill the APN from your operator. */
#define SIM_PROFILE_NORMAL          0
#define SIM_PROFILE_IOT             1
#define ACTIVE_SIM_PROFILE          SIM_PROFILE_NORMAL

#if ACTIVE_SIM_PROFILE == SIM_PROFILE_NORMAL
  #define CELLULAR_APN              "YOUR_NORMAL_SIM_APN"
  #define CELLULAR_APN_USER         ""
  #define CELLULAR_APN_PASSWORD     ""
  #define CELLULAR_APN_AUTH         0u /* 0 none, 1 PAP, 2 CHAP */
#else
  #define CELLULAR_APN              "YOUR_IOT_SIM_APN"
  #define CELLULAR_APN_USER         ""
  #define CELLULAR_APN_PASSWORD     ""
  #define CELLULAR_APN_AUTH         0u
#endif

/* Demonstration broker. For deployment, use your own authenticated TLS broker. */
#define MQTT_BROKER_HOST            "test.mosquitto.org"
#define MQTT_BROKER_PORT            1883u
#define MQTT_USERNAME               ""
#define MQTT_PASSWORD               ""
#define MQTT_KEEPALIVE_SECONDS      60u
#define MQTT_QOS                    1u

#define MQTT_TELEMETRY_TOPIC        "lab/" DEVICE_ID "/telemetry"
#define MQTT_COMMAND_TOPIC          "lab/" DEVICE_ID "/command"
#define MQTT_ACK_TOPIC              "lab/" DEVICE_ID "/command_ack"

/* Gateway schedule. One full 20-node poll cycle and one MQTT aggregate every 5 minutes. */
#define GATEWAY_NODE_COUNT          20u
#define TELEMETRY_INTERVAL_MS       300000UL
#define LORA_NODE_RESPONSE_MS       700u
#define LORA_COMMAND_ACK_MS         350u
#define LORA_INTER_NODE_GAP_MS      80u

/* SX1276 PHY profile. Select module/antenna and legal regional channel/power. */
#define LORA_FREQUENCY_HZ           865500000UL
#define LORA_SPREADING_FACTOR       7u
#define LORA_BANDWIDTH_CODE         7u /* SX127x RegModemConfig1 BW=125 kHz encoding */
#define LORA_CODING_RATE_CODE       1u /* 4/5 */
#define LORA_TX_POWER_DBM           10u
#define LORA_SYNC_WORD              0x34u
#define LORA_PREAMBLE_LENGTH        8u
#define LORA_MAX_PAYLOAD            220u

/* Buffer sizing */
#define MQTT_PAYLOAD_BUFFER_SIZE    4096u
#define MQTT_TOPIC_BUFFER_SIZE      128u
#define MODEM_LINE_BUFFER_SIZE      256u
#define MODEM_RX_BUFFER_SIZE        2048u
#define COMMAND_QUEUE_LENGTH        20u

#endif
