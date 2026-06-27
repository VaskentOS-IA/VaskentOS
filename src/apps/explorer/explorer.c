/* VaskentOS v2.2.0 - Explorer Application (Diseño mejorado) */
#include <apps/explorer.h>
#include <drivers/screen/fb.h>
#include <gui/window/window.h>
#include <gui/window/window_manager.h>
#include <gui/renderer.h>
#include <gui/desktop.h>
#include <gui/dirty.h>
#include <libc/string.h>
#include <fs/fat32.h>
#include <drivers/serial/serial.h>

#define EXPLORER_WIDTH      560
#define EXPLORER_HEIGHT     420
#define EXPLORER_PADDING    12
#define EXPLORER_ROW_HEIGHT 22

#define EXPLORER_BG_COLOR       0xFF111122
#define EXPLORER_TEXT_COLOR     0xFFEEEEFF
#define EXPLORER_TITLE_COLOR    0xFF1A1A2E
#define EXPLORER_BORDER_COLOR   0xFF444466
#define EXPLORER_ROW_ALT_COLOR  0xFF1A1A33
#define EXPLORER_ROW_HOVER      0xFF2A2A55
#define EXPLORER_HEADER_COLOR   0xFF222244

static window_t explorer_window;
static uint8_t initialized = 0;
static char current_path[128] = "/";
static uint32_t file_count = 0;
static char file_names[64][32];
static uint8_t is_dir[64];
static uint32_t selected_index = 0;

static void read_directory(void) {
    file_count = 0;
    
    // Directorios (con ícono de carpeta)
    strcpy(file_names[file_count], "📁 Documents");
    is_dir[file_count] = 1;
    file_count++;
    
    strcpy(file_names[file_count], "📁 Downloads");
    is_dir[file_count] = 1;
    file_count++;
    
    strcpy(file_names[file_count], "📁 Pictures");
    is_dir[file_count] = 1;
    file_count++;
    
    // Archivos (con ícono según extensión)
    strcpy(file_names[file_count], "📄 README.txt");
    is_dir[file_count] = 0;
    file_count++;
    
    strcpy(file_names[file_count], "📄 kernel.bin");
    is_dir[file_count] = 0;
    file_count++;
    
    strcpy(file_names[file_count], "📄 config.sys");
    is_dir[file_count] = 0;
    file_count++;
    
    strcpy(file_names[file_count], "📄 vaskentos.iso");
    is_dir[file_count] = 0;
    file_count++;
    
    strcpy(file_names[file_count], "📁 ..");
    is_dir[file_count] = 1;
    file_count++;
    
    if (file_count > 64) file_count = 64;
}

static void render_explorer(void) {
    if (!explorer_window.visible || !initialized) return;
    
    uint32_t x = explorer_window.x + EXPLORER_PADDING;
    uint32_t y = explorer_window.y + 28 + EXPLORER_PADDING;
    uint32_t width = explorer_window.width - EXPLORER_PADDING * 2;
    uint32_t max_y = explorer_window.y + explorer_window.height - EXPLORER_PADDING;
    
    // Limpiar área de contenido
    renderer_draw_rect(explorer_window.x + EXPLORER_PADDING,
                       explorer_window.y + 28 + 2,
                       explorer_window.width - EXPLORER_PADDING * 2,
                       explorer_window.height - 28 - EXPLORER_PADDING * 2,
                       EXPLORER_BG_COLOR);
    
    // Cabecera - Ruta
    renderer_draw_rect(x, y, width, EXPLORER_ROW_HEIGHT, EXPLORER_HEADER_COLOR);
    renderer_draw_string("📂 ", x + 4, y + 3, 0xFFFFFF00);
    renderer_draw_string(current_path, x + 28, y + 3, 0xFFAAAAFF);
    y += EXPLORER_ROW_HEIGHT + 2;
    
    // Separador
    renderer_draw_rect(x, y, width, 1, 0xFF334466);
    y += 4;
    
    // Dibujar archivos
    for (uint32_t i = 0; i < file_count && y < max_y; i++) {
        uint32_t color = (i == selected_index) ? EXPLORER_ROW_HOVER : 
                         (i % 2 == 0) ? EXPLORER_BG_COLOR : EXPLORER_ROW_ALT_COLOR;
        
        renderer_draw_rect(x, y, width, EXPLORER_ROW_HEIGHT, color);
        
        // Color del texto según tipo
        uint32_t text_color = is_dir[i] ? 0xFFFFFF00 : 0xFFEEEEFF;
        
        // Nombre del archivo con ícono
        renderer_draw_string(file_names[i], x + 8, y + 3, text_color);
        y += EXPLORER_ROW_HEIGHT;
    }
    
    // Pie de página - info (SIN snprintf)
    char info[32] = "Items: ";
    int idx = 7;
    uint32_t count = file_count;
    if (count >= 100) { info[idx++] = '0' + (count / 100); count %= 100; }
    if (count >= 10) { info[idx++] = '0' + (count / 10); count %= 10; }
    info[idx++] = '0' + count;
    info[idx] = '\0';
    renderer_draw_string(info, x + 4, max_y - 14, 0xFF666688);
    
    dirty_add_region(explorer_window.x, explorer_window.y, 
                     explorer_window.width, explorer_window.height);
}

void explorer_sync_region(void) {}

void explorer_redraw(void) {
    if (!explorer_window.visible || !initialized) return;
    render_explorer();
}

void explorer_draw_icon(uint32_t x, uint32_t y, uint8_t active) {
    (void)active;
    // Icono de explorador (carpeta moderno)
    renderer_draw_rect(x + 2, y + 4, 12, 10, 0xFFFFAA44);
    renderer_draw_rect(x, y + 6, 16, 10, 0xFFFFAA44);
    renderer_draw_rect(x + 4, y + 8, 8, 6, 0xFFDD8833);
    // Detalle de la carpeta
    renderer_draw_rect(x + 2, y + 6, 4, 2, 0xFFFFCC66);
}

void explorer_app_init(void) {
    uint32_t screen_w = fb_get_width();
    uint32_t screen_h = fb_get_height();
    uint32_t win_x = (screen_w - EXPLORER_WIDTH) / 2 + 60;
    uint32_t win_y = (screen_h - EXPLORER_HEIGHT) / 2 + 40;
    
    window_create(&explorer_window, win_x, win_y, EXPLORER_WIDTH, EXPLORER_HEIGHT, "Explorador de Archivos");
    explorer_window.icon_draw = explorer_draw_icon;
    explorer_window.bg_color = EXPLORER_BG_COLOR;
    explorer_window.title_color = EXPLORER_TITLE_COLOR;
    explorer_window.border_color = EXPLORER_BORDER_COLOR;
    
    initialized = 1;
    read_directory();
    window_manager_add(&explorer_window);
    explorer_redraw();
}

void explorer_app_update(void) {}

void explorer_app_draw(void) {
    if (initialized && explorer_window.visible) {
        renderer_draw_window_frame(&explorer_window);
        render_explorer();
        dirty_add_region(explorer_window.x, explorer_window.y, 
                         explorer_window.width, explorer_window.height);
    }
}

window_t* explorer_get_window(void) {
    return &explorer_window;
}

app_t explorer_app = {
    .name = "Explorador",
    .init = explorer_app_init,
    .update = explorer_app_update,
    .draw = explorer_app_draw,
    .draw_icon = explorer_draw_icon,
    .window = &explorer_window
};