#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>
#include <avr/pgmspace.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ======================================================
// MUDE AQUI O ESTILO DA FONTE (1 a 10):
// 1 = Arredondado   | 2 = Bloco Reto   | 3 = Contorno Vazado
// 4 = Grade Dupla   | 5 = Pontilhado   | 6 = Slim / Fino
// 7 = Diagonal      | 8 = Super Gordo  | 9 = Topo Pesado
// 10 = Base Pesada
int ESTILO_FONTE = 4;
// ======================================================

const int PINO_LED = 13;
bool estadoLed = false;

// Enderecos na EEPROM interna do Arduino Uno
const int ADDR_MAGIC   = 0;
const int ADDR_HORAS   = 1;
const int ADDR_MINUTOS = 2;
const byte VALOR_MAGIC = 0x5A;

// Ajuste direto no codigo:
// Deixe true APENAS no envio que for gravar a hora abaixo; depois volte para false.
const bool APLICAR_HORA_DO_CODIGO = false;
const int HORA_CERTA    = 11;
const int MINUTO_CERTA  = 30;
const int SEGUNDO_CERTA = 0;

int horas = HORA_CERTA;
int minutos = MINUTO_CERTA;
int segundos = SEGUNDO_CERTA;
int ultimoMinutoSalvo = -1;

unsigned long ultimoSegundoMillis = 0;
unsigned long ultimoScrollMillis  = 0;

const unsigned long INTERVALO_SEGUNDO = 1000UL;
const unsigned long INTERVALO_SCROLL  = 260UL;

// Texto rolando na parte inferior direita (colunas 13 a 15)
const char mensagemBase[] = "   RELOGIO ARDUINO UNO   ";
int tamanhoMsg = 0;
int posScroll  = 0;

// Mapeamento dos digitos (3 colunas x 2 linhas)
// 32 = espaco em branco | 1..7 = slots customizados na CGRAM
const byte DIGITOS[10][6] = {
  {5,  1,  6,   7,  2,  4}, // 0
  {1,  6, 32,   2,  4,  2}, // 1
  {1,  3,  6,   4,  2,  2}, // 2
  {1,  3,  6,   2,  2,  4}, // 3
  {4,  2,  4,  32, 32,  4}, // 4
  {4,  3,  1,   2,  2,  4}, // 5
  {5,  3,  1,   7,  2,  4}, // 6
  {1,  1,  6,  32, 32,  4}, // 7
  {5,  3,  6,   7,  2,  4}, // 8
  {5,  3,  6,   2,  2,  4}  // 9
};

