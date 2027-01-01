#pragma once

#define MAX_FLASH_DATA                  1024
#define ADDR_SIZE                       3

#define MAX_DATA_LEN                    (MAX_FLASH_DATA + ADDR_SIZE)

#define BUF_LEN                         sizeof(packet_t)
#define HEADER_LEN                      sizeof(header_t)

#define MAX_NAME_LEN                    0x20
#define MAX_WATERING_TIME_MS            60000

// Packet headers
#define GET_WATERING_CTX_CMD            0x90

#define READ_SW_VERSION_CMD             0xA0

#define READ_RUNNING_SLOT_CMD           0xB0
#define SET_ACTIVE_SLOT_CMD             0xB1

#define SET_NAME_CMD                    0xD0
#define GET_INFO_CMD                    0xD1
#define PEER_DISCOVERY_CMD              0xD2

#define RESET_PICO_CMD                  0xE0

#define FLASH_WRITE_CMD                 0xF0
#define FLASH_ERASE_CMD                 0xF1

#define TRIGGER_WATER_CMD               0xF8
#define SET_WATERING_TIME               0xF9
#define SET_WATER_THRESHOLD             0xFA

#define IS_ERR_ACK(x)                   (x >= ACK_FIRST_ERR)

#define ACK_FIRST_ERR                   0xFB
#define ACK_PARAM_ERR                   0xFB
#define ACK_CMD_ERR                     0xFC
#define ACK_LEN_ERR                     0xFD

#define ACK_OK                          0x00
#define MAX_PUMPS 8

#define ROLE_UNKNOWN                    0x00
#define ROLE_DISPLAYER                  0x01
#define ROLE_WATERER                    0x02

#include <stdint.h>

#pragma pack(push,1)

typedef struct header {
  uint8_t cmd_ack;
  uint16_t msg_id;
  uint16_t length;
} header_t;

typedef struct write_flash {
  uint8_t addr[ADDR_SIZE];
  uint8_t data[MAX_FLASH_DATA];
} write_flash_data_t;

typedef struct erase_flash {
  uint8_t addr[ADDR_SIZE];
} erase_flash_data_t;

typedef struct read_running_slot  {
  uint8_t slot_id;
} read_running_slot_resp_t;

typedef struct read_sw_version  {
  uint8_t major;
  uint8_t minor;
  uint8_t patch;
} read_sw_version_resp_t;

typedef struct set_active_slot  {
  uint8_t slot_id;
} set_active_slot_t;

typedef struct set_name {
  uint8_t name[MAX_NAME_LEN];
} set_name_t;

typedef struct get_info {
  uint64_t      uuid;  
  uint8_t       name[MAX_NAME_LEN];
  uint8_t       role;
  uint32_t      ip;
} get_info_t;

typedef struct get_watering_ctx {
  uint8_t       water_lvl;
  uint8_t       battery_lvl;
  uint16_t      moisture_lvl;
  int16_t       temp_ccelc;   // centi-degrees Celsius
  uint32_t      uptime;
} get_watering_ctx_t;

typedef struct trigger_water {
  uint32_t      time_ms;
} trigger_water_ctx_t;

typedef struct set_watering_time {
  uint32_t      time_ms;
} set_watering_time_t;

typedef struct set_watering_threshold {
  uint16_t      threshold;
} set_watering_threshold_t;

typedef struct peer_discovery {
  uint8_t role;
  uint32_t ip;
} peer_discovery_t;

typedef union packet_data {
  uint8_t                   buf[MAX_DATA_LEN];
  write_flash_data_t        flash_write;
  erase_flash_data_t        flash_erase;
  read_running_slot_resp_t  read_running_slot;
  set_active_slot_t         set_active_slot;
  read_sw_version_resp_t    read_sw_version;
  set_name_t                set_name;
  get_info_t                get_info;
  get_watering_ctx_t        get_ctx;
  trigger_water_ctx_t       trigger_water;
  set_watering_time_t       set_water;
  set_watering_threshold_t  set_thresh;
  peer_discovery_t          peer_discovery;
} packet_data_t;

typedef struct packet {
  header_t header; 
  packet_data_t data;
} packet_t;

#pragma pack(pop)

uint32_t get_be24(uint8_t *addr_data);
void put_be24(uint32_t addr, uint8_t *addr_data);