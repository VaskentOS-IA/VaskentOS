/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_SERIAL_H
#define VASKENTOS_SERIAL_H

void serial_initialize(void);
void serial_write_char(char c);
void serial_write_string(const char* s);

#endif