// 10 estilos x 7 caracteres (slots 1..7) x 8 linhas de pixels armazenados na FLASH (PROGMEM)
const byte ESTILOS_PROGMEM[10][7][8] PROGMEM = {
  // 1: Arredondado
  {
    {0b01110,0b11111,0b11111,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b01110},
    {0b01110,0b11111,0b11111,0b00000,0b00000,0b11111,0b11111,0b01110},
    {0b01110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b01110},
    {0b00110,0b01111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b01100,0b11110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b01111,0b00110}
  },
  // 2: Bloco Reto
  {
    {0b11111,0b11111,0b11111,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b00000,0b00000,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b00111,0b01111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11100,0b11110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b01111,0b00111}
  },
  // 3: Contorno Vazado
  {
    {0b11111,0b10001,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b10001,0b11111},
    {0b11111,0b10001,0b00000,0b00000,0b00000,0b00000,0b10001,0b11111},
    {0b11111,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b11111},
    {0b01111,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001},
    {0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001},
    {0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01111}
  },
  // 4: Grade Dupla
  {
    {0b11111,0b00000,0b11111,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b00000,0b11111},
    {0b11111,0b00000,0b11111,0b00000,0b00000,0b11111,0b00000,0b11111},
    {0b10101,0b10101,0b10101,0b10101,0b10101,0b10101,0b10101,0b10101},
    {0b01101,0b11101,0b10101,0b10101,0b10101,0b10101,0b10101,0b10101},
    {0b10110,0b10111,0b10101,0b10101,0b10101,0b10101,0b10101,0b10101},
    {0b10101,0b10101,0b10101,0b10101,0b10101,0b10101,0b11101,0b01101}
  },
  // 5: Pontilhado
  {
    {0b10101,0b01010,0b10101,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b10101,0b01010,0b10101},
    {0b10101,0b01010,0b10101,0b00000,0b00000,0b10101,0b01010,0b10101},
    {0b10101,0b01010,0b10101,0b01010,0b10101,0b01010,0b10101,0b01010},
    {0b00101,0b01010,0b10101,0b01010,0b10101,0b01010,0b10101,0b01010},
    {0b10100,0b01010,0b10101,0b01010,0b10101,0b01010,0b10101,0b01010},
    {0b10101,0b01010,0b10101,0b01010,0b10101,0b10101,0b01010,0b00101}
  },
  // 6: Slim / Fino
  {
    {0b00000,0b11111,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b00000},
    {0b00000,0b11111,0b00000,0b00000,0b00000,0b00000,0b11111,0b00000},
    {0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100},
    {0b00010,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100},
    {0b01000,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100},
    {0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b01000}
  },
  // 7: Diagonal / Escada
  {
    {0b00011,0b00111,0b01111,0b00000,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b11110,0b11100,0b11000},
    {0b00011,0b01111,0b11111,0b00000,0b00000,0b11111,0b11110,0b11000},
    {0b00011,0b00111,0b01111,0b11111,0b11110,0b11100,0b11000,0b10000},
    {0b00001,0b00011,0b00111,0b01111,0b11111,0b11111,0b11111,0b11111},
    {0b10000,0b11000,0b11100,0b11110,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11110,0b11100,0b11000,0b10000}
  },
  // 8: Super Gordo
  {
    {0b11111,0b11111,0b11111,0b11111,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b01111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11110,0b01111}
  },
  // 9: Topo Pesado
  {
    {0b11111,0b11111,0b11111,0b11111,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b00000,0b00000,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b00111,0b01111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11100,0b11110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b01111,0b00111}
  },
  // 10: Base Pesada
  {
    {0b00000,0b00000,0b11111,0b11111,0b00000,0b00000,0b00000,0b00000},
    {0b00000,0b00000,0b00000,0b00000,0b11111,0b11111,0b11111,0b11111},
    {0b00000,0b00000,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b00111,0b01111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11100,0b11110,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111},
    {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b01111,0b00111}
  }
};

void aplicarFonte(int estilo) {
  int idx = estilo - 1;
  if (idx < 0 || idx >= 10) {
    idx = 0; // Fallback seguro para o estilo 1
  }

  for (int slot = 1; slot <= 7; slot++) {
    byte bitmap[8];
    memcpy_P(bitmap, ESTILOS_PROGMEM[idx][slot - 1], 8);
    lcd.createChar(slot, bitmap);
  }
  lcd.home();
}

void escreverBloco(byte b) {
  if (b == 32) {
    lcd.print(' ');
  } else {
    lcd.write((uint8_t)b);
  }
}

void desenharDigito(int col, int d) {
  lcd.setCursor(col, 0);
  escreverBloco(DIGITOS[d][0]);
  escreverBloco(DIGITOS[d][1]);
  escreverBloco(DIGITOS[d][2]);

  lcd.setCursor(col, 1);
  escreverBloco(DIGITOS[d][3]);
  escreverBloco(DIGITOS[d][4]);
  escreverBloco(DIGITOS[d][5]);
}

void salvarHoraEEPROM() {
  EEPROM.update(ADDR_MAGIC, VALOR_MAGIC);
  EEPROM.update(ADDR_HORAS, (byte)horas);
  EEPROM.update(ADDR_MINUTOS, (byte)minutos);
  ultimoMinutoSalvo = minutos;
}

