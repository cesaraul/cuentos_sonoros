#include <Arduino.h>
#include <avr/pgmspace.h>

#define BUZZER_PIN 9

// ─── Melodias en Flash (PROGMEM) ────────────────────────────────────────────
// ATtiny88 tiene solo 512 bytes de RAM: los strings van en los 8KB de Flash
// Para cambiar velocidad modifica b=XXX (BPM) de cada melodia

const char HUAYNO[] PROGMEM =
    "Huayno:d=4,o=5,b=125:"
    "8e,8g,8a,8g,8e,8d,8e,8g,"
    "a.,8g,8e,8d,2e,4p,"
    "8e,8g,8a,8c6,8d6,8c6,8a,8g,"
    "a.,8e,8d,2a4,4p,"
    "8c6,8d6,8c6,8a,8g,8e,8g,8a,"
    "g.,8e,4d,4e,4p,"
    "8e,8g,8a,8g,8e,8d,8c,8d,"
    "e.,8d,8c,2a4";

const char ALEGRIA[] PROGMEM =
    "Alegria:d=4,o=5,b=150:"
    "8e,8e,8f,8g,8g,8f,8e,8d,"
    "8c,8c,8d,8e,8e.,16d,2d,"
    "8e,8e,8f,8g,8g,8f,8e,8d,"
    "8c,8c,8d,8e,8d.,16c,2c";

const char MIEDO[] PROGMEM =
    "Miedo:d=4,o=5,b=70:"
    "8d6,16c#6,16d6,8f6,8d6,8c#6,8b,8c6,"
    "8d6,4p,8a,4p,8f,4p,4d,2p,"
    "8d6,16c#6,16d6,8f6,8d6,4a6,2p";

const char FINAL_FANFARE[] PROGMEM =
    "Final:d=4,o=5,b=180:"
    "8c,8c,8c,4f,4a,"
    "8c6,8c6,8c6,4f6,4a6,"
    "4c7,4p,"
    "8a6,8g6,8f6,4e6,4d6,"
    "2c6";

// Array de punteros tambien en PROGMEM
const char* const SECUENCIA[4] PROGMEM = { HUAYNO, ALEGRIA, MIEDO, FINAL_FANFARE };

// ─── Frecuencias base octava 4 en PROGMEM ───────────────────────────────────
// C  C#  D   D#  E   F   F#  G   G#  A   A#  B
const uint16_t BASE_FREQS[12] PROGMEM = {
    262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494
};

// Macro para leer un byte desde PROGMEM (PB esta reservado en AVR = Puerto B)
#define PGMB(ptr) ((char)pgm_read_byte(ptr))

// ─── Motor RTTTL ─────────────────────────────────────────────────────────────

int noteIndex(char note, bool sharp) {
    switch (note) {
        case 'c': return sharp ? 1 : 0;
        case 'd': return sharp ? 3 : 2;
        case 'e': return 4;
        case 'f': return sharp ? 6 : 5;
        case 'g': return sharp ? 8 : 7;
        case 'a': return sharp ? 10 : 9;
        case 'b': return 11;
        default:  return -1;
    }
}

int noteFreq(char note, bool sharp, int octave) {
    int idx = noteIndex(note, sharp);
    if (idx < 0) return 0;
    long freq = pgm_read_word(&BASE_FREQS[idx]);
    if (octave > 4)      freq <<= (octave - 4);
    else if (octave < 4) freq >>= (4 - octave);
    return (int)freq;
}

// Parser RTTTL que lee directamente desde PROGMEM con PGMB()
void playRTTTL(const char* str) {
    const char* p = str;

    // Saltar nombre hasta ':'
    while (PGMB(p) && PGMB(p) != ':') p++;
    if (PGMB(p++) != ':') return;

    // Parsear defaults: d=, o=, b=
    int defDur = 4, defOct = 6, bpm = 63;
    while (PGMB(p) && PGMB(p) != ':') {
        if (PGMB(p) == 'd' && PGMB(p+1) == '=') {
            p += 2; defDur = 0;
            while (isdigit(PGMB(p))) { defDur = defDur * 10 + (PGMB(p) - '0'); p++; }
        } else if (PGMB(p) == 'o' && PGMB(p+1) == '=') {
            p += 2; defOct = 0;
            while (isdigit(PGMB(p))) { defOct = defOct * 10 + (PGMB(p) - '0'); p++; }
        } else if (PGMB(p) == 'b' && PGMB(p+1) == '=') {
            p += 2; bpm = 0;
            while (isdigit(PGMB(p))) { bpm = bpm * 10 + (PGMB(p) - '0'); p++; }
        }
        while (PGMB(p) && PGMB(p) != ',' && PGMB(p) != ':') p++;
        if (PGMB(p) == ',') p++;
    }
    if (PGMB(p++) != ':') return;

    long wholenote = (60000L * 4) / bpm;

    // Reproducir notas
    while (PGMB(p)) {
        while (PGMB(p) == ' ') p++;
        if (!PGMB(p)) break;

        int dur = defDur;
        if (isdigit(PGMB(p))) {
            dur = 0;
            while (isdigit(PGMB(p))) { dur = dur * 10 + (PGMB(p) - '0'); p++; }
        }

        char note   = tolower(PGMB(p)); p++;
        bool sharp  = (PGMB(p) == '#') ? (p++, true) : false;
        bool dotted = (PGMB(p) == '.') ? (p++, true) : false;
        int  oct    = isdigit(PGMB(p)) ? (PGMB(p++) - '0') : defOct;
        if (!dotted && PGMB(p) == '.') { dotted = true; p++; }
        if (PGMB(p) == ',') p++;

        long ms = wholenote / dur;
        if (dotted) ms = ms * 3 / 2;

        if (note == 'p') {
            noTone(BUZZER_PIN);
        } else {
            tone(BUZZER_PIN, noteFreq(note, sharp, oct), ms * 9 / 10);
        }
        delay(ms);
        noTone(BUZZER_PIN);
    }
}

// ─── Main ────────────────────────────────────────────────────────────────────

void setup() {
    pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
    for (int i = 0; i < 4; i++) {
        const char* melody = (const char*)pgm_read_ptr(&SECUENCIA[i]);
        playRTTTL(melody);
        delay(2000);
    }
    delay(3000);
}
