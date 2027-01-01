#ifndef ERR_TABLE_H
#define ERR_TABLE_H

/* One error code, for err_tbl_lookup_str. */
struct ErrMsg {
    int code;
    const char *name;
    const char *text;
};

extern struct ErrMsg g_err_msg_table[];

#endif /* ERR_TABLE_H */
