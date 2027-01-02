#ifndef MF_DATA_H
#define MF_DATA_H

/* mf-data driver (23): manufacturing data, boot image headers and signed block checks. */

#ifdef BOOTLOADER
#define MF_CMD_GET_TAG_5200  1004
#else
#define MF_CMD_GET_TAG_5200  1003
#endif

struct DrvReq;
struct MfDesc;

struct Driver *mf_get_handle(void);
int mf_ioctl(struct DrvReq *req);
int mf_cmd_read_code(void *ptr);
unsigned int mf_cmd_get_code_size(void);
unsigned int mf_cmd_get_nand_quad(void);
unsigned char mf_cmd_get_state(void);
int mf_cmd_read_dram_table(void *ptr);
unsigned int mf_cmd_get_dram_table_count(void);
unsigned short mf_cmd_get_tag_5200(void);
unsigned short mf_cmd_get_model_id(void);
int mf_read_code(struct MfDesc *desc, void *dst);
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len);
int mf_verify_signed_block(unsigned char *buf, unsigned int *len_io);
void mf_parse_block(const unsigned char *buf, unsigned int len, struct MfDesc *desc);

struct Driver;

int mf_cmd_1019(void);
unsigned short mf_cmd_1012(void);
int mf_cmd_get_tags_57xx(void *ptr);
int mf_cmd_get_str_5300(void *ptr);
void boot_set_tlv_cbs(int sel, void *cb1, void *cb2);
void mf_set_defaults(struct MfDesc *desc);
int mf_read_dram_table(const struct MfDesc *desc, unsigned char *dst);
void mf_load(struct Driver *drv, struct MfDesc *desc);
void init_tlv_cbs(void);
const unsigned char *tlv_find_340(const unsigned char *buf, unsigned int bound);
const unsigned char *tlv_find_290(const unsigned char *buf, unsigned int bound);

#endif /* MF_DATA_H */
