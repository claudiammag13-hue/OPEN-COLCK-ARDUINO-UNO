#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Enderecos na EEPROM interna do Arduino Uno
const int ADDR_MAGIC   = 0; // Marca de inicializacao
const int ADDR_HORAS   = 1;
const int ADDR_MINUTOS = 2;
const byte VALOR_MAGIC = 0x5A;

// Usado apenas na primeira vez que nao ha hora valida salva na EEPROM
const int HORA_INICIAL    = 12;
const int MINUTO_INICIAL  = 19;
const int SEGUNDO_INICIAL = 00;

int horas = HORA_INICIAL;
int minutos = MINUTO_INICIAL;
int segundos = SEGUNDO_INICIAL;
int ultimoMinutoSalvo = -1;

unsigned long ultimoSegundoMillis = 0;
unsigned long ultimoScrollMillis  = 0;

const unsigned long INTERVALO_SEGUNDO = 1000UL;
const unsigned long INTERVALO_SCROLL  = 260UL;

// Texto rolando na parte inferior direita (colunas 13 a 15)
const char mensagemBase[] = "   ARDUINO CLOCK   ";
int tamanhoMsg = 0;
int posScroll  = 0;

// 7 blocos customizados nos slots 1 a 7 (evita o slot 0 que buga em clones)
byte b1[8] = { // Barra superior
  0b11111, 0b11111, 0b11111, 0b00000,
  0b00000, 0b00000, 0b00000, 0b00000
};
byte b2[8] = { // Barra inferior
  0b00000, 0b00000, 0b00000, 0b00000,
  0b00000, 0b11111, 0b11111, 0b11111
};
byte b3[8] = { // Barra superior + inferior
  0b11111, 0b11111, 0b11111, 0b00000,
  0b00000, 0b11111, 0b11111, 0b11111
};
byte b4[8] = { // Bloco cheio
  0b11111, 0b11111, 0b11111, 0b11111,
  0b11111, 0b11111, 0b11111, 0b11111
};
byte b5[8] = { // Canto superior esquerdo
  0b00111, 0b01111, 0b11111, 0b11111,
  0b11111, 0b11111, 0b11111, 0b11111
};
byte b6[8] = { // Canto superior direito
  0b11100, 0b11110, 0b11111, 0b11111,
  0b11111, 0b11111, 0b11111, 0b11111
};
byte b7[8] = { // Canto inferior esquerdo
  0b11111, 0b11111, 0b11111, 0b11111,
  0b11111, 0b11111, 0b01111, 0b00111
};

// Cada digito tem 3 colunas x 2 linhas:
// [L0_C0, L0_C1, L0_C2, L1_C0, L1_C1, L1_C2] (32 = espaco vazio)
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

void carregarCaracteres() {
  lcd.createChar(1, b1);
  lcd.createChar(2, b2);
  lcd.createChar(3, b3);
  lcd.createChar(4, b4);
  lcd.createChar(5, b5);
  lcd.createChar(6, b6);
  lcd.createChar(7, b7);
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

  if (magic == VALOR_MAGIC && hSalva >= 0 && hSalva < 24 && mSalva >= 0 && mSalva < 60) {
    horas = hSalva;
    minutos = mSalva;
    segundos = 0;
  } else {
    horas = HORA_INICIAL;
    minutos = MINUTO_INICIAL;
    segundos = SEGUNDO_INICIAL;
    salvarHoraEEPROM();
  }
  ultimoMinutoSalvo = minutos;
}

void atualizarRelogio() {
  unsigned long agora = millis();
  while (agora - ultimoSegundoMillis >= INTERVALO_SEGUNDO) {
    ultimoSegundoMillis += INTERVALO_SEGUNDO;
    segundos++;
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
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();

  carregarHoraEEPROM();
  carregarCaracteres();
  tamanhoMsg = strlen(mensagemBase);

  ultimoSegundoMillis = millis();
  ultimoScrollMillis  = millis();
  desenharHora();
}

void loop() {
  atualizarRelogio();
  desenharHora();
  atualizarScroll();
  delay(50);
}