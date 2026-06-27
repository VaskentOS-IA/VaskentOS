# VaskentOS v2.2.0 - Build Script
param([switch]$Run)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$SRC = "src"
$OBJ = "obj"
$BIN = "bin"
$ISO = "iso"
$BASH = "C:\msys64\usr\bin\bash.exe"
$LIMINE = "tools\limine.exe"
$DISK = "$BIN\vaskent.img"

$cFlags = @(
    "-std=gnu99",
    "-ffreestanding",
    "-O2",
    "-Wall",
    "-Wextra",
    "-fno-stack-protector",
    "-fno-builtin",
    "-Iinclude"
)

Write-Host "=========================================" -ForegroundColor Cyan
Write-Host "        VaskentOS v2.2.0 Build           " -ForegroundColor Cyan
Write-Host "=========================================" -ForegroundColor Cyan

New-Item -ItemType Directory -Force -Path $OBJ | Out-Null
New-Item -ItemType Directory -Force -Path $BIN | Out-Null

Remove-Item "$OBJ\*.o" -Force -ErrorAction SilentlyContinue
Remove-Item "$BIN\vaskentos.bin" -Force -ErrorAction SilentlyContinue
Remove-Item "$BIN\vaskentos.iso" -Force -ErrorAction SilentlyContinue

if (!(Test-Path $DISK)) {
    Write-Host "[0/6] Creando disco ATA vacio de 16 MB..." -ForegroundColor Yellow
    $fs = [System.IO.File]::Open($DISK, [System.IO.FileMode]::CreateNew)
    try {
        $fs.SetLength(16MB)
    } finally {
        $fs.Dispose()
    }
}

Write-Host "[1/6] Ensamblando ASM..." -ForegroundColor Yellow
$asmFiles = @(
    @{ Path = "$SRC\kernel\start.asm"; Out = "$OBJ\start.o" },
    @{ Path = "$SRC\arch\x86\isr.asm"; Out = "$OBJ\isr_asm.o" },
    @{ Path = "$SRC\arch\x86\irq.asm"; Out = "$OBJ\irq_asm.o" }
)

foreach ($asm in $asmFiles) {
    & nasm -f elf32 $asm.Path -o $asm.Out
}

Write-Host "[2/6] Compilando C..." -ForegroundColor Yellow
$cFiles = Get-ChildItem -Path $SRC -Recurse -Filter *.c | Sort-Object FullName
foreach ($file in $cFiles) {
    $relativePath = $file.FullName.Replace($PWD.Path + "\", "")
    $objName = $relativePath.Replace("\", "_").Replace("/", "_").Replace(".c", ".o")
    $out = Join-Path $OBJ $objName

    if ($relativePath -like "*libc*") {
        Write-Host "      [LIBC] -> $relativePath" -ForegroundColor Green
    } else {
        Write-Host "      -> $relativePath" -ForegroundColor Gray
    }

    & i686-elf-gcc @cFlags -c $file.FullName -o $out
}

Write-Host "[3/6] Linkeando kernel ELF..." -ForegroundColor Yellow
$allObjs = Get-ChildItem -Path $OBJ -Filter *.o | Select-Object -ExpandProperty FullName
$startObj = Join-Path (Resolve-Path $OBJ) "start.o"
$objList = @($startObj) + ($allObjs | Where-Object { $_ -ne $startObj })

& i686-elf-gcc -T "$SRC\kernel\linker.ld" -o "$BIN\vaskentos.bin" -ffreestanding -O2 -nostdlib $objList -lgcc

Write-Host "[4/6] Preparando archivos ISO..." -ForegroundColor Yellow
if (!(Test-Path "$ISO\boot\limine")) {
    New-Item -ItemType Directory -Force -Path "$ISO\boot\limine" | Out-Null
}
Copy-Item "$BIN\vaskentos.bin" "$ISO\boot\vaskentos.bin" -Force

Write-Host "[5/6] Creando ISO con MSYS2 xorriso..." -ForegroundColor Yellow
$msysRoot = $PSScriptRoot.Replace('\', '/').Replace('C:', '/c').Replace('c:', '/c')
$xorrisoCmd = "cd `"$msysRoot`" && xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table iso -o bin/vaskentos.iso"

& $BASH -lc "$xorrisoCmd"

if ($LASTEXITCODE -ne 0) {
    Write-Host "[-] Error en xorriso. Instala xorriso en MSYS2." -ForegroundColor Red
    exit 1
}

Write-Host "[6/6] Instalando Limine BIOS..." -ForegroundColor Yellow
& $LIMINE bios-install "$BIN\vaskentos.iso"

Write-Host "=========================================" -ForegroundColor Green
Write-Host "   VaskentOS listo para arrancar!" -ForegroundColor Green
Write-Host "=========================================" -ForegroundColor Green

if ($Run) {
    Write-Host "[>] Ejecutando QEMU..." -ForegroundColor Magenta
    & qemu-system-i386 -cdrom "$BIN\vaskentos.iso" -hda $DISK -boot d -m 256M -vga std -serial "file:$BIN\serial.log"
}
