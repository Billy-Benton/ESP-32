@echo off
REM =====================================================================
REM sincronizar_comun.bat  (Windows)
REM Copia los archivos de COMUN\ dentro de cada carpeta de sketch.
REM Motivo: Arduino IDE solo ve los archivos dentro de la carpeta del sketch.
REM Uso: doble clic sobre este archivo.
REM =====================================================================

REM Ir a la carpeta donde esta este archivo .bat
cd /d "%~dp0"

REM Recorrer las 4 carpetas de sketch
for %%C in (MAESTRO ESCLAVO1_TRANSPORTE ESCLAVO2_ROBOT ESCLAVO3_HIDRAULICO) do (
  copy /Y "COMUN\protocolo.h"       "%%C\protocolo.h"        >nul
  copy /Y "COMUN\direcciones_mac.h" "%%C\direcciones_mac.h"  >nul
  echo Sincronizado: %%C
)
echo Listo. Las 4 carpetas tienen la misma version de COMUN.
pause
