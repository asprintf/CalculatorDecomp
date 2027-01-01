#ifndef MODEL_H
#define MODEL_H

/* Chip ID read once at startup: id is 0x202 on the CX II, 0x101 and 0x10 on older models. */
struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
    unsigned int field_08;
};
extern struct MiscIdCache g_misc_id;

#endif /* MODEL_H */
