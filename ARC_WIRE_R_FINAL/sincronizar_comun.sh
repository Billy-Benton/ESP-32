#!/bin/bash
# =====================================================================
# sincronizar_comun.sh  (Linux / Mac)
# Copia los archivos de COMUN/ dentro de cada carpeta de sketch.
# Motivo: Arduino IDE solo ve los archivos que estan dentro de la
# carpeta del sketch, no los de carpetas vecinas.
# Uso: abre una terminal en esta carpeta y ejecuta:  bash sincronizar_comun.sh
# =====================================================================

# Ir a la carpeta donde esta este script, sin importar desde donde se ejecute
cd "$(dirname "$0")" || exit 1

# Recorrer las 4 carpetas de sketch
for carpeta in MAESTRO ESCLAVO1_TRANSPORTE ESCLAVO2_ROBOT ESCLAVO3_HIDRAULICO; do
  cp COMUN/protocolo.h       "$carpeta/protocolo.h"        # Copiar el protocolo
  cp COMUN/direcciones_mac.h "$carpeta/direcciones_mac.h"  # Copiar las direcciones
  echo "Sincronizado: $carpeta"                            # Avisar al usuario
done
echo "Listo. Las 4 carpetas tienen la misma version de COMUN."
