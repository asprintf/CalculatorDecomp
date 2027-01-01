#ifndef MF_DATA_H
#define MF_DATA_H

/* mf-data driver (23): manufacturing data, boot image headers and signed block checks. */

struct DrvReq;
struct MfDesc;

void *mf_get_handle(void);
int mf_ioctl(struct DrvReq *req);
int mf_cmd_read_code(void *ptr);
unsigned int mf_cmd_get_code_size(void);
unsigned int mf_cmd_get_nand_quad(void);
unsigned char mf_cmd_get_state(void);
int mf_cmd_read_dram_table(void *ptr);
unsigned int mf_cmd_get_dram_table_count(void);
unsigned short mf_cmd_get_tag_5200(void);
unsigned short mf_cmd_get_model_id(void);
int mf_read_code(unsigned int *ctx, unsigned int arg);
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len);
int mf_verify_signed_block(unsigned char *buf, unsigned int *len_io);
void mf_parse_block(const unsigned char *buf, unsigned int len, struct MfDesc *desc);

#endif /* MF_DATA_H */
