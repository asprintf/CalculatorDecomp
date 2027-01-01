#ifndef KEYPAD_H
#define KEYPAD_H

/* Keypad driver: key state, chords, digits and interrupts. */

struct KeyPair;

void keypad_wait_release(void);
unsigned char popcount_u32(unsigned int x);
unsigned char keypad_total_pressed(void);
unsigned int keypad_is_key_pressed(unsigned int row, unsigned int col);
int keypad_match_chord(const struct KeyPair *pairs);
int keypad_chord_recovery(void);
int keypad_chord_mfg_data(void);
int keypad_chord_boot_loader(void);
int keypad_scan_done(void);
void keypad_copy_state(void *dst);
void boot_keypad_init(void);
void keypad_irq_activate(void);
void keypad_hisr_handler(void);
int keypad_wait_ready(void);
int keypad_only_ctrl(void);
int keypad_chord_doc_enter_ee(void);
int keypad_chord_doc_enter_2(void);
int keypad_chord_doc_enter_minus(void);
int keypad_chord_esc_menu_minus(void);
int keypad_only_enter(void);
int keypad_only_digit(unsigned int n);
void keypad_set_state(const void *src);

#endif /* KEYPAD_H */
