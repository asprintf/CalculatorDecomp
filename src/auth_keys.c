/* CFLAGS: -Os */
/* Built-in RSA public keys (0x0000114C..0x000011AB): two sets of three, each 270 bytes of DER. */

extern const unsigned char g_auth_key_1fd80[];
extern const unsigned char g_auth_key_1fe90[];
extern const unsigned char g_auth_key_1ffa0[];
extern const unsigned char g_auth_key_200b0[];
extern const unsigned char g_auth_key_201c0[];
extern const unsigned char g_auth_key_202d0[];

/* 0x0000114C: size in bytes of each key in set A. */
int auth_key_size_a(void) { return 270; }
/* 0x00001158 */
const unsigned char *auth_get_key_a0(void) { return g_auth_key_1fd80; }
/* 0x00001164 */
const unsigned char *auth_get_key_a1(void) { return g_auth_key_1fe90; }
/* 0x00001170 */
const unsigned char *auth_get_key_a2(void) { return g_auth_key_1ffa0; }

/* 0x0000117C: size in bytes of each key in set B. */
int auth_key_size_b(void) { return 270; }
/* 0x00001188 */
const unsigned char *auth_get_key_b0(void) { return g_auth_key_200b0; }
/* 0x00001194 */
const unsigned char *auth_get_key_b1(void) { return g_auth_key_201c0; }
/* 0x000011A0 */
const unsigned char *auth_get_key_b2(void) { return g_auth_key_202d0; }