void carregarHoraEEPROM() {
  byte magic = EEPROM.read(ADDR_MAGIC);
  int hSalva = EEPROM.read(ADDR_HORAS);
  int mSalva = EEPROM.read(ADDR_MINUTOS);

  if (!APLICAR_HORA_DO_CODIGO && magic == VALOR_MAGIC &&
      hSalva >= 0 && hSalva < 24 && mSalva >= 0 && mSalva < 60) {
    horas = hSalva;
    minutos = mSalva;
    segundos = 0;
  } else {
    horas = HORA_CERTA;
    minutos = MINUTO_CERTA;
    segundos = SEGUNDO_CERTA;
    salvarHoraEEPROM();
  }
  ultimoMinutoSalvo = minutos;
}

void lerSerialHora() {
  if (Serial.available() >= 5) {
    String entrada = Serial.readStringUntil('\n');
    entrada.trim();

    if (entrada.length() == 5 && entrada.charAt(2) == ':') {
      int h = entrada.substring(0, 2).toInt();
      int m = entrada.substring(3, 5).toInt();

      if (h >= 0 && h < 24 && m >= 0 && m < 60) {
        horas = h;
        minutos = m;
        segundos = 0;
        ultimoSegundoMillis = millis();
        salvarHoraEEPROM();

        Serial.print("Hora salva na EEPROM: ");
        if (h < 10) Serial.print("0");
        Serial.print(h);
        Serial.print(":");
        if (m < 10) Serial.print("0");
        Serial.println(m);
      } else {
        Serial.println("Use formato HH:MM entre 00:00 e 23:59.");
      }
    }
  }
}

void atualizarRelogio() {
  unsigned long agora = millis();
  while (agora - ultimoSegundoMillis >= INTERVALO_SEGUNDO) {
    ultimoSegundoMillis += INTERVALO_SEGUNDO;
    segundos++;

    estadoLed = !estadoLed;
    digitalWrite(PINO_LED, estadoLed ? HIGH : LOW);

    if (segundos >= 60) {
      segundos = 0;
      minutos++;
      if (minutos >= 60) {
        minutos = 0;
        horas = (horas + 1) % 24;
      }
      if (minutos != ultimoMinutoSalvo) {
        salvarHoraEEPROM();
      }
    }
  }
}

void desenharHora() {
  desenharDigito(0, horas / 10);
  desenharDigito(3, horas % 10);

  bool ponto = (segundos % 2 == 0);
  lcd.setCursor(6, 0);
  lcd.print(ponto ? '.' : ' ');
  lcd.setCursor(6, 1);
  lcd.print(ponto ? '.' : ' ');

  desenharDigito(7, minutos / 10);
  desenharDigito(10, minutos % 10);

  lcd.setCursor(13, 0);
  lcd.print(":");
  if (segundos < 10) lcd.print("0");
  lcd.print(segundos);
}

void atualizarScroll() {
  unsigned long agora = millis();
  if (agora - ultimoScrollMillis >= INTERVALO_SCROLL) {
    ultimoScrollMillis = agora;
    lcd.setCursor(13, 1);
    for (int i = 0; i < 3; i++) {
      lcd.print(mensagemBase[(posScroll + i) % tamanhoMsg]);
    }
    posScroll = (posScroll + 1) % tamanhoMsg;
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(PINO_LED, OUTPUT);
  digitalWrite(PINO_LED, LOW);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();

  carregarHoraEEPROM();
  aplicarFonte(ESTILO_FONTE);
  tamanhoMsg = strlen(mensagemBase);

  ultimoSegundoMillis = millis();
  ultimoScrollMillis  = millis();
  desenharHora();

  Serial.println("Envie HH:MM no monitor serial para ajustar a hora.");
}

void loop() {
  lerSerialHora();
  atualizarRelogio();
  desenharHora();
  atualizarScroll();
  delay(50);
}