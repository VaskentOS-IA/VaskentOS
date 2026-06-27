#include <apps/terminal.h>
#include <libc/string.h>
#include <shell/commands.h>
#include <shell/shell.h>

/* Tokenizador manual (reemplaza strtok) */
static int tokenize(char* str, char** argv, int max_args) {
    int argc = 0;
    while (*str && argc < max_args) {
        while (*str == ' ') str++;
        if (!*str) break;
        argv[argc++] = str;
        while (*str && *str != ' ') str++;
        if (*str) {
            *str = '\0';
            str++;
        }
    }
    return argc;
}

/* Declaraciones de comandos */
extern void cmd_help(struct shell_command* cmd);
extern void cmd_clear(struct shell_command* cmd);
extern void cmd_mem(struct shell_command* cmd);
extern void cmd_dread(struct shell_command* cmd);
extern void cmd_uptime(struct shell_command* cmd);
extern void cmd_reboot(struct shell_command* cmd);
extern void cmd_panic(struct shell_command* cmd);
extern void cmd_version(struct shell_command* cmd);
extern void cmd_about(struct shell_command* cmd);
extern void cmd_mtest(struct shell_command* cmd);
extern void cmd_ls(struct shell_command* cmd);
extern void cmd_cat(struct shell_command* cmd);
extern void cmd_touch(struct shell_command* cmd);
extern void cmd_write(struct shell_command* cmd);
extern void cmd_rm(struct shell_command* cmd);
extern void cmd_cd(struct shell_command* cmd);
extern void cmd_mkdir(struct shell_command* cmd);
extern void cmd_rmdir(struct shell_command* cmd);

static shell_cmd_entry_t command_table[] = {
    {"help",    "Lista comandos", cmd_help},
    {"clear",   "Limpia pantalla", cmd_clear},
    {"cls",     "Alias de clear", cmd_clear},
    {"mem",     "Estado RAM",     cmd_mem},
    {"dread",   "Lee disco",      cmd_dread},
    {"uptime",  "Tiempo activo",  cmd_uptime},
    {"reboot",  "Reiniciar",      cmd_reboot},
    {"panic",   "Error manual",   cmd_panic},
    {"version", "Version OS",     cmd_version},
    {"about",   "Sobre VaskentOS", cmd_about},
    {"mtest",   "Prueba memoria", cmd_mtest},
    {"ls",      "Lista archivos", cmd_ls},
    {"cat",     "Muestra archivo", cmd_cat},
    {"touch",   "Crea archivo vacio", cmd_touch},
    {"write",   "Escribe texto en un archivo", cmd_write},
    {"rm",      "Elimina archivo", cmd_rm},
    {"cd",      "Cambia de directorio", cmd_cd},
    {"mkdir",   "Crea directorio", cmd_mkdir},
    {"rmdir",   "Elimina directorio", cmd_rmdir},
};

static const int cmd_count = sizeof(command_table) / sizeof(shell_cmd_entry_t);

void shell_execute_command(const char* input) {
    if (!input || !*input) return;

    char buffer[256];
    strcpy(buffer, input);
    char* argv[16];
    int argc = tokenize(buffer, argv, 16);
    if (argc == 0) return;

    struct shell_command cmd;
    cmd.name = argv[0];
    cmd.argc = argc - 1;
    for (int i = 1; i < argc; i++) {
        cmd.argv[i-1] = argv[i];
    }

    for (int j = 0; j < cmd_count; j++) {
        if (strcmp(cmd.name, command_table[j].name) == 0) {
            command_table[j].handler(&cmd);
            return;
        }
    }
    term_write_string("\nComando desconocido. Escriba 'help'.\n");
}