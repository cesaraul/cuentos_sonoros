# Cuentos Sonoros

Reproductor de melodías RTTTL para la placa **MH-Tiny (ATtiny88)** con buzzer pasivo. Reproduce 4 melodías en secuencia diseñadas para acompañar narrativas sonoras.

## Hardware

| Componente | Detalle |
|---|---|
| Microcontrolador | MH-Tiny (ATtiny88, 16MHz cristal externo) |
| Buzzer | Pasivo, conectado al pin **D9** (OC1A / Timer1) |
| Alimentación | 5V via USB-C |

## Melodías

| # | Emoción | Base musical | BPM |
|---|---|---|---|
| 1 | Huayno andino | Escala pentatónica menor de La | 125 |
| 2 | Alegría | Oda a la Alegría — Beethoven | 150 |
| 3 | Miedo | Toccata y Fuga en Re menor — Bach | 70 |
| 4 | Final | Fanfare triunfal | 180 |

Cada melodía se separa con 2 segundos de pausa. El ciclo completo se repite cada 3 segundos.

## Requisitos

- [PlatformIO Core](https://platformio.org/install/cli) o [PlatformIO IDE (VS Code)](https://platformio.org/install/ide?install=vscode)
- Python 3.x
- Driver USB Micronucleus instalado (ver sección de drivers)

## Instalación

```bash
git clone https://github.com/cesaraul/cuentos_sonoros.git
cd cuentos_sonoros
```

PlatformIO descarga automáticamente el toolchain y el framework al compilar por primera vez.

## Compilar

```bash
pio run
```

Uso de recursos tras compilar:

| Recurso | Usado | Disponible |
|---|---|---|
| Flash | ~2960 bytes (36%) | 8192 bytes |
| RAM | ~22 bytes (4%) | 512 bytes |

> Los strings RTTTL se almacenan en Flash (PROGMEM), no en RAM.

## Instalar driver USB (primera vez en Windows)

El MH-Tiny usa el bootloader **Micronucleus** para programarse via USB-C. En Windows es necesario instalar el driver antes del primer upload.

**Opción A — Instalador incluido en PlatformIO** (recomendado):

1. Navega a:
   ```
   C:\Users\<tu_usuario>\.platformio\packages\tool-micronucleus\Digistump_Drivers\
   ```
2. Clic derecho sobre `Install_Digistump_Drivers.bat` → **Ejecutar como administrador**
3. Acepta el UAC y espera que finalice

**Opción B — Zadig** (si la Opción A falla en Windows 10/11):

1. Descarga [Zadig](https://zadig.akeo.ie/)
2. Conecta el MH-Tiny via USB-C
3. En Zadig: `Options → List All Devices`
4. Selecciona **Micronucleus** o **Digispark**
5. Elige driver **libusb-win32** → `Install Driver`

## Subir al microcontrolador

```bash
pio run --target upload
```

> **Timing importante con Micronucleus:** el bootloader solo está activo ~5 segundos al encender. Ejecuta el comando y luego **reconecta el USB-C** del MH-Tiny. PlatformIO esperará hasta detectar el dispositivo.

### Programar via ISP (alternativa sin bootloader)

Si tienes un programador USBASP conectado al header ISP del MH-Tiny, cambia en `platformio.ini`:

```ini
upload_protocol = usbasp
```

## Estructura del proyecto

```
cuentos_sonoros/
├── src/
│   └── main.cpp          # Código fuente principal
├── include/              # Headers del proyecto
├── lib/                  # Librerías privadas
├── platformio.ini        # Configuración de PlatformIO
└── .gitignore
```

## Personalización

### Cambiar la velocidad de una melodía

En `src/main.cpp`, modifica el valor `b=XXX` en el string RTTTL de cada melodía:

```cpp
const char ALEGRIA[] PROGMEM =
    "Alegria:d=4,o=5,b=150:..."  // <- cambia 150 por el BPM deseado
```

Referencia: `60` = lento · `120` = moderado · `180` = rápido

### Agregar una melodía nueva

1. Declara el string en PROGMEM:
```cpp
const char MI_MELODIA[] PROGMEM = "Nombre:d=4,o=5,b=120:8c,8e,8g,2c6";
```
2. Agrégala al arreglo `SECUENCIA`:
```cpp
const char* const SECUENCIA[5] PROGMEM = { HUAYNO, ALEGRIA, MIEDO, FINAL_FANFARE, MI_MELODIA };
```
3. Actualiza el contador en el loop:
```cpp
for (int i = 0; i < 5; i++) { ... }
```

## Plataforma

```ini
platform  = atmelavr
board     = attiny88
framework = arduino
f_cpu     = 16000000L     ; cristal externo 16MHz
CLOCK_SOURCE = 18         ; cristal externo (requerido por ATTinyCore)
upload    = micronucleus
```
