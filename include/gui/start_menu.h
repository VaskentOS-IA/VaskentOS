#ifndef START_MENU_H
#define START_MENU_H

#include <stdint.h>

/* Inicializar el men? de inicio */
void start_menu_init(void);

/* Dibujar el men? (llamar desde desktop_draw) */
void start_menu_draw(void);

/* Manejar clic en el men? (llamar desde desktop_handle_click) */
int start_menu_handle_click(uint32_t x, uint32_t y);

/* Abrir/cerrar el men? */
void start_menu_open(void);
void start_menu_close(void);
uint8_t start_menu_is_open(void);

#endif
