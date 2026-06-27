# VaskentOS

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

**VaskentOS** es un sistema operativo de 32 bits para arquitectura x86, desarrollado desde cero en C y ensamblador. Cuenta con un kernel propio, gestor de ventanas, sistema de eventos, y una interfaz de escritorio moderna con una estética retro-futurista inspirada en sistemas clásicos como Amiga Workbench y RISC OS.

## 🎯 Filosofía del proyecto

> **"Primero la arquitectura, luego la experiencia de usuario."**

VaskentOS no es un clon de Windows o Linux. Es un sistema operativo con personalidad propia, donde cada elemento visual tiene un propósito funcional. La paleta de colores (verde fósforo, ámbar y gris CRT) evoca la época dorada de las terminales y los sistemas de los años 90, pero con la solidez de un código moderno y bien estructurado.

## 🚀 Características principales

### 🧠 Kernel y sistema
- **Kernel propio** en C y ensamblador (i686, Multiboot)
- **Gestión de memoria** con PMM y heap propio (`kmalloc`/`kfree`)
- **Interrupciones**: IDT, PIC, IRQ, Timer (PIT)
- **Sistema de archivos**: FAT32 básico
- **Drivers**: Framebuffer, teclado PS/2, mouse PS/2, serial, ATA

### 🖥️ Interfaz gráfica
- **Escritorio moderno** con status bar (reloj, CPU, RAM, uptime)
- **Taskbar** con botón de inicio ("V") y ventanas abiertas
- **Menú de inicio** con acceso a aplicaciones, acerca de, apagar y reiniciar
- **Ventanas** con minimizar, maximizar, arrastrar y cerrar
- **Soporte 1366x768** en framebuffer con doble buffer y dirty regions

### ⚡ Arquitectura
- **Sistema de eventos** desacoplado (comunicación entre componentes)
- **Doble buffer + Dirty regions** para redibujado eficiente
- **Cursor con restauración de fondo** (sin parpadeo)
- **Código limpio** y bien comentado

### 🐚 Shell y aplicaciones
- **Shell interactivo** con comandos básicos (`help`, `clear`, `ls`, `cd`, `about`, `version`, `uptime`, `mem`, `reboot`, etc.)
- **Terminal** con buffer circular, historial y diseño CRT
- **Explorador de archivos** (básico)

## 🛠️ Compilación

### Requisitos
- `i686-elf-gcc` (compilador cruzado)
- `nasm` (ensamblador)
- `xorriso` (para crear ISOs)
- `qemu-system-i386` (para pruebas)
- `limine` (bootloader)

### Pasos
```bash
git clone https://github.com/TU_USUARIO/VaskentOS.git
cd VaskentOS
.\build.ps1       # Solo compila
.\build.ps1 -Run  # Compila y ejecuta en QEMU
